file(GLOB UR_SOURCES
    ${CMAKE_SOURCE_DIR}/client/src/*.c
    ${CMAKE_SOURCE_DIR}/client/src/**/*.c
)

add_executable(ur ${UR_SOURCES})

target_include_directories(ur PRIVATE
    ${CMAKE_SOURCE_DIR}/client/include
)