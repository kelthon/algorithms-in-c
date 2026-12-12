# Criterion Testing Guide

How to write, build, run and debug unit tests in this repository using
[Criterion](https://github.com/Snaipe/Criterion) (version 2.4.x).

For *style* rules on test files (file comment, when to add punctual
comments), see [Documentation & Tests](code-guidelines.md#documentation--tests)
in the code guidelines. This guide covers the *how*.

## Table of contents

- [How tests are wired into the build](#how-tests-are-wired-into-the-build)
- [Running tests](#running-tests)
- [Writing a test file](#writing-a-test-file)
- [Assertions](#assertions)
- [Suites, setup and teardown](#suites-setup-and-teardown)
- [Test options](#test-options)
- [Parameterized tests](#parameterized-tests)
- [Testing errno-based error handling](#testing-errno-based-error-handling)
- [Debugging a failing test](#debugging-a-failing-test)
- [Common pitfalls](#common-pitfalls)

---

## How tests are wired into the build

Nothing has to be registered by hand. The flow is:

1. The root `CMakeLists.txt` finds Criterion through `pkg-config`
   (`pkg_check_modules(Criterion REQUIRED IMPORTED_TARGET criterion)`) and
   calls `add_subdirectory(tests)`.
2. `tests/CMakeLists.txt` globs every `tests/test_*.c` file and, for each
   one, creates **one executable** with the same name (e.g.
   `test_utils.c` → `test_utils`), linked against `PkgConfig::Criterion`
   and the `aic` library.
3. Each executable is registered in CTest under that same name and placed
   in `build/<mode>/tests/`.

Consequences:

- To add a new test file, create `tests/test_<module>.c` (or run
  `just new test <module>`). Re-run the build so CMake picks up the new
  file (the glob is evaluated at configure time).
- Do **not** write a `main()` — Criterion provides it.
- One CTest entry = one test *file*, not one `Test()`. CTest only reports
  "test_utils passed/failed"; Criterion's own output (shown on failure via
  `outputOnFailure`) tells you which individual case broke.

## Running tests

Build first, then run through `just`, CTest, or the binary directly.

```sh
just build                                       # configure + build (debug preset)
just test                                        # run every test executable (debug)
just test test_utils                             # run only the test_utils executable
just test -m release                             # run all tests with the release preset
just test-run -f 'index_normalize/*' test_utils  # run filtered Criterion cases
```

> Note: option flags (`-m`/`--mode`, `-f`/`--filter`) must come before
> positional arguments.

The equivalent raw commands:

```sh
ctest --preset debug
ctest --preset debug -R '^test_utils$'
```

Running the executable directly gives access to all Criterion flags and
is the fastest loop while working on one module:

```sh
./build/debug/tests/test_utils                                # all cases
./build/debug/tests/test_utils --verbose                      # list every case and result
./build/debug/tests/test_utils --list                         # list cases without running
./build/debug/tests/test_utils --filter='index_normalize/*'   # one suite
./build/debug/tests/test_utils --filter='index_normalize/max_zero'
./build/debug/tests/test_utils --fail-fast                    # stop at first failure
./build/debug/tests/test_utils -j1                            # no parallelism
```

Run `./build/debug/tests/<name> --help` for the full list (TAP/XML/JSON
output, timeouts, etc.).

## Writing a test file

Minimal skeleton following the project conventions:

```c
// Test suite for the stack API declared in stack.h.

#include "stack.h"

#include <criterion/criterion.h>
#include <criterion/new/assert.h>

Test(stack, push_single_element) {
  Stack* stack = stack_create();
  int value = 42;

  cr_assert(stack_push(stack, &value), "push should succeed");
  cr_expect(eq(u64, stack_length(stack), 1));

  stack_delete(stack);
}
```

- `Test(suite, name)` defines one test case. Both identifiers are
  **mandatory** and must be valid C identifiers (no spaces, no quotes).
- `suite/name` must be unique in the executable.
- The include order follows the guidelines: the header under test first,
  then third-party headers.

## Assertions

### `cr_assert` vs `cr_expect`

| Macro | On failure |
| --- | --- |
| `cr_assert(...)` | Marks the test as failed **and aborts it** immediately. |
| `cr_expect(...)` | Marks the test as failed but **keeps running** it. |

Use `cr_assert` when the rest of the test makes no sense (or would crash)
if the check fails — e.g. a `nullptr` return from a constructor. Use
`cr_expect` to report several independent problems in one run.

```c
List* list = list_create();
cr_assert(ne(ptr, list, nullptr), "list_create must not fail");  // later lines dereference it
cr_expect(eq(u64, list_length(list), 0));
cr_expect(list_is_empty(list));
```

Both accept an optional `printf`-style message after the condition:
`cr_assert(cond, "expected %d items", n)`.

### New-style criteria (preferred)

Include `<criterion/new/assert.h>`. The condition is built from
*criteria* that take a **type tag**, so Criterion can print both values
when the check fails:

```c
cr_assert(eq(int, actual, 42));
cr_assert(ne(ptr, node, nullptr));
cr_assert(lt(u32, index, length));
cr_assert(eq(str, name, "head"));
cr_assert(zero(u64, list_length(list)));
cr_assert(not(eq(int, a, b)));
cr_assert(all(gt(int, x, 0), lt(int, x, 10)));
cr_assert(any(eq(int, x, 1), eq(int, x, 2)));
cr_assert(epsilon_eq(dbl, avg, 2.5, 1e-9));
```

| Criterion | Meaning |
| --- | --- |
| `eq`, `ne` | equal / not equal |
| `lt`, `le`, `gt`, `ge` | `<`, `<=`, `>`, `>=` |
| `zero(tag, x)` | `x` is zero / `nullptr` / empty string |
| `not(c)`, `all(c...)`, `any(c...)` | logical combinators |
| `epsilon_eq(tag, a, b, eps)` | float comparison with absolute tolerance |
| `ieee_ulp_eq(tag, a, b, ulp)` | float comparison in ULPs |

Common type tags:

| Tag | C type |
| --- | --- |
| `i8` `i16` `i32` `i64` | `int8_t` … `int64_t` |
| `u8` `u16` `u32` `u64` | `uint8_t` … `uint64_t` |
| `int` `uint` `long` `ulong` `llong` `ullong` | the matching built-in types |
| `sz` | `size_t` |
| `chr` | `char` |
| `flt` `dbl` `ldbl` | `float`, `double`, `long double` |
| `ptr` | `void*` (compares addresses) |
| `str` | `const char*` (compares contents, like `strcmp`) |
| `iptr` `uptr` | `intptr_t`, `uintptr_t` |

Pick the tag that matches the **return type** of the function under test
(`list_length` returns a 64-bit unsigned → `u64`). A mismatched tag gives
conversion warnings under this project's `-Wconversion`.

### Legacy macros

`tests/test_utils.c` still uses the older API from
`<criterion/criterion.h>`:

```c
cr_assert_eq(index_normalize(-1, 6), 5, "");
cr_assert_null(ptr);
cr_assert_str_eq(a, b);
```

They still work in 2.4.x, but the new-style criteria are preferred for
new code: they print typed values on failure and compose with
`not`/`all`/`any`. Don't mix both styles in the same file.

## Suites, setup and teardown

`TestSuite(name, ...)` sets defaults for every `Test()` in that suite.
The most useful are `.init` (runs before each test) and `.fini` (runs
after each test, even if it failed):

```c
static List* list;

static void setup(void) { list = list_create(); }
static void teardown(void) { list_delete(list); }

TestSuite(linked_list, .init = setup, .fini = teardown);

Test(linked_list, starts_empty) {
  cr_assert(list_is_empty(list));
}
```

The same options can be set on a single test, overriding the suite:

```c
Test(linked_list, special_case, .init = other_setup) { ... }
```

Each test runs in its **own forked process**, so global state written by
one test (including `list` above, or `errno`) never leaks into another.
Fixtures are still useful to remove repeated create/delete boilerplate.

Mark helper functions `static` so two test files can each have their own
`setup` without clashing.

## Test options

Options are passed as designated initializers after the test name:

| Option | Use |
| --- | --- |
| `.init`, `.fini` | per-test setup/teardown |
| `.disabled = true` | skip the test (still reported as skipped) |
| `.description = "..."` | human-readable description in reports |
| `.timeout = 2.0` | fail if the test runs longer than N seconds |
| `.signal = SIGSEGV` | test **passes** only if it dies with this signal |
| `.exit_code = 1` | test passes only if it calls `exit(1)` |

```c
// Disabled until list_from/list_copy are implemented.
Test(linked_list, list_from, .disabled = true) { ... }

// Guards against infinite loops in a broken traversal.
Test(linked_list, reverse_large_list, .timeout = 1.0) { ... }
```

Prefer `.disabled = true` over commenting a test out: it keeps the code
compiling and shows up as "skipped" so it isn't forgotten.

Exception: a disabled test is still compiled **and linked**. If it calls a
function that is declared in a header but not yet defined (e.g.
`list_from`), the test executable fails to link. In that case keep the
test commented out (or behind `#if 0`) with a comment saying why.

## Parameterized tests

When the same check runs over a table of inputs (like the
`index_normalize` cases), a parameterized test avoids copy-pasting:

```c
#include <criterion/parameterized.h>

typedef struct {
  int64_t position;
  uint64_t max;
  uint64_t expected;
  int expected_errno;
} IndexCase;

ParameterizedTestParameters(index_normalize, table) {
  static IndexCase cases[] = {
      {-1, 6, 5, 0},
      {-6, 6, 0, 0},
      {-7, 6, 0, EINVAL},
      {6, 6, 6, EINVAL},
  };
  return cr_make_param_array(IndexCase, cases,
                             sizeof(cases) / sizeof(cases[0]));
}

ParameterizedTest(IndexCase* c, index_normalize, table) {
  errno = 0;
  cr_assert(eq(u64, index_normalize(c->position, c->max), c->expected));
  cr_assert(eq(int, errno, c->expected_errno));
}
```

- The parameter array must be `static` (it is read from another process).
- Adjust the field types to the real signature of the function under test.
- Trade-off: a failing case is reported by index, not by name. Keep
  boundary cases that deserve an explanatory comment as regular `Test()`s.

## Testing errno-based error handling

The library signals failures through return values plus `errno` (see
[Error Handling](code-guidelines.md#error-handling)). A good failure
test checks **both**, and resets `errno` first so a stale value can't
make it pass by accident:

```c
Test(linked_list, get_out_of_bounds) {
  List* list = list_create();
  void* out = nullptr;

  errno = 0;
  cr_assert(not(list_get(list, 3, &out)));
  cr_expect(eq(int, errno, EINVAL));
  cr_expect(eq(ptr, out, nullptr), "output must be left untouched");

  list_delete(list);
}
```

Include `<errno.h>` in the test file.

## Debugging a failing test

1. Re-run only that case with verbose output:

   ```sh
   ./build/debug/tests/test_linked_list --verbose --filter='linked_list/push_single_element'
   ```

2. A crash (`SIGSEGV`, `SIGABRT`) is reported as
   `CRASH` for that case only — the fork isolates it, so the other tests
   still run. Use the debug build so line numbers are available.

3. Attach a debugger. Because each test runs in a child process, plain
   `gdb` won't stop at breakpoints inside a test. Either use the `just`
   shortcut backed by `.gdbinit` (see [Editor Setup](editor-setup.md#debugging-tests)):

   ```sh
   just gdb-test -f 'linked_list/push_single_element' test_linked_list
   ```

   Or use Criterion's built-in `gdbserver` support directly:

   ```sh
   ./build/debug/tests/test_linked_list --debug=gdb --filter='linked_list/push_single_element'
   ```

   This starts the test under a `gdbserver` on port 1234; connect from
   another terminal:

   ```sh
   gdb ./build/debug/tests/test_linked_list -ex 'target remote localhost:1234'
   ```

4. Memory errors: run the executable under Valgrind with
   `--trace-children=yes` (shortcut: `just valgrind-test test_linked_list`
   or `just valgrind-test -f '<filter>' test_linked_list`) so it follows the
   forked test processes, or use a sanitizer build (`just test-asan`). See
   the [Memory Debugging Guide](memory-debugging.md).

## Common pitfalls

- **`Test(suite)` with one argument** does not compile — the test name is
  required: `Test(suite, name)`.
- **Empty test bodies pass.** A `Test()` with no assertions is reported as
  passing. Use `.disabled = true` or `cr_fail("not implemented")` for
  placeholders.
- **Forgetting to re-run CMake** after adding a new `tests/test_*.c`: the
  file glob only updates on configure. `just build` runs the full
  workflow, so it picks it up.
- **Writing a `main()`** in a test file: it conflicts with Criterion's.
- **Wrong type tag** in `eq(...)`: causes `-Wconversion` warnings or
  silently truncated comparisons. Match the function's return type.
- **Relying on order between tests**: tests run in separate processes and,
  by default, in parallel. Each test must create everything it needs.
- **Leaking memory "because the process exits anyway"**: still call the
  matching `*_delete`, so Valgrind runs stay clean and real leaks in the
  library are visible.
