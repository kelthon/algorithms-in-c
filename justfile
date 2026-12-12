# Project command runner for algorithms-in-c (requires just >= 1.55).
# Run `just` or `just help` to see all available recipes and examples.

presets := "debug|release|asan"

[private]
default: help

# Show all commands and common usage examples
help:
    @just --list --unsorted
    @echo ""
    @echo "Presets (-m/--mode): debug (default), release, asan"
    @echo "Scaffolding: run \`just new\` to list available templates"
    @echo ""
    @echo "Examples:"
    @echo "  just build -m release"
    @echo "  just test -m asan test_utils"
    @echo "  just test-run -f 'index_normalize/*' test_utils"
    @echo "  just gdb-test -f 'index_normalize/negative_index_valid' test_utils"
    @echo "  just valgrind demo"
    @echo "  just fmt --check"
    @echo "  just new lib stack"
    @echo "  just new mod graph"

# Configure and build using a CMake workflow preset
[group('build')]
[arg("mode", long, short, pattern=presets)]
build mode="debug":
    cmake --workflow --preset {{ mode }}

# Remove generated build artifacts
[group('build')]
clean:
    rm -rf build/ bin/

# Run all tests or a specific test suite via CTest
[group('test')]
[arg("mode", long, short, pattern=presets)]
test suite="" mode="debug":
    ctest --preset {{ mode }} {{ if suite != "" { "-R ^" + suite + "$" } else { "" } }}

# Build and run tests with ASan + UBSan
[group('test')]
test-asan suite="": (build "asan") (test suite "asan")

# Run a single Criterion test suite with an optional --filter pattern
[group('test')]
[arg("mode", long, short, pattern=presets)]
[arg("filter", long, short)]
test-run suite filter="" mode="debug":
    ./build/{{ mode }}/tests/{{ suite }} {{ if filter != "" { "--filter=" + quote(filter) } else { "" } }}

# Run a built binary (extra args are forwarded)
[group('run')]
[arg("mode", long, short, pattern=presets)]
run binary="demo" mode="debug" *args:
    ./build/{{ mode }}/bin/{{ binary }} {{ args }}

# Debug a Criterion test with GDB and .gdbinit
[group('debug')]
[arg("filter", long, short)]
gdb-test suite filter="": (build "debug")
    gdb -x .gdbinit --args ./build/debug/tests/{{ suite }} -j1 {{ if filter != "" { "--filter=" + quote(filter) } else { "" } }}

# Debug a built binary with GDB and .gdbinit
[group('debug')]
gdb binary="demo" *args: (build "debug")
    gdb -x .gdbinit --args ./build/debug/bin/{{ binary }} {{ args }}

# Run a binary under Valgrind (debug build)
[group('debug')]
valgrind binary="demo" *args: (build "debug")
    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./build/debug/bin/{{ binary }} {{ args }}

# Run a Criterion test suite under Valgrind (debug build)
[group('debug')]
[arg("filter", long, short)]
valgrind-test suite filter="": (build "debug")
    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --trace-children=yes \
        ./build/debug/tests/{{ suite }} -j1 {{ if filter != "" { "--filter=" + quote(filter) } else { "" } }}

# Format C sources/headers (use -c/--check to verify without modifying)
[group('tools')]
[arg("check", long, short, value="--dry-run --Werror")]
fmt check="-i":
    find src include tests examples -type f \( -name '*.c' -o -name '*.h' \) -exec clang-format {{ check }} {} +

# Quick single-file compile (outside CMake)
[group('tools')]
[arg("mode", long, short, pattern=presets)]
cc file mode="debug" *flags:
    mkdir -p bin
    gcc -std=c23 -Wall -Wextra -Iinclude \
        {{ if mode == "release" { "-O2" } else if mode == "asan" { "-g -O1 -fsanitize=address,undefined" } else { "-g -O0" } }} \
        src/{{ file }} {{ flags }} -o bin/{{ file_stem(file) }}.out

# Quick single-file compile & run
[group('tools')]
[arg("mode", long, short, pattern=presets)]
ccx file mode="debug" *args: (cc file mode)
    ./bin/{{ file_stem(file) }}.out {{ args }}

# Scaffold headers, sources, tests, libs, and modules (run `just new` to list)
[group('tools')]
mod new '.just/new.just'

