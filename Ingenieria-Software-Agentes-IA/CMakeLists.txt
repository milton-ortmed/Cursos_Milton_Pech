cmake_minimum_required(VERSION 3.14)
project(uart_ring_buffer VERSION 1.0.0 LANGUAGES CXX)

enable_testing()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti")

find_package(GTest REQUIRED)
set(THREADS_PREFER_PTHREAD_FLAG TRUE)
find_package(Threads REQUIRED)

add_executable(test_ring_buffer
  tests/test_ring_buffer.cpp
)

target_link_libraries(test_ring_buffer PRIVATE GTest::GTest Threads::Threads)

add_test(NAME ring_buffer_tests
  COMMAND test_ring_buffer)
set_tests_properties(ring_buffer_tests PROPERTIES TIMEOUT 30)
