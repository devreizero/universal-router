set(CMAKE_C_COMPILER clang)
set(CMAKE_CXX_COMPILER clang++)

cmake_minimum_required(VERSION 3.10)
project(universalrouter C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

link_libraries(rt)

include_directories(${CMAKE_SOURCE_DIR}/common/include)

add_subdirectory(daemon)
add_subdirectory(client)