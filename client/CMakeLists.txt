cmake_minimum_required(VERSION 3.16)
project(disk_client)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(disk_client
    src/main.cpp
    src/kernel.cpp
    src/tcpnet.cpp
    src/login.cpp
    src/widget.cpp
)

target_include_directories(disk_client PRIVATE ../common)
target_link_libraries(disk_client PRIVATE Qt6::Widgets ws2_32)
