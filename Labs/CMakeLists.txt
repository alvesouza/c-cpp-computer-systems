# Labs build: C17 + C++20, warnings on, optional sanitizers.
#   cmake -S Labs -B Labs/build [-G "MinGW Makefiles"|Ninja] [-DSANITIZE=ON] [-DCMAKE_BUILD_TYPE=Debug]
#   cmake --build Labs/build
# Add a lab by appending add_subdirectory() or add_executable() lines below.
cmake_minimum_required(VERSION 3.20)
project(c_cpp_computer_systems_labs C CXX)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
  add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wno-sign-conversion)
elseif(MSVC)
  add_compile_options(/W4)
endif()

option(SANITIZE "Build with -fsanitize=address,undefined when the toolchain supports it" OFF)
if(SANITIZE)
  include(CheckCSourceCompiles)
  set(CMAKE_REQUIRED_FLAGS "-fsanitize=address,undefined")
  set(CMAKE_REQUIRED_LINK_OPTIONS "-fsanitize=address,undefined")
  check_c_source_compiles("int main(void){return 0;}" HAVE_ASAN_UBSAN)
  unset(CMAKE_REQUIRED_FLAGS)
  unset(CMAKE_REQUIRED_LINK_OPTIONS)
  if(HAVE_ASAN_UBSAN)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
  else()
    # MinGW-w64 gcc ships no libasan/libubsan: use WSL2/Linux (or clang on Linux) for sanitizer runs.
    message(WARNING "SANITIZE=ON but this toolchain cannot link -fsanitize=address,undefined; building without sanitizers")
  endif()
endif()

add_executable(hello_c   lab-01-toolchain-abstract-machine/hello.c)
add_executable(hello_cpp lab-01-toolchain-abstract-machine/hello.cpp)
add_subdirectory(lab-13-cpp-templates-stl)
