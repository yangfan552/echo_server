cmake_minimum_required(VERSION 3.15)
project(EchoServer)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -pthread")

add_executable(echo_server main.cpp ThreadPool.cpp)
target_link_libraries(echo_server pthread)