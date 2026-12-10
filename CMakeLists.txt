cmake_minimum_required(VERSION 3.20) # 建议降级到稳定版本，4.4 可能过于超前导致兼容问题
project(ClickRun)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(ClickRun ClickRun-main.cpp)

# 链接 winmm
target_link_libraries(ClickRun PRIVATE winmm)

# 优化链接选项：静态链接 GCC 和 STD C++ 库，但保留线程库动态链接以避免报错
if(MINGW)
    target_link_options(ClickRun PRIVATE
            -static-libgcc
            -static-libstdc++
            -Wl,--kill-at
    )
endif()