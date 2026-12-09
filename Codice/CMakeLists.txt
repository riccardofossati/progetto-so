cmake_minimum_required(VERSION 3.20)
project(ProgettoSO_Fossati C)
set(CMAKE_C_STANDARD 23)

file(DOWNLOAD 
    https://github.com/cpm-cmake/CPM.cmake/releases/download/v0.42.0/CPM.cmake 
    ${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake
)

include(${CMAKE_CURRENT_BINARY_DIR}/cmake/CPM.cmake)

add_executable(Server 
    Code/Server.c
    Code/Server.h
    Code/Login.c
    Code/Login.h
    Code/Ticket.c
    Code/Ticket.h
    Code/cJSON.c
    Code/cJSON.h
)

add_executable(Client 
    Code/Client.c
    Code/Login.c
    Code/Login.h
    Code/Ticket.c
    Code/Ticket.h
    Code/cJSON.c
    Code/cJSON.h
)

target_include_directories(Server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Code)
target_include_directories(Client PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/Code)
