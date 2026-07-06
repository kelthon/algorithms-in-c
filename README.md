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
just build          # builds in debug mode (default)
just build release  # builds in release mode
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
just test          # runs tests in debug mode (default)
just test release  # runs tests in release mode
```

**Using CMake directly:**

```bash
ctest --preset debug
ctest --preset release
```

## Usage

Once the library is built, you can use it in your own C programs.

### 1. Include the header

At the top of your `.c` file, include the library header:

```c
#include <aic.h>

int main(void) {
  List *numbers = list_create();

  for (size_t i = 0; i < 10; i++) {
    list_append(numbers, i);
  }

  list_delete(numbers, NULL);
  return 0;
}
```

### 2. Compile and link your program

When compiling, you need to tell the compiler where to find the library (`-L`) and which library to link (`-laic`):

```bash
gcc my_program.c -o my_program -L ./build/debug -laic
```

- `-L ./build/debug` — tells the compiler where the library file is located
- `-laic` — tells the compiler to link against `libaic.a`

## Contributing

1. Fork this repository and clone your fork
2. Create a new branch for your changes
3. Make your changes and commit them
4. Push your branch and open a Pull Request

## License

This repository is licensed under the [MIT License](./LICENSE).
