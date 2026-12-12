# Scaffolding templates for algorithms-in-c (`just new <template> <name>`).
# Runs from the repository root regardless of the caller's working directory.

set working-directory := '..'

[private]
default:
    @just --list new --unsorted

# Create a header file (<dir>/<name>.h) with Doxygen banner and AIC_ include guard
header name dir="include":
    #!/usr/bin/env bash
    set -euo pipefail
    mkdir -p "{{ dir }}"
    out="{{ dir }}/{{ name }}.h"
    if [[ -e "$out" ]]; then
        echo "Error: $out already exists" >&2
        exit 1
    fi
    cat << EOF > "$out"
    /**
     * @file {{ name }}.h
     * @brief
     *
     * @author $(whoami)
     * @date $(date -I)
     */
    #ifndef AIC_{{ shoutysnakecase(name) }}_H
    #define AIC_{{ shoutysnakecase(name) }}_H

    #endif // AIC_{{ shoutysnakecase(name) }}_H
    EOF

# Create a C source file (<dir>/<name>.c) including <name>.h
source name dir="src":
    #!/usr/bin/env bash
    set -euo pipefail
    mkdir -p "{{ dir }}"
    out="{{ dir }}/{{ name }}.c"
    if [[ -e "$out" ]]; then
        echo "Error: $out already exists" >&2
        exit 1
    fi
    cat << EOF > "$out"
    #include "{{ name }}.h"
    EOF

# Create a Criterion test suite (<dir>/test_<name>.c)
test name dir="tests":
    #!/usr/bin/env bash
    set -euo pipefail
    mkdir -p "{{ dir }}"
    out="{{ dir }}/test_{{ name }}.c"
    if [[ -e "$out" ]]; then
        echo "Error: $out already exists" >&2
        exit 1
    fi
    cat << EOF > "$out"
    #include "{{ name }}.h"

    #include <criterion/criterion.h>
    #include <criterion/new/assert.h>

    TestSuite({{ name }});

    Test({{ name }}, is_defined) {
        cr_assert(1);
    }
    EOF

# Create a library unit (include/<name>.h + src/<name>.c + tests/test_<name>.c) and register it in src/CMakeLists.txt
lib name: (header name) (source name) (test name)
    #!/usr/bin/env bash
    set -euo pipefail
    cmake="src/CMakeLists.txt"
    if ! grep -q '# aic:sources' "$cmake" || ! grep -q '# aic:headers' "$cmake"; then
        echo "Error: missing '# aic:sources' or '# aic:headers' marker in $cmake" >&2
        exit 1
    fi
    if ! grep -Fq "{{ name }}.c" "$cmake"; then
        awk -v src="    {{ name }}.c" -v hdr='      ${PROJECT_SOURCE_DIR}/include/{{ name }}.h' '
            /# aic:sources/ { print src }
            /# aic:headers/ { print hdr }
            { print }
        ' "$cmake" > "$cmake.tmp" && mv "$cmake.tmp" "$cmake"
    fi

# Create a standalone module (src/<name>/{<name>.h,<name>.c,CMakeLists.txt} + tests/test_<name>.c) and register it in src/CMakeLists.txt
mod name: (header (name) ("src/" + name)) (source (name) ("src/" + name)) (test name)
    #!/usr/bin/env bash
    set -euo pipefail
    mod_cmake="src/{{ name }}/CMakeLists.txt"
    if [[ -e "$mod_cmake" ]]; then
        echo "Warning: $mod_cmake already exists, skipping" >&2
    else
    cat << 'EOF' > "$mod_cmake"
    add_library({{ name }} STATIC)

    target_sources({{ name }}
      PRIVATE
        {{ name }}.c
      PUBLIC
        FILE_SET HEADERS
        BASE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}
        FILES
          {{ name }}.h
    )
    EOF
    fi

    root_cmake="src/CMakeLists.txt"
    if ! grep -q '# aic:modules' "$root_cmake"; then
        echo "Error: missing '# aic:modules' marker in $root_cmake" >&2
        exit 1
    fi
    if ! grep -Fq "add_subdirectory({{ name }})" "$root_cmake"; then
        awk -v subdir="add_subdirectory({{ name }})" -v link="target_link_libraries(aic PUBLIC {{ name }})" '
            /# aic:modules/ { print subdir; print link; print "" }
            { print }
        ' "$root_cmake" > "$root_cmake.tmp" && mv "$root_cmake.tmp" "$root_cmake"
    fi
