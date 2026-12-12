# Memory Debugging Guide

How to find leaks, use-after-free, double free, invalid reads/writes and
undefined behavior in this repository, using **Valgrind** and the
compiler **sanitizers** (`-fsanitize=address,undefined`).

For running and writing tests, see the [Criterion testing guide](criterion-guide.md).

## Table of contents

- [Which tool to use](#which-tool-to-use)
- [Valgrind](#valgrind)
  - [Criterion tests](#valgrind-on-criterion-tests)
  - [A single test](#valgrind-on-a-single-test)
  - [The demo binary](#valgrind-on-the-demo-binary)
  - [A standalone program](#valgrind-on-a-standalone-program)
  - [Useful flags](#useful-valgrind-flags)
- [Sanitizers (ASan + UBSan)](#sanitizers-asan--ubsan)
  - [Building the project with sanitizers](#building-the-project-with-sanitizers)
  - [Running tests with sanitizers](#running-tests-with-sanitizers)
  - [A standalone program](#sanitizers-on-a-standalone-program)
  - [Runtime options](#sanitizer-runtime-options)
- [Reading the reports](#reading-the-reports)
- [Gotchas with Criterion](#gotchas-with-criterion)

---

## Which tool to use

| | Valgrind | ASan + UBSan |
| --- | --- | --- |
| Needs recompiling | No: runs the existing binary | Yes: `-fsanitize=...` |
| Speed | 20–50× slower | ~2× slower |
| Leaks | Yes | Yes (LeakSanitizer, part of ASan) |
| Use-after-free, double free, heap overflow | Yes | Yes |
| Stack / global buffer overflow | No | Yes |
| Uninitialized reads | Yes (`--track-origins=yes`) | No (that is MSan, Clang only) |
| Undefined behavior (signed overflow, bad shifts, misaligned access, `nullptr` deref) | No | Yes (UBSan) |

Rule of thumb:

- **Quick check of an existing build** → Valgrind.
- **Day-to-day bug hunting while editing the library** → sanitizer build:
  faster, catches more categories, and points at the exact line.
- **Never both at once.** A sanitized binary does not run under Valgrind
  (the two instrumentations conflict). Use the normal `build/debug`
  binaries for Valgrind and the `build/asan` binaries for sanitizers.

Both tools need debug info (`-g`) to show file and line numbers. The
`debug` preset already builds with `-g`.

## Valgrind

Install it with your package manager (`apt install valgrind`,
`dnf install valgrind`, …). Build first with `just build`.

### Valgrind on Criterion tests

```sh
valgrind -q --leak-check=full --trace-children=yes ./build/debug/tests/test_linked_list -j1
```

Shortcut via `just` (also ensures the `debug` preset is built and adds
`--show-leak-kinds=all --track-origins=yes`):

```sh
just valgrind-test test_linked_list
```

| Flag | Why |
| --- | --- |
| `-q` | Quiet: prints only errors. No output = no problems found. |
| `--leak-check=full` | Lists every leaked block with the stack trace of its allocation, instead of a single total. |
| `--trace-children=yes` | **Required with Criterion.** Each test runs in a forked child process; without this flag Valgrind only checks the parent runner, which executes no test code. |
| `-j1` | Criterion flag: one test at a time, so reports from different tests don't interleave. |

To check every test executable:

```sh
for t in ./build/debug/tests/test_*; do
  echo "== $t"
  valgrind -q --leak-check=full --trace-children=yes "$t" -j1
done
```

### Valgrind on a single test

Combine with Criterion's `--filter` (`suite/name`):

```sh
valgrind --leak-check=full --trace-children=yes \
  ./build/debug/tests/test_linked_list --filter='list_clear/list_is_reusable_after_clear'
```

Shortcut via `just`:

```sh
just valgrind-test -f 'list_clear/list_is_reusable_after_clear' test_linked_list
```

Dropping `-q` here is useful: you also get the heap summary
(`in use at exit`, `total heap usage`) for just that test.

### Valgrind on the demo binary

The demo is a normal process (no fork), so `--trace-children` is not
needed:

```sh
valgrind --leak-check=full ./build/debug/bin/demo
```

Shortcut via `just`:

```sh
just valgrind        # defaults to demo
just valgrind demo
```

This is the quickest way to check the destroy-callback path
(`list_set_destroy_callback`), which `src/main.c` exercises.

### Valgrind on a standalone program

For a program that uses the library (see the README), compile with `-g`
and run it under Valgrind:

```sh
gcc -std=c2x -g my_program.c -o my_program -I ./include -L ./build/debug/lib -laic
valgrind --leak-check=full --track-origins=yes ./my_program
```

### Useful Valgrind flags

| Flag | Use |
| --- | --- |
| `--show-leak-kinds=all` | Also lists "still reachable" blocks (memory never freed but still pointed to at exit). |
| `--track-origins=yes` | For "uninitialised value" errors, shows where the value was created. Slower. |
| `--error-exitcode=1` | Makes Valgrind's own exit code non-zero on errors, for scripts/CI. See the [Criterion caveat](#gotchas-with-criterion). |
| `--log-file=valgrind.%p.log` | Writes one log per process (`%p` = PID) instead of stderr. |
| `--vgdb=yes --vgdb-error=0` | Stops at the first error so you can attach `gdb` (`target remote \| vgdb`). |

## Sanitizers (ASan + UBSan)

- **AddressSanitizer (ASan)**: invalid reads/writes, use-after-free,
  double free, buffer overflows on heap, stack and globals. Includes
  **LeakSanitizer** (leaks, reported at process exit).
- **UndefinedBehaviorSanitizer (UBSan)**: signed integer overflow, invalid
  shifts, misaligned pointers, `nullptr` dereference, out-of-range enum
  values, etc.

Both ship with GCC and Clang; nothing to install.

### Building the project with sanitizers

The `asan` CMake preset builds everything (library, demo and tests) with
the sanitizers into `build/asan`, separate from `build/debug`:

```sh
just build -m asan         # configure + build the asan preset
just test-asan             # build (if needed) and run all tests with sanitizers
just test-asan test_utils  # only one test executable
just run -m asan demo      # the demo binary, sanitized
```

Equivalent raw commands:

```sh
cmake --workflow --preset asan
ctest --preset asan
```

What the preset does (see `CMakePresets.json`):

- Inherits the `debug` preset, so it keeps `-g` (line numbers) and no
  optimizations that could hide bugs.
- Adds `-fsanitize=address,undefined -fno-omit-frame-pointer` to
  `CMAKE_C_FLAGS` (compile) and `-fsanitize=address,undefined` to
  `CMAKE_EXE_LINKER_FLAGS` (link). Both are needed, or linking fails with
  undefined `__asan_*`/`__ubsan_*` symbols. `-fno-omit-frame-pointer`
  gives complete stack traces.
- Its **test preset** sets `ASAN_OPTIONS=abort_on_error=1` and
  `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`, so memory errors
  and undefined behavior make the test fail (see
  [Runtime options](#sanitizer-runtime-options)). Running a test binary
  directly does **not** get these variables; export them yourself.

Notes:

- The build also runs the `copy_compile_commands` target, so the
  `compile_commands.json` in the repo root now points at `build/asan`.
  Run `just build` afterwards if your editor (clangd) should go back to the
  debug flags.
- `just clean` removes `build/asan` together with the other builds.

### Running tests with sanitizers

`just test-asan` is the usual entry point. To use Criterion flags
(`--filter`, `--verbose`, `-j1`), run the executable directly with the
same options the preset uses:

```sh
export ASAN_OPTIONS=abort_on_error=1
export UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1
./build/asan/tests/test_linked_list -j1
./build/asan/tests/test_linked_list --filter='list_clear/*'
```

No `--trace-children` equivalent is needed: the instrumentation is
compiled in, so every forked test process is checked.

### Sanitizers on a standalone program

The library itself must also be built with the sanitizer, or bugs inside
it are only partially detected. Link against the `build/asan` library (`just build -m asan`):

```sh
gcc -std=c2x -g -fsanitize=address,undefined -fno-omit-frame-pointer \
  my_program.c -o my_program -I ./include -L ./build/asan/lib -laic
./my_program
```

### Sanitizer runtime options

Set through environment variables, separated by `:`:

```sh
ASAN_OPTIONS=abort_on_error=1:detect_leaks=1 \
UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ./build/asan/tests/test_linked_list -j1
```

| Option | Effect |
| --- | --- |
| `ASAN_OPTIONS=abort_on_error=1` | Abort (SIGABRT) instead of `exit(1)` on an error; Criterion reports the test as **CRASH** instead of a plain failure, which stands out more. |
| `ASAN_OPTIONS=detect_leaks=0` | Turns LeakSanitizer off (e.g. while chasing a different bug). |
| `UBSAN_OPTIONS=halt_on_error=1` | **Recommended.** By default UBSan only prints a warning and continues, so the test still passes. With this option the test fails. |
| `UBSAN_OPTIONS=print_stacktrace=1` | Full stack trace for UB reports. |

## Reading the reports

The same bug, `list_clear` freeing the head node twice, as seen by each
tool:

### Valgrind

```text
Invalid free() / delete / delete[] / realloc()
   at 0x484988F: free (in .../vgpreload_memcheck-amd64-linux.so)
   by 0x117E7F: list_clear (linked_list.c:490)                       <- second free (the bug)
   by 0x113DE2: list_clear_empties_the_list_impl (test_linked_list.c:421)
   by 0x4A1775E: criterion_internal_test_main (in .../libcriterion.so)
 Address 0x4fa5d20 is 0 bytes inside a block of size 16 free'd
   at 0x484988F: free (in .../vgpreload_memcheck-amd64-linux.so)
   by 0x1173C8: list_node_remove (linked_list.c:122)                 <- first free
   by 0x117E54: list_clear (linked_list.c:484)
```

### ASan

```text
ERROR: AddressSanitizer: attempting double-free on 0x502000000110
    #1 in list_clear src/linked_list.c:490        <- second free (the bug)
freed by thread T0 here:
    #1 in list_node_remove src/linked_list.c:122  <- first free
previously allocated by thread T0 here:
    #1 in list_node_create src/linked_list.c:26   <- where the block came from
```

Both give three stacks: **where the error happened**, **where the memory
was freed** and **where it was allocated**. Read the first frame that is
in `src/` or `tests/`; frames inside `libc`, `libcriterion` or the
sanitizer runtime are just plumbing.

Common messages:

| Valgrind | ASan / UBSan | Usual cause in this codebase |
| --- | --- | --- |
| `definitely lost` | `LeakSanitizer: detected memory leaks` | Missing `free`, a `list_delete`/`list_clear` path that skips nodes, a test that forgets `list_delete` |
| `indirectly lost` | (part of the leak report) | Nodes reachable only from a leaked node/list; fix the "definitely lost" one first |
| `Invalid read/write of size N` | `heap-use-after-free` / `heap-buffer-overflow` | Using a node after `free`, a dangling `head` after `list_clear` |
| `Invalid free()` | `attempting double-free` | Freeing a node that was already freed (e.g. by `list_node_remove`) |
| `Invalid free()` … `is on thread 1's stack` | `attempting free on address which was not malloc()-ed` | Calling `free` on a stack address, e.g. `free(list)` where `list` is the `List**` parameter instead of `*list` |
| `Conditional jump depends on uninitialised value(s)` | — (not detected) | Reading a variable/field that was never assigned |
| — (not detected) | `runtime error: signed integer overflow` | `int` arithmetic on indices/lengths; prefer the unsigned types the API already uses |

## Gotchas with Criterion

Criterion runs each test in a forked child and decides pass/fail from that
child's result. Some tool reports do **not** turn into test failures:

| Situation | Test result | What to do |
| --- | --- | --- |
| Valgrind finds an error or leak | **PASS** (even with `--error-exitcode=1`) | Read the output; with `-q`, any output is a problem. |
| ASan finds a memory error | **FAIL** (or **CRASH** with `abort_on_error=1`) | Nothing extra. |
| LeakSanitizer finds a leak | **PASS**; the report is only printed | Look for `LeakSanitizer` in the output. |
| UBSan finds UB (default options) | **PASS**; only a `runtime error:` line is printed | Use `UBSAN_OPTIONS=halt_on_error=1`. |

A quick way to make sure nothing slipped through:

```sh
UBSAN_OPTIONS=halt_on_error=1 ./build/asan/tests/test_linked_list -j1 2>&1 \
  | grep -E 'Synthesis|ERROR|runtime error'
```

Other things to know:

- `--debug=gdb` (see the Criterion guide) and Valgrind cannot be used
  together; pick one.
- Tests that intentionally crash (`.signal = SIGSEGV`) produce sanitizer
  and Valgrind noise. Filter them out with `--filter` when hunting a
  different bug.
- Memory that a test deliberately keeps (e.g. a value popped with an
  output pointer) must still be freed by the test, otherwise it shows up
  as a leak and hides real ones.
