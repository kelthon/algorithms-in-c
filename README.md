# algorithms-in-c

This repository contains implementations of fundamental data structures in C — including linked lists, stacks, and queues — packaged as a static library using CMake. It was developed during the Computer Science course at Universidade Federal do Cariri (UFCA) to consolidate learning and serve as a reference for future studies and projects.

## What is this project?

If you are new to C, here is some context:

- A **static library** is a compiled file (`.a`) that you can reuse across multiple projects. Instead of rewriting the same data structure code every time, you build it once and link it into your program at compile time.
- **CMake** is a tool that generates the build instructions for your project. It figures out which files need to be compiled and in what order, so you do not have to do it manually.
- **just** is a command runner. Think of it as a shortcut layer — instead of remembering long CMake commands, you run short commands like `just build` or `just test`.
- **Criterion** is a testing framework for C. It lets you write automated tests to verify that your functions work correctly.

## Dependencies

Before building this project, you need to have the following tools installed:

| Tool | Purpose |
| --- | --- |
| CMake | Generates the build system |
| GCC or Clang | C compiler that actually compiles the code |
| just | Shorthand command runner (optional but recommended) |
| Criterion | Automated testing framework |
| Clang-Format | Code formatter |

## Installation Guide

### 1. Clone the repository

Cloning downloads a copy of this project to your machine. Run the following command in your terminal:

```bash
git clone https://github.com/kelthon/algorithms-in-c.git
```

This will create a folder called `algorithms-in-c` in your current directory.

### 2. Enter the project folder

Navigate into the folder that was just created:

```bash
cd algorithms-in-c
```

All commands from this point forward must be run from inside this folder.

### 3. Build the library

Building compiles the C source files and produces the static library file (`libaic.a`). You can build in two modes:

- **debug** — includes extra information for debugging (default)
- **release** — optimized for performance, without debug info

**Using just (recommended):**

```bash
just build             # builds in debug mode (default)
just build -m release  # builds in release mode
```

**Using CMake directly:**

```bash
cmake --workflow --preset debug    # builds in debug mode
cmake --workflow --preset release  # builds in release mode
```

> To see all available `just` commands, run `just` with no arguments.

After building, the compiled library will be inside the `build/` folder.

## Running Tests

The project includes automated tests that verify each data structure works as expected. To run them:

**Using just:**

```bash
just test                        # runs all tests in debug mode (default)
just test test_utils             # runs only one test executable (debug)
just test -m release             # runs all tests in release mode
just test -m release test_utils  # runs only one test executable (release)
```

> Flags like `-m` / `--mode` (`debug`, `release`, `asan`) go before positional arguments. To run a single Criterion case by filter, use `just test-run -f 'suite/case' test_utils`.

**Using CMake directly:**

```bash
ctest --preset debug
ctest --preset release
ctest --preset debug -R '^test_utils$'   # only one test executable
```

To run the tests with AddressSanitizer and UndefinedBehaviorSanitizer (catches leaks, use-after-free, double free and undefined behavior):

```bash
just test-asan             # all tests
just test-asan test_utils  # only one test executable
```

To write new tests, see the [Criterion testing guide](docs/criterion-guide.md). To debug memory errors, see the [Memory Debugging Guide](docs/memory-debugging.md).

## Usage

Once the library is built, you can use it in your own C programs.

### 1. Include the header

Each data structure has its own header in `include/`. At the top of your `.c` file, include the one you need:

```c
#include <stdio.h>

#include "linked_list.h"

int main(void) {
  List* numbers = list_create();
  int values[] = {10, 20, 30};

  // The list stores pointers: it does not copy the values.
  for (int i = 0; i < 3; i++) {
    list_push(numbers, &values[i]);
  }

  int* first = nullptr;
  if (list_get(numbers, 0, (void**)&first)) {
    printf("first element: %d\n", *first);  // 30, since push inserts at the head
  }

  list_delete(&numbers);
  return 0;
}
```

The list never owns the data unless you register a destroy callback with `list_set_destroy_callback`. See `src/main.c` for an example with heap-allocated values; run it with `just run`.

The [API Usage Guide](docs/usage.md) explains ownership, callbacks and error handling in detail.

### 2. Compile and link your program

When compiling, you need to tell the compiler where to find the headers (`-I`), where to find the library (`-L`) and which library to link (`-laic`):

```bash
gcc -std=c2x my_program.c -o my_program -I ./include -L ./build/debug/lib -laic
```

- `-std=c2x` — the headers use C23 features (`nullptr`, `bool`); use `-std=c23` on GCC 14+ or recent Clang
- `-I ./include` — tells the compiler where the header files are located
- `-L ./build/debug/lib` — tells the compiler where the library file is located
- `-laic` — tells the compiler to link against `libaic.a`

## Contributing

Branches, commit convention, issues and pull requests are described in
[CONTRIBUTING.md](CONTRIBUTING.md). How the code is written is described
in the [Code Guidelines](docs/code-guidelines.md).

## License

This repository is licensed under the [MIT License](./LICENSE).
