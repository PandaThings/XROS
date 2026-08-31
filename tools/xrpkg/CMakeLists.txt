cmake_minimum_required(VERSION 3.16)
project(xrpkg CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(xrpkg xrpkg.cpp)
target_compile_options(xrpkg PRIVATE -Wall -Wextra -Wno-unused-parameter)
target_link_libraries(xrpkg PRIVATE stdc++fs)

install(TARGETS xrpkg DESTINATION /usr/local/bin)

message(STATUS "xrpkg tool configured. Build with: cmake --build . && sudo cmake --install .")
