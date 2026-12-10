cmake_minimum_required(VERSION 4.4)
project(ClickRun)

set(CMAKE_CXX_STANDARD 20)

add_executable(ClickRun ClickRun-main.cpp)
target_link_libraries(ClickRun winmm)