cmake_minimum_required(VERSION 3.10)

project(kurlyk)

add_executable(kurlyk main.cpp)

install(TARGETS kurlyk RUNTIME DESTINATION bin)
