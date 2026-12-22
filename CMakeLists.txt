cmake_minimum_required(VERSION 3.16)
project(TcpChat CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra)

add_library(chat STATIC src/chat.cpp)
add_executable(server src/server.cpp)
target_link_libraries(server PRIVATE chat)
add_executable(client src/client.cpp)
target_link_libraries(client PRIVATE chat)
