cmake_minimum_required(VERSION 3.1)
set(CMAKE_CXX_STANDARD 26)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

project(tcp_chat_server)

set(SRC_LIST
    src/main.cpp
)


add_executable(tcp_chat_server ${SRC_LIST})

target_include_directories(tcp_chat_server PRIVATE /opt/homebrew/include)
target_link_directories(tcp_chat_server PRIVATE /opt/homebrew/lib)
