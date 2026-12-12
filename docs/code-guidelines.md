# Code Guidelines

Coding standard for this repository: language/build setup, naming,
error handling, API design, types, include organization, and
documentation/testing conventions — with the technical reasoning behind each choice, not just
the rule.

## Foundation

The visual and organizational style follows the
[Google C++ Style Guide](https://google.github.io/styleguide/cppguide.html),
adapted to what C actually offers (no namespaces, no RAII, no
overloading). Each section below explains the adaptation and the
reasoning behind it where C has no direct equivalent to a Google Style
rule.

## Table of contents

- [Build System](#build-system)
- [Naming Conventions](#naming-conventions)
- [Error Handling](#error-handling)
- [API Design Conventions](#api-design-conventions)
- [Types, Indices & const](#types-indices--const)
- [Includes Organization](#includes-organization)
- [Documentation & Tests](#documentation--tests)

---

## Build System

### Language standard: C23 today, C99 support planned

`CMakeLists.txt` sets `CMAKE_C_STANDARD 23` with `CMAKE_C_STANDARD_REQUIRED
ON` and `CMAKE_C_EXTENSIONS OFF`.

C23 is used deliberately for `nullptr` (a typed null constant, instead of
the untyped `NULL` macro) and `bool`/`true`/`false` as real keywords
instead of `<stdbool.h>` macros. Both remove a category of subtle bugs
(`NULL` decaying to `0` in arithmetic contexts, `bool` being redefined by a
stray macro) at no runtime cost.

`CMAKE_C_EXTENSIONS OFF` disables compiler-specific extensions (e.g. GNU C
extensions), keeping the codebase portable across GCC/Clang instead of
silently depending on one compiler's dialect.

C23 is the *current* target, not a permanent constraint: the library is
expected to also support C99 in the future (tracked through
`CMakePresets.json`, which is where a future `c99` preset would live
alongside `debug`/`release`/`asan`). Treat this as a direction the project is
moving toward, not yet a finished setup — when relying on a C23-only
feature (`nullptr`, `true`/`false` as keywords), keep in mind it may need
a `<stdbool.h>`/`NULL` fallback once C99 support actually lands, and don't
bake C23-only assumptions deeper into other conventions (naming, error
handling) than necessary.

### CMake structure

`CMakeLists.txt` requires CMake 4.3 and defines three targets:

| Target | Kind | Built from |
| --- | --- | --- |
| `core_objects` | `OBJECT` library | every `src/*.c` except `main.c` (`AIC_SOURCES`) |
| `aic` | `STATIC` library (`libaic.a`) | links `core_objects` |
| `demo` | executable | `src/main.c`, links `aic` |

- `core_objects` carries the public include directory
  (`target_include_directories(... PUBLIC include)`), so anything linking
  `aic` gets `include/` on its include path without repeating it.
- Splitting the compile step (`core_objects`) from the link step (`aic`)
  means the same compiled objects could back more than one output (e.g. a
  future shared library) without recompiling.
- `main.c` is removed from `AIC_SOURCES` with `list(REMOVE_ITEM ...)`
  because it belongs to the demo binary: a static library must not embed
  a `main()`.

Every source file in `src/` other than `main.c` becomes part of the
library automatically, whether it implements a data structure
(`linked_list.c`) or standalone functions (`utils.c`, a future
`binary_search.c`). Adding a module means adding `src/<name>.c` and
`include/<name>.h`; no CMake change is needed.

#### Source collection via `file(GLOB ... CONFIGURE_DEPENDS)`

Sources are collected with a glob instead of an explicit file list:

```cmake
file(GLOB AIC_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)
```

A plain `GLOB` is evaluated only when CMake configures, so a new `.c`
file is silently left out of a build that skips configure (a bare
`cmake --build`). That is why CMake's documentation discourages it.

`CONFIGURE_DEPENDS` closes that gap: the generated build system re-checks
the glob on every build and re-runs configure when its result changes, so
`cmake --build build/debug` picks up a new `src/*.c` file too. It is
supported by the Makefile and Ninja generators, which are the ones this
project uses. The cost is a directory scan on each build, negligible at
this size.

`tests/CMakeLists.txt` collects `tests/test_*.c` the same way, so a new
test file is also picked up without a manual reconfigure.

`CONFIGURE_DEPENDS` is a `file(GLOB)` option only: passed to another
command, such as `list(REMOVE_ITEM ...)`, it has no effect and is treated
as one more list item.

If the source layout changes (e.g. sources split per language standard
for the planned C99 support), revisit whether explicit file lists become
the better trade-off.

### Presets (`CMakePresets.json`)

Each mode defines a matching configure, build, test and workflow preset:

| Preset | Build type | Binary dir | Purpose |
| --- | --- | --- | --- |
| `debug` | `Debug` | `build/debug` | Day-to-day development (default of every `just` recipe) |
| `release` | `Release` | `build/release` | Optimized build; uses the `Unix Makefiles` generator explicitly |
| `asan` | `Debug` (inherits `debug`) | `build/asan` | AddressSanitizer + UBSan, see [Memory Debugging Guide](memory-debugging.md) |

- **Workflow presets** chain configure → build, so `cmake --workflow
  --preset <mode>` always produces a freshly configured, fully built
  tree. This is what `just build` runs.
- **Test presets** set `outputOnFailure`, so `ctest` prints Criterion's
  output for a failing executable. The `asan` test preset also sets
  `ASAN_OPTIONS=abort_on_error=1` and
  `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`; without them UBSan
  only prints a warning and the test still passes.
- **`asan` adds its flags through cache variables**: `CMAKE_C_FLAGS`
  (`-fsanitize=address,undefined -fno-omit-frame-pointer`) and
  `CMAKE_EXE_LINKER_FLAGS` (`-fsanitize=address,undefined`). Both are
  required, or linking fails with undefined `__asan_*`/`__ubsan_*`
  symbols. Inheriting `debug` keeps `-g` and no optimizations.
- **Output directories** are redirected to `build/<mode>/{bin,lib}` (and
  `build/<mode>/tests` for test executables) via
  `CMAKE_RUNTIME_OUTPUT_DIRECTORY` / `CMAKE_LIBRARY_OUTPUT_DIRECTORY` /
  `CMAKE_ARCHIVE_OUTPUT_DIRECTORY`, so the three modes never share
  artifacts.

A new mode (e.g. the future `c99`) is added as one more set of four
presets, not as flags passed by hand.

### `justfile`: ergonomics only

`justfile` is a thin wrapper around the CMake/CTest commands above. It
carries no build logic of its own: CMake and the presets remain the
single source of truth. If a `just` recipe and a raw `cmake` invocation
ever disagree, the `just` recipe is the one to fix.

| Recipe | Runs |
| --- | --- |
| `just build [-m <mode>]` | `cmake --workflow --preset <mode>` (default: `debug`) |
| `just clean` | `rm -rf build/ bin/` (every mode) |
| `just test [-m <mode>] [suite]` | `ctest --preset <mode> [-R "^<suite>$"]` |
| `just test-asan [suite]` | `just build -m asan`, then `ctest --preset asan [-R "^<suite>$"]` |
| `just test-run [-m <mode>] [-f <filter>] <suite>` | `./build/<mode>/tests/<suite> [--filter='<filter>']` |
| `just run [-m <mode>] [binary] [args...]` | `./build/<mode>/bin/<binary> [args...]` (default: `demo`) |
| `just gdb [binary] [args...]` | Builds `debug`, then `gdb -x .gdbinit --args ./build/debug/bin/<binary> [args...]` |
| `just gdb-test [-f <filter>] <suite>` | Builds `debug`, then `gdb -x .gdbinit --args ./build/debug/tests/<suite> -j1 [--filter='<filter>']` |
| `just valgrind [binary] [args...]` | Builds `debug`, then `valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./build/debug/bin/<binary> [args...]` |
| `just valgrind-test [-f <filter>] <suite>` | Builds `debug`, then `valgrind ... --trace-children=yes ./build/debug/tests/<suite> -j1 [--filter='<filter>']` |
| `just fmt [-c\|--check]` | `clang-format -i` (or `--dry-run --Werror`) recursively on `src/`, `include/`, `tests/`, `examples/` |
| `just new <template> <name>` | Submodule (`.just/new.just`) that scaffolds `header`, `source`, `test`, `lib`, or `mod` without overwriting existing files |

- Options (`-m`/`--mode`, `-f`/`--filter`, `-c`/`--check`) come **before**
  positional arguments (e.g. `just test -m release test_utils`). Modes are
  validated against `debug|release|asan`.
- `[suite]` is a test **executable** (`test_utils`), matched exactly; to
  run a single `Test()` case, use `just test-run -f '<filter>' <suite>` or
  call the executable directly with `--filter` (see
  [Criterion Testing Guide](criterion-guide.md)).
- **`just new`** is implemented as a `just` submodule in `.just/new.just`
  (run `just new` with no arguments to list all templates). `header`,
  `source`, and `test` create individual files; `lib` creates
  `include/<name>.h`, `src/<name>.c`, and `tests/test_<name>.c`; `mod`
  creates a standalone module under `src/<name>/` (with its own
  `CMakeLists.txt`) plus `tests/test_<name>.c`. Existing files are never
  overwritten.
- **Exception: `cc` / `ccx`** compile and run a single `src/` file
  directly with `gcc` (`-std=c23 -Wall -Wextra -Iinclude`, plus `-m/--mode`
  and extra flags), outside CMake. They are scratch helpers for quick
  experiments, not a way to build the library.

### Compiler flags

`add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -fanalyzer)`
applies globally to every target:

- `-Wall -Wextra -Wpedantic` — the standard baseline for catching real
  bugs and non-portable constructs early.
- `-Wconversion` — flags implicit narrowing conversions. Relevant here
  because the codebase mixes `int`, `uint32_t`, and `int32_t` for indices
  and lengths (see `index_normalize` in `utils.c`); silent truncation in
  that arithmetic is exactly the kind of bug this flag catches at compile
  time instead of at runtime.
- `-fanalyzer` — GCC's static analyzer, catching a class of issues (e.g.
  double-free, leak-on-early-return) that warnings alone don't reach. It
  caught the double free in `list_clear` during development.
  `.clangd` explicitly removes `-fanalyzer` (and the common typo
  `-fanalyser`) from the flags it passes to clangd, since that flag is
  GCC-specific and clangd doesn't understand it — this is not a
  contradiction, just keeping editor tooling and the real build in sync
  without one crashing on the other's flag.

The build is expected to be **warning-free**; the pull request checklist
requires it.

`CMAKE_EXPORT_COMPILE_COMMANDS ON`, plus the `copy_compile_commands`
custom target, keeps a `compile_commands.json` at the repo root in sync
with the latest configure, so clangd (and any other LSP reading that
file) always sees accurate flags without a manual step. The copy comes
from **whichever preset was built last**: after `just build -m asan` the
editor sees the sanitizer flags until the next `just build`.

### Testing integration

`enable_testing()` plus `pkg_check_modules(Criterion REQUIRED
IMPORTED_TARGET criterion)` wires Criterion in via `pkg-config` rather
than vendoring it or fetching it via `FetchContent` — Criterion is
expected to be a system dependency, consistent with the README listing it
under "Dependencies" rather than as a bundled submodule.

`tests/CMakeLists.txt` turns every `tests/test_*.c` into its own
executable:

- named after the file (`test_linked_list.c` → `test_linked_list`),
- linked against `PkgConfig::Criterion` and `aic`,
- placed in `build/<mode>/tests/`,
- registered in CTest under the same name.

So one CTest entry is one **file**, not one `Test()` case: `ctest` reports
`test_linked_list` as a whole, and Criterion's own output (shown on
failure) names the failing case. Test files have no `main()`; Criterion
provides it.

### Installation (not yet)

The `install(...)` rules at the end of `CMakeLists.txt` (library,
headers, and a `find_package(algorithms-in-c)` export) are commented
out. Until they are enabled, the library is consumed by linking
`build/<mode>/lib/libaic.a` directly, as shown in the README. When they
are enabled, the header rule must install every `include/*.h`, not only
`linked_list.h`.

---

## Naming Conventions

### Quick reference

| Kind | Convention | Example |
| --- | --- | --- |
| Functions, variables, parameters | `snake_case` | `list_push`, `prev_node`, `target_value` |
| Constants, macros, header guards | `UPPER_CASE` | `AIC_LINKED_LIST_H` |
| Structs, enums, typedefs (including function-pointer types) | `PascalCase` | `List`, `ListNode`, `DestroyDataCallback` |
| Files | `snake_case` | `linked_list.c`, `utils.h` |

### Why `snake_case` for functions and variables

Matches the C standard library's own convention (`malloc`, `strlen`,
`errno`) and the Google C++ Style Guide's function/variable naming for
non-class-member code. It also reads unambiguously in a language with no
built-in namespacing: `list_push`, `list_pop`, `list_remove_at` all carry
the module name as a prefix, which is what stands in for a namespace here
(see below).

### Module prefix as a poor man's namespace

Every public function in `linked_list.h` is prefixed `list_*`
(`list_create`, `list_append`, `list_swap`, ...), and every function in
`utils.h` uses no prefix because it's a single, small utility module
(`index_normalize`). C has no namespaces, so the prefix is what prevents
a `utils.c` helper from colliding with an equally-named helper in a future
module. Static (file-local) helpers follow the same prefix
(`list_node_create`, `list_node_get_previous` in `linked_list.c`) even
though they're not visible outside the translation unit — consistency
makes it obvious which module a stack trace or grep result belongs to.

### Why `UPPER_CASE` for constants and macros

Standard C convention (`INT_MAX`, `EINVAL`) and Google Style's rule for
macros. It also visually distinguishes a macro/constant from a function
call at the call site — important in C, where macros can look exactly
like a function call syntactically but behave completely differently
(no scoping, textual substitution, potential double-evaluation of
arguments).

Header guards are the current example in this codebase:
`AIC_LINKED_LIST_H`, `AIC_UTILS_H` in `include/*.h`. The `AIC_` prefix
mirrors the library's own target name (`aic` in `CMakeLists.txt`),
avoiding guard collisions if this library is ever vendored alongside
another project that also has a file named `utils.h`.

### Why `PascalCase` for structs, enums, and every typedef

This is the direct adaptation of the Google C++ Style Guide's type-naming
rule (`MyExcitingClass`, `MyExcitingEnum`) to C, where a `struct` or a
`typedef` is the closest equivalent to a type a caller instantiates.
`PascalCase` visually marks "this identifier names a type," distinct from
`snake_case` functions/variables and `UPPER_CASE` constants — three
non-overlapping visual buckets, so a reader can classify any identifier
on sight without looking up its declaration.

This rule applies uniformly, including to function-pointer typedefs.
`utils.h` names every callback type `PascalCase` with a `Callback` suffix
— `DestroyDataCallback`, `ComparisonCallback`, `SortCallback`,
`IteratorCallback`, `ReduceCallback`, `FilterCallback`, `MapCallback`,
`CopyDataCallback` — because a function pointer is still a type being
passed around and stored, not a function being called directly at that
site; there is no technical reason to carve out a separate, lower-case
convention just because the underlying type happens to be a pointer to a
function.

#### Tag vs. public alias can differ

```c
// linked_list.h
typedef struct LinkedList List;
```

The internal struct tag is `LinkedList`, but the public API only ever
exposes the shorter alias `List`. This is intentional: the tag name
(`LinkedList`) is never spelled out anywhere outside this one line, so it
can afford to be fully descriptive; the alias is what every caller reads
and types repeatedly, so it's kept as short as it can be without becoming
ambiguous. When adding a new opaque type, prefer this same split — a
descriptive tag, paired with the shortest unambiguous public alias — over
forcing the two to match.

---

## Error Handling

### The pattern

```c
bool list_get(const List* list, int position, void** got_value);
```

A function that can fail:

1. **Returns `bool`** — `true` on success, `false` on failure. Nothing
   else about the return value needs to be inspected to know whether the
   call worked.
2. **Writes the real result through an output parameter** (`void**
   got_value` above) — only touched when the function returns `true`.
3. **Sets `errno`** to a specific value (`EINVAL`, `ENOMEM`) when it
   returns `false`, so the caller can distinguish *why* it failed without
   the function needing a bespoke error-code return type.

### Why this shape, specifically

**A `bool` return removes ambiguity that a direct return value can't.**
Many of these functions logically "return" a `void*` — the stored element
in `list_get`, the popped value in `list_pop`. But `nullptr` can be a
perfectly legitimate value a caller stored in the list. If the function
returned that pointer directly, `nullptr` back would be indistinguishable
from "the call failed" vs. "the call succeeded and the real data is
`nullptr`." Splitting the two — a `bool` that means only success/failure,
and an output parameter that carries the real value only when `true` —
removes that ambiguity entirely, for any data type, not just pointers.

**`errno` gives diagnostic detail without inventing a custom error-code
type.** A plain `bool` alone would tell a caller *that* something failed
but not *why* (bad argument vs. out of memory vs. empty list). Rather
than adding a project-specific error enum (and threading it through every
signature, plus a `_strerror`-equivalent to turn it into a message),
`errno` reuses a mechanism every C caller already knows how to check and
report (`perror`, `strerror`). It keeps every function signature focused
on its actual parameters instead of carrying error-plumbing.

### The errno values in use

Only two are used project-wide, deliberately kept to a small, predictable
set:

| Value | Meaning here |
| --- | --- |
| `EINVAL` | Bad argument — `nullptr` where a value was required, an out-of-bounds index, an empty list where an element was expected. |
| `ENOMEM` | `malloc` failed inside a `*_create`/insert path. |

If you need a new failure reason, check whether `EINVAL`/`ENOMEM` already
cover it before reaching for a different `errno` value — a small, known
set is what makes checking `errno` after a `false` return actually useful
to a caller.

**`errno` is always set before returning `false`.** A caller can rely on
checking `errno` immediately after any `false`/failure return without
first checking "did this function even set it." (`utils.c`'s test suite
locks this in: every case resets `errno = 0` before the call, then
asserts its exact value after.)

### Two variations on the pattern

**Scalar-returning helpers skip the output parameter.** When the only
meaningful result *is* a plain scalar with no ambiguous "failure value"
(no pointer involved to be confused with `nullptr`), the function returns
that scalar directly and signals failure through `errno` alone —
no `bool`, no output parameter:

```c
uint32_t list_length(const List* list);
```

It returns a real, usable value even on failure (`0`) — check `errno` if
you need to know whether that value is meaningful or a failure fallback.
This is not a second, competing convention; it's the same principle
(avoid an ambiguous return value) applied to a case where there's no
output parameter to make ambiguous in the first place.

**Clear `errno` before calling a scalar helper and checking it.** These
helpers write `errno` only on failure; on success they leave whatever
value was already there. Code that checks `errno` after one of them must
reset it first, or a stale `EINVAL` from an earlier, unrelated failure
makes a valid call look like a failure:

```c
errno = 0;  // list_length only writes errno on failure.
uint32_t len = list_length(list);
if (errno == EINVAL) {
  return false;
}
```

This is not hypothetical: `list_get` and `list_insert` skipped the reset
and failed valid calls after an earlier failure (regression test:
`linked_list::stale_errno_does_not_break_valid_calls`).

**A `bool` return isn't always an error signal.** `list_is_empty` returns
`bool`, but that boolean *is* the answer to the question being asked —
it's not reporting success/failure of the call itself:

```c
bool list_is_empty(const List* list);
```

Don't assume every `bool`-returning function follows the error-handling
contract above; check whether the function name asks a yes/no question
(`is_*`, `has_*`) or performs an action that can fail (`list_push`,
`list_remove_at`). The former's `bool` is data; the latter's is a status.

---

## API Design Conventions

Rules every container and algorithm in the library follows, so callers
learn them once. The caller-facing explanation, with examples, is in the
[API Usage Guide](usage.md); this section covers what library code must
do.

### Containers store pointers and don't own data by default

A container stores `void*` and never copies or frees the pointed-to data
unless the caller registers a destroy callback (`*_set_destroy_callback`).

**Why:** the container can't tell whether a pointer came from `malloc`,
the stack or a global; freeing it by default would crash on the latter
two. An explicit callback is the only way to know the data is heap-owned,
and how to free it (a `struct` may own nested allocations).

### Output pointers transfer ownership to the caller

A removal function with an output pointer (`list_pop`, `list_remove_at`,
`list_remove_value`) hands the data back and **must not** call the
destroy callback on it. With a `nullptr` output pointer, it destroys the
data instead (if a callback is set).

**Why:** destroying data and then returning a pointer to it would give
the caller a dangling pointer. The single helper that implements this
(`list_node_remove`) is the place to reuse, not re-implement.

### Functions that return a new container document data sharing

Every function that builds a new container (`list_filter`, `list_map`,
`list_copy`, …) states in its header whether the result **shares** data
pointers with the source or holds **new** data, and what that means for
destroy callbacks.

**Why:** sharing data between two containers that both have a destroy
callback is a double free; new data without one is a leak. The caller
can only get this right if the contract says which case applies.

### Callbacks

- **Receive element data, never internal nodes.** Node types are private
  to the `.c` file; exposing them lets callbacks corrupt the links.
- **Take `void* context` as the last parameter**, forwarded unchanged from
  the public call. C has no closures, so without it stateful callbacks
  need globals (not reentrant, not thread-safe). A fixed position means
  every callback in the library has the same shape.
- **Return what the operation needs**: `int` for ordering
  (`ComparisonCallback`, <0/0/>0), `bool` for filtering, `void*` for
  producing a value, `void` when the callback only acts.
- **Reuse the existing types in `include/utils.h`** before adding new
  ones, e.g. a generic sort takes a `ComparisonCallback`, not a new
  comparator type.
- **Validate the callback pointer** like any other argument: a `nullptr`
  callback fails with `EINVAL` (`list_remove_value` doesn't yet, see
  [#1](https://github.com/kelthon/algorithms-in-c/issues/1)).

---

## Types, Indices & const

### Lengths and indices

| Kind | Type | Why |
| --- | --- | --- |
| Length / count / normalized index | `uint32_t` | Never negative; fixed width across platforms |
| Caller-facing position | `int` | Negative positions count from the end (`-1` is the last element) |

Normalize a position with `index_normalize` once, at the start of the
function, and work with the resulting `uint32_t` afterwards.

**Watch the unsigned edge cases:**

- `length - 1` on an empty container wraps to `UINT32_MAX` instead of
  `-1`. Handle the empty case before subtracting (this was the
  `list_append` bug).
- Branch on the **normalized** index, not on the raw position: `-length`
  and `0` both name the first element, so a check like
  `if (position == 0)` misses half of the cases.

### Never negate a signed value without converting first

`-x` overflows when `x` is the minimum value of its type
(`INT32_MIN`), which is undefined behavior. Convert to unsigned first,
where negation is well defined and wraps:

```c
uint32_t distance = -(uint32_t)position;  // not (uint32_t)(-position)
```

`just test-asan` (UBSan) reports the signed version as
`negation of -2147483648 cannot be represented in type 'int'`.
`index_normalize` previously used it (fixed in
[#4](https://github.com/kelthon/algorithms-in-c/issues/4)).

### `const` means "does not modify the structure"

A function takes `const T*` only if it does not modify the structure,
**including through its internal nodes**. The compiler doesn't enforce
the second part: a `const List*` still gives access to non-const node
pointers, so writing a node's `data` or `next` compiles fine.

**Why:** `const` in a signature is a promise to the caller. Functions that
reorder or swap elements (`list_reverse`, `list_sort`) take a non-const
pointer even when the compiler would accept `const`. `list_swap`
previously took `const List*` (fixed in
[#5](https://github.com/kelthon/algorithms-in-c/issues/5)).

---

## Includes Organization

### The three groups

Every `.c` file (and every `.h` file with dependencies) groups its
includes into up to three blocks, in this order, separated by a blank
line between each group present:

1. **The file's own matching header** (`.c` files only) — e.g.
   `linked_list.c` includes `"linked_list.h"` first.
2. **Standard library / third-party headers** — angle brackets, sorted
   alphabetically within the group.
3. **This project's own headers** — quotes, sorted alphabetically within
   the group.

```c
// src/linked_list.c
#include "linked_list.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>

#include "utils.h"
```

```c
// include/linked_list.h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "utils.h"
```

This is the direct adaptation of the Google C++ Style Guide's include
order (a file's own header first, proving early that the header is
self-sufficient, followed by system headers, then other libraries', then
the project's own — each block alphabetized) to a C project with a flat
`src/`/`include/` layout instead of Google's multi-library tree.

### Why the file's own header goes first

Putting `"linked_list.h"` at the very top of `linked_list.c` means that
header is compiled standalone before anything else is pulled in. If
`linked_list.h` were silently relying on some type or macro defined by a
header included *after* it in the `.c` file, this ordering surfaces that
missing dependency as a compile error immediately — instead of the
`.c` file accidentally "fixing" the header's own incompleteness.

### Why this is done manually, not by clang-format

`.clang-format` sets `SortIncludes: false` and `IncludeBlocks: Preserve`.
This is deliberate: clang-format is told to leave include blocks exactly
as written rather than re-sorting or re-merging them, so the three-group
structure above is a discipline the author applies by hand on every edit,
not something the formatter enforces or could silently rearrange.

### A cautionary example

An earlier revision of `linked_list.c` had `<asm-generic/errno-base.h>`
included directly, ahead of `<errno.h>` — a header an editor's
auto-import feature can insert because it's where `EINVAL`/`ENOMEM` are
*ultimately* defined on Linux, but which should never be included
directly: `<errno.h>` alone is the portable, correct include, and already
pulls in everything needed. This has since been removed. When an
editor auto-inserts an include, verify it's the header you actually meant
to depend on before keeping it — auto-import optimizes for "this symbol
resolves," not for "this is the correct, portable header to depend on."

---

## Documentation & Tests

### Language

Everything in the repository is written in **English**: docstrings,
comments, documentation, commit messages, issues and pull requests.

### Two layers of documentation

This project has a public interface (`include/*.h`) and private
implementations (`src/*.c`, `tests/*.c`). Each layer documents differently.

| Layer | Style | Purpose |
| --- | --- | --- |
| `include/*.h` (public) | Simplified Doxygen | Contract for callers: what it does, params, return, edge cases |
| `src/*.c`, `tests/*.c` | One-line docstring + punctual comments | Quick orientation for maintainers, plus the *why* behind non-obvious decisions |

#### Headers (`.h`): simplified Doxygen

Headers are the primary interface people read before using the library, so
they carry the full contract. Every file starts with a file-level block:

```c
/**
 * @file linked_list.h
 * @brief Module for a dynamic singly linked list.
 *
 * Short paragraph on what the module is for.
 *
 * @author Your Name
 * @date YYYY-MM-DD
 */
```

Every public function, type, and macro gets a brief block above its
declaration:

```c
/**
 * @brief Removes and returns the value at the head of the list.
 *
 * @param list Target list.
 * @param popped_value Output pointer that receives the removed value.
 * @returns true on success, false if the list is empty or invalid
 * (errno set).
 */
bool list_pop(List* list, void** popped_value);
```

Rules of thumb:

- Keep `@brief` to one line. Add a short paragraph only if the one-liner
  isn't enough to understand the contract (e.g. ownership rules, negative
  index handling).
- Document every parameter with `@param`, and the return value with
  `@returns`, including how failure is signaled (return value, `errno`,
  output pointer left untouched, etc.).
- Simple types (typedefs, trivial getters) can use a single `@brief` line
  with no `@param`/`@returns`.
- Don't repeat implementation details that belong in the `.c` file (data
  structure internals, algorithmic steps). The header describes the
  contract, not the implementation.

#### Implementation files (`.c`): simple docstrings + punctual comments

Implementation files are read by maintainers who already know the contract
from the header. Repeating full Doxygen here is noise. Instead:

**File header** — one line, not Doxygen, just enough to say what this file
implements:

```c
// Implementation of the singly linked list declared in linked_list.h.
```

**Per-function docstring** — one line with `///` above every function
(static or public), restating *what* it does in implementation terms:

```c
/// Walks the list and returns the node at the given index.
static ListNode* list_node_get(const List* list, uint32_t index) {
  ...
}
```

This one-liner is allowed to be "what", not "why" — it exists so a reader
scanning the file doesn't have to parse the body to know each function's
purpose.

**Punctual comments** — regular `//` comments placed at the exact line that
needs it, used *only* to explain **why**, never to restate **what** the
next line already says in code. Add one when:

- a design decision isn't obvious from the code (e.g. why a sentinel node
  is used instead of a null check),
- a workaround exists for a specific bug or platform quirk,
- an edge case or invariant would surprise a future reader,
- a piece of logic silently relies on something non-local (ordering,
  overflow, a callback contract).

```c
uint32_t distance_from_end = (uint32_t)(-position);

// Prevents wrap around and invalid access.
if (distance_from_end > max) {
  errno = EINVAL;
  return 0;
}
```

If you can't explain *why* a comment is needed beyond "it helps to know
what this does," and the code isn't already doing that, don't add it.
Prefer renaming a variable/function over adding an explanatory comment
when possible.

#### Tests (`tests/*.c`)

Same rules as implementation files, applied to test suites:

- One-line file comment describing which module/suite is under test.
- No per-`Test()` docstring is required when the test name already says
  what's being checked (`push_single_element`).
- Add a punctual comment when a case tests something non-obvious: a
  boundary condition, a regression for a specific bug, or why a test is
  temporarily disabled.

```c
// Disabled until list_from/list_copy are implemented.
/*
Test(linked_list, list_from) {
  ...
}
*/
```

#### What must be tested

- **Every bug fix gets a regression test**, with a comment naming the bug
  it guards against. It must fail before the fix and pass after.
- **A known bug without a fix gets its test anyway, disabled**: mark it
  `.disabled = true` and explain the cause in a comment (and link the
  issue). It shows up as skipped instead of being forgotten; removing
  the flag is part of the fix.
- **Exception: functions that are declared but not defined.** A disabled
  test is still compiled and linked, so tests for them stay commented
  out until the function exists.
- **Cover the edges, not only the happy path**: empty container, single
  element, first/last position, negative and out-of-bounds indices,
  `nullptr` arguments (and the resulting `errno`), and ownership (destroy
  callback called or not).
- **Check the return value before dereferencing an output pointer**
  (`cr_assert` on the call first), so a failure is reported as a failed
  assertion instead of a crash.
- **`just test-asan` must pass** before merging: Criterion doesn't fail a
  test for leaks or undefined behavior on its own.

How to write and run the tests: [Criterion Testing Guide](criterion-guide.md).
How to debug memory errors: [Memory Debugging Guide](memory-debugging.md).
