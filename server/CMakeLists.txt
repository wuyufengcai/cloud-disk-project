cmake_minimum_required(VERSION 3.10)
project(disk_server)
set(CMAKE_CXX_STANDARD 17)

execute_process(COMMAND bash -c "mysql_config --include | sed 's/-I//'" OUTPUT_VARIABLE MYSQL_INCLUDE_DIR OUTPUT_STRIP_TRAILING_WHITESPACE)
execute_process(COMMAND mysql_config --libs OUTPUT_VARIABLE MYSQL_LIBRARIES OUTPUT_STRIP_TRAILING_WHITESPACE)

message(STATUS "MySQL include: ${MYSQL_INCLUDE_DIR}")
message(STATUS "MySQL libs: ${MYSQL_LIBRARIES}")

find_package(OpenSSL REQUIRED)

add_executable(disk_server
    src/main.cpp
    src/kernel.cpp
    src/tcpnet.cpp
    src/cmysql.cpp
)

target_include_directories(disk_server PRIVATE ${MYSQL_INCLUDE_DIR} ../common)
target_compile_options(disk_server PRIVATE -pthread)
target_link_libraries(disk_server PRIVATE ${MYSQL_LIBRARIES} OpenSSL::SSL OpenSSL::Crypto)
