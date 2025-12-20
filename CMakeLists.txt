cmake_minimum_required(VERSION 3.10)
project(cake_service CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(userver REQUIRED COMPONENTS core postgresql)

userver_setup_environment()

add_subdirectory(src)