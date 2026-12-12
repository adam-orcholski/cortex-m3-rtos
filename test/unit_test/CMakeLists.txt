# Host CppUTest suite (do not use the ARM toolchain).
#   cmake -S test/unit_test -B build/host-unit-tests -G Ninja
#   cmake --build build/host-unit-tests
cmake_minimum_required(VERSION 3.21)

project(rtos_unit_tests LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(RTOS_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../..)

set(CPPUTEST_BUILD_TESTING OFF CACHE BOOL "" FORCE)
set(CPPUTEST_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CPPUTEST_MEM_LEAK_DETECTION_DISABLED ON CACHE BOOL "" FORCE)
set(CPPUTEST_EXTENSIONS ON CACHE BOOL "" FORCE)

add_subdirectory(${RTOS_ROOT}/test/external/cpputest cpputest)

file(GLOB RTOS_MOCK_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/mocks/*.cpp
)
file(GLOB RTOS_TEST_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/*_test.cpp
)

add_library(rtos_mocks STATIC ${RTOS_MOCK_SOURCES})
target_include_directories(rtos_mocks
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/mocks
        ${CMAKE_CURRENT_SOURCE_DIR}/stubs
        ${RTOS_ROOT}/source
)
target_link_libraries(rtos_mocks PUBLIC CppUTest CppUTestExt)

add_library(rtos_kernel_host STATIC
    ${RTOS_ROOT}/source/kernel.cpp
)
target_include_directories(rtos_kernel_host
    PUBLIC
        ${RTOS_ROOT}/source
        ${CMAKE_CURRENT_SOURCE_DIR}/stubs
)
target_link_libraries(rtos_kernel_host PUBLIC rtos_mocks)

add_executable(rtos_unit_tests
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/all_tests.cpp
    ${RTOS_TEST_SOURCES}
)
target_link_libraries(rtos_unit_tests PRIVATE rtos_kernel_host rtos_mocks CppUTest CppUTestExt)

if(MSVC)
    foreach(tgt rtos_mocks rtos_kernel_host rtos_unit_tests)
        target_compile_options(${tgt} PRIVATE
            /FI${CMAKE_CURRENT_SOURCE_DIR}/stubs/compiler_compat.h
        )
    endforeach()
endif()

include(CTest)
enable_testing()
add_test(NAME rtos_unit_tests COMMAND rtos_unit_tests -c)

add_custom_command(
    TARGET rtos_unit_tests
    POST_BUILD
    COMMAND rtos_unit_tests -c
    COMMENT "Run CppUTest unit tests"
)
