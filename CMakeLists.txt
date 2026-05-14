cmake_minimum_required(VERSION 3.20)
project(itch CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Default to Release if no build type given
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Export compile_commands.json so editors and clang-tidy work cleanly
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_options(
    -Wall -Wextra -Wpedantic -Wshadow
    -Werror=return-type
)

# Release: full optimization, frame pointers retained so perf can unwind cleanly.
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG -march=native -fno-omit-frame-pointer -g")

# Debug: address + UB sanitizers, no optimization.
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g -fsanitize=address,undefined")
set(CMAKE_EXE_LINKER_FLAGS_DEBUG "-fsanitize=address,undefined")

add_executable(itch
    src/main.cpp
    src/parser.cpp
    src/event.cpp
    src/book_state.cpp
)
target_include_directories(itch PRIVATE include third_party)
