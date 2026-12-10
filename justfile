# Convenience commands for common CMake development tasks.

default: help

cc file mode="debug":
    #!/usr/bin/env bash
    gcc src/{{ file }} -o bin/"${file%.*}".out

ccx file: (cc file)
    #!/usr/bin/env bash
    ./bin/"${file%.*}".out


# Configures and builds the project using the specified CMake preset.
build mode="debug":
    cmake --workflow --preset {{ mode }}

# Runs the test suite or a specific test using the specified CTest preset.
test testname="" mode="debug":
    @if [ -n "{{ testname }}" ]; then \
        ctest --preset {{ mode }} -R "^{{ testname }}$"; \
    else \
        ctest --preset {{ mode }}; \
    fi

# Builds with AddressSanitizer + UBSan and runs the tests (or one test).
test-asan testname="": (build "asan")
    @if [ -n "{{ testname }}" ]; then \
        ctest --preset asan -R "^{{ testname }}$"; \
    else \
        ctest --preset asan; \
    fi

# Runs a built binary directly.
run binary="demo" mode="debug":
    ./build/{{ mode }}/bin/{{ binary }}

# Removes all generated build artifacts.
clean:
    rm -rf build/

# Shows command help
help:
    @echo "CMake command runner written using justfile"
    @echo ""
    @echo "Usage:"
    @echo "  just <command> [arguments]"
    @echo ""
    @echo "Commands:"
    @echo "  build [mode]                 Configure and build the project."
    @echo "                               → cmake --workflow --preset <mode>"
    @echo "                               mode: debug (default), release, asan"
    @echo ""
    @echo "  clean                        Remove generated build artifacts."
    @echo "                               → rm -rf build"
    @echo ""
    @echo "  help                         Show this message."
    @echo ""
    @echo "  test [tname] [mode]          Run all tests or a specific test."
    @echo "                               → ctest --preset <mode> [-R <testname>]"
    @echo "                               testname: optional"
    @echo "                               mode: debug (default), release, asan"
    @echo ""
    @echo "  test-asan [tname]            Build with sanitizers and run the tests."
    @echo "                               → cmake --workflow --preset asan"
    @echo "                               → ctest --preset asan [-R <testname>]"
    @echo ""
    @echo "  run                          Run a built binary"
    @echo "                               binary: default(demo)"
    @echo "                               mode: debug (default), release"
    @echo ""
