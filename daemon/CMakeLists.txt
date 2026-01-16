file(GLOB URD_SOURCES
    ${CMAKE_SOURCE_DIR}/daemon/src/*.c
    ${CMAKE_SOURCE_DIR}/daemon/src/**/*.c
)

add_executable(urd ${URD_SOURCES})

target_include_directories(urd PRIVATE
    ${CMAKE_SOURCE_DIR}/daemon/include
)