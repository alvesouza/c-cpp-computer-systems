# Lab 13 (original lab): small_vector<T, N>. Added to the Labs build by Labs/CMakeLists.txt.
add_executable(lab13_test  test_small_vector.cpp)
add_executable(lab13_bench bench_small_vector.cpp)

# The allocation counts come from a replaced global operator new (alloc_count.hpp). GCC may delete
# new/delete pairs (-fallocation-dce) and, from GCC 15, assumes operator new touches no global
# state, so it moves the counter reads across the calls. Both make the counts wrong: turn them off.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_compile_options(lab13_test  PRIVATE -fno-allocation-dce)
  target_compile_options(lab13_bench PRIVATE -fno-allocation-dce)
  if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 15)
    target_compile_options(lab13_test  PRIVATE -fno-assume-sane-operators-new-delete)
    target_compile_options(lab13_bench PRIVATE -fno-assume-sane-operators-new-delete)
  endif()
endif()
