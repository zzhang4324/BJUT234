cmake_minimum_required(VERSION 3.16)
project(pgm_repro LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

add_library(pgmrepro_core STATIC
    src/keys_io.cpp
    src/query_gen.cpp
    src/pla.cpp
    src/pgm_bin.cpp
    src/pgm_rec.cpp
)
target_include_directories(pgmrepro_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
    target_compile_options(pgmrepro_core PRIVATE /W4)
else()
    target_compile_options(pgmrepro_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()

foreach(test_name IN ITEMS test_keys_io test_lower_bound test_pla test_pgm_rec test_pla_oracle)
    add_executable(${test_name} tests/${test_name}.cpp)
    target_link_libraries(${test_name} PRIVATE pgmrepro_core)
    add_test(NAME ${test_name} COMMAND ${test_name})
endforeach()

add_executable(bench_lower_bound bench/bench_lower_bound.cpp)
target_link_libraries(bench_lower_bound PRIVATE pgmrepro_core)

add_executable(bench_pgm_bin bench/bench_pgm_bin.cpp)
target_link_libraries(bench_pgm_bin PRIVATE pgmrepro_core)

add_executable(bench_pgm_rec bench/bench_pgm_rec.cpp)
target_link_libraries(bench_pgm_rec PRIVATE pgmrepro_core)
