cmake_minimum_required(VERSION 3.10)
project(cake_service CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(cmake/CPM.cmake)

CPMAddPackage(
    NAME userver
    GITHUB_REPOSITORY userver-framework/userver
    VERSION 1.0.0
    OPTIONS
        "USERVER_FEATURE_POSTGRESQL ON"
        "USERVER_FEATURE_PATCH_LIBPQ ON"
)

add_subdirectory(src)