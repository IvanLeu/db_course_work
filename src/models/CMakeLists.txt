add_library(cake_models INTERFACE)

target_include_directories(cake_models INTERFACE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(cake_models INTERFACE userver::core)