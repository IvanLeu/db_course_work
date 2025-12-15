file(GLOB HANDLER_SOURCES "*.cpp")

file(GLOB HANDLER_HEADERS "*.hpp" "*.h")

add_library(cake_handlers STATIC
    ${HANDLER_SOURCES}
    ${HANDLER_HEADERS}
)

target_link_libraries(cake_handlers
    PUBLIC
    cake_models
    userver::server
    userver::postgres
    userver::handlers
    userver::core    
)

target_include_directories(cake_handlers
    PUBLIC  ${CMAKE_SOURCE_DIR}/src
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)