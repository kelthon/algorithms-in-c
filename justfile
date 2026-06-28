# Toolchain shortcuts to simplify CMake usage for this project

# Shows this list
default:
  @just --list

# Generates build files and compiles the project (modes: debug, release)
build mode="debug":
  cmake --workflow --preset {{mode}}

# Runs the project's automated tests
test mode="debug":
  ctest --preset {{mode}}

# Removes all generated build artifacts
clean:
  rm -rf build/
