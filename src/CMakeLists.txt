add_subdirectory(models)
add_subdirectory(handlers)

add_executable(${PROJECT_NAME} main.cpp)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
    cake_handlers
    userver::core
)