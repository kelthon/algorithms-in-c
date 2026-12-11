cmake_minimum_required(VERSION 4.3)
project(algorithms-in-c VERSION 1.0 LANGUAGES C)

# Sets the project standard to C23
set(CMAKE_C_STANDARD 23)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# Sets the outputs directories in build folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Enables compilation database generation for LSP support (e.g., clangd)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Configures global compiler warnings and strictness
add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -fanalyzer)

# Compiles all source files into the aic library
file(GLOB AIC_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
)

# Excludes main.c, which belongs to the demo executable, not the library
list(REMOVE_ITEM AIC_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c"
)

add_library(core_objects OBJECT ${AIC_SOURCES})

target_include_directories(core_objects PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_library(aic STATIC)
target_link_libraries(aic PUBLIC core_objects)

# Adds demo target
add_executable(demo "${CMAKE_CURRENT_SOURCE_DIR}/src/main.c")
target_link_libraries(demo PUBLIC aic)

# Copies compile_commands.json to source root for LSP support
add_custom_target(copy_compile_commands ALL
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${CMAKE_BINARY_DIR}/compile_commands.json
    ${CMAKE_SOURCE_DIR}/compile_commands.json
)

# Enables testing
enable_testing()

# Finds and configures pkg-config
find_package(PkgConfig REQUIRED)

# Finds Criterion
pkg_check_modules(Criterion REQUIRED IMPORTED_TARGET criterion)

# Adds tests directory
add_subdirectory(tests)

# 1. Configure installation rules for the library and headers
# install(TARGETS aic
#    EXPORT aic-targets
#    LIBRARY DESTINATION lib
#    ARCHIVE DESTINATION lib
# )

# 2. Configure installation rules for the header files
# install(FILES include/linked_list.h DESTINATION include)

# 3. This step generates the necessary metadata for other CMake projects to find and use
# the 'aic' library using 'find_package(algorithms-in-c)'.
# install(EXPORT aic-targets
#    FILE
#        algorithms-in-cConfig.cmake
#    NAMESPACE aic::
#    DESTINATION
#        lib/cmake/algorithms-in-c
# )
