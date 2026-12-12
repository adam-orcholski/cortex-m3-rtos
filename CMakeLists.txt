cmake_minimum_required(VERSION 3.15.3)

project(cortex-m3-rtos C CXX ASM)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

set(RTOS_COMPILE_OPTIONS
        -mcpu=cortex-m3
        -mthumb
        -fno-rtti
        -fno-exceptions
        -ffunction-sections
        -fdata-sections
        -gdwarf-4
        -gstrict-dwarf
        --specs=nano.specs
        --specs=nosys.specs
        -ffreestanding
)

add_library(${PROJECT_NAME} STATIC
        source/kernel.cpp
        source/hardware/armv7m/hardware.cpp
        )

target_compile_definitions(${PROJECT_NAME} PUBLIC
        STM32F103xE
        )

target_include_directories(${PROJECT_NAME} PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/source
        ${CMAKE_CURRENT_SOURCE_DIR}/external/arm
        ${CMAKE_CURRENT_SOURCE_DIR}/external/st/STM32F10x
        ${CMAKE_CURRENT_SOURCE_DIR}/external/st/STM32F10x/gcc
        )

target_compile_options(${PROJECT_NAME} PUBLIC
        ${RTOS_COMPILE_OPTIONS}
        )

# Firmware examples are part of the top-level project so VS Code / CMake Tools
# can take sources, includes, and defines from compile_commands.json.
option(BUILD_EXAMPLES "Build example firmware" ON)

if(BUILD_EXAMPLES AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(RTOS_LINKER_FILE ${CMAKE_CURRENT_SOURCE_DIR}/external/st/STM32F10x/gcc/STM32F103ZETX_FLASH.ld)
    set(RTOS_EXAMPLES
            blinky
            create_task
            critical_section
            serial_interrupt
            software_timers
            task_sleep
            using_interrupt
            waitForMultipleObjects
            waitForSingleObject
    )

    foreach(example ${RTOS_EXAMPLES})
        set(example_target ${example}_example.elf)
        add_executable(${example_target}
                examples/${example}/main.cpp
                external/st/STM32F10x/gcc/syscalls.c
                external/st/STM32F10x/gcc/sysmem.c
                external/st/STM32F10x/gcc/startup_stm32f103zetx.s
                external/st/STM32F10x/system_stm32f1xx.c
        )
        target_include_directories(${example_target} PRIVATE
                ${CMAKE_CURRENT_SOURCE_DIR}/examples/${example}
        )
        target_link_libraries(${example_target} PRIVATE ${PROJECT_NAME})
        target_link_options(${example_target} PRIVATE
                -mcpu=cortex-m3
                -mthumb
                -T${RTOS_LINKER_FILE}
                --specs=nosys.specs
                -Wl,-Map=${example}.map
                -Wl,--gc-sections
                -static
                --specs=nano.specs
                -mfloat-abi=soft
                -Wl,--start-group -lc -lm -lstdc++ -lsupc++ -Wl,--end-group
        )
        set_target_properties(${example_target} PROPERTIES OUTPUT_NAME ${example_target})
    endforeach()
endif()

# Host CppUTest suite. Built with the host compiler in a nested CMake
# project so the ARM toolchain used for firmware does not apply.
option(BUILD_UNIT_TESTS "Build and run host CppUTest suite" ON)

if(BUILD_UNIT_TESTS AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(ExternalProject)
    include(CTest)
    enable_testing()

    set(RTOS_UNIT_TEST_BIN_DIR ${CMAKE_BINARY_DIR}/host-unit-tests)

    if(CMAKE_HOST_WIN32)
        set(RTOS_UNIT_TEST_GENERATOR "Visual Studio 18 2026")
        set(RTOS_UNIT_TEST_EXE ${RTOS_UNIT_TEST_BIN_DIR}/Debug/rtos_unit_tests.exe)
        set(RTOS_UNIT_TEST_EP_EXTRA CMAKE_GENERATOR_PLATFORM x64)
    else()
        set(RTOS_UNIT_TEST_GENERATOR "Unix Makefiles")
        set(RTOS_UNIT_TEST_EXE ${RTOS_UNIT_TEST_BIN_DIR}/rtos_unit_tests)
        set(RTOS_UNIT_TEST_EP_EXTRA "")
    endif()

    ExternalProject_Add(rtos_unit_tests_host
            SOURCE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/test/unit_test
            BINARY_DIR ${RTOS_UNIT_TEST_BIN_DIR}
            CMAKE_GENERATOR ${RTOS_UNIT_TEST_GENERATOR}
            ${RTOS_UNIT_TEST_EP_EXTRA}
            CMAKE_ARGS
                -DCMAKE_BUILD_TYPE=Debug
                -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
            INSTALL_COMMAND ""
            TEST_COMMAND ${RTOS_UNIT_TEST_EXE} -c
            TEST_AFTER_INSTALL TRUE
            BUILD_ALWAYS TRUE
    )

    add_test(NAME rtos_unit_tests COMMAND ${RTOS_UNIT_TEST_EXE} -c)
endif()

# QEMU firmware tests. Built with the ARM toolchain and run from the
# default cmake --build via the qemu_tests target (CTest + qemu-system-arm).
option(BUILD_QEMU_TESTS "Build example firmware tests for QEMU" ON)

if(BUILD_QEMU_TESTS AND CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    include(CTest)
    enable_testing()
    add_subdirectory(test/qemu_test)
endif()