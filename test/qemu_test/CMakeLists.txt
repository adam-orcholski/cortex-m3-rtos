# QEMU integration tests. Firmware is cross-compiled; CTest runs qemu-system-arm.
set(RTOS_ROOT ${CMAKE_SOURCE_DIR})

set(QEMU_HINT ${RTOS_ROOT}/test/external/qemu/bin)
find_program(QEMU_SYSTEM_ARM
    NAMES qemu-system-arm qemu-system-arm.exe
    HINTS ${QEMU_HINT}
)

add_library(cortex-m3-rtos-qemu STATIC
    ${RTOS_ROOT}/source/kernel.cpp
    ${RTOS_ROOT}/source/hardware/armv7m/hardware.cpp
)
target_compile_definitions(cortex-m3-rtos-qemu PUBLIC
    STM32F103xE
    RTOS_QEMU_TEST
)
target_include_directories(cortex-m3-rtos-qemu PUBLIC
    ${RTOS_ROOT}/source
    ${RTOS_ROOT}/external/arm
    ${RTOS_ROOT}/external/st/STM32F10x
    ${RTOS_ROOT}/external/st/STM32F10x/gcc
)
target_compile_options(cortex-m3-rtos-qemu PUBLIC ${RTOS_COMPILE_OPTIONS})

set(RTOS_QEMU_LINKER ${CMAKE_CURRENT_SOURCE_DIR}/STM32F103_QEMU.ld)

set(RTOS_QEMU_EXPECT_blinky "led on;led off")
set(RTOS_QEMU_EXPECT_create_task "task 0 - start;task 2 - start;cleanup task - end")
set(RTOS_QEMU_EXPECT_critical_section "aaaa;AAAA")
set(RTOS_QEMU_EXPECT_serial_interrupt "Worker task started;hello")
set(RTOS_QEMU_EXPECT_software_timers "Task 0 - ping;Task 1 - ping;Task 2 - ping")
set(RTOS_QEMU_EXPECT_task_sleep "task 0 - ping;task 1 - ping;task 2 - ping")
set(RTOS_QEMU_EXPECT_using_interrupt "Button pressed")
set(RTOS_QEMU_EXPECT_waitForMultipleObjects "All objects are set")
set(RTOS_QEMU_EXPECT_waitForSingleObject "wake up with object set")

set(RTOS_QEMU_TESTS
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

foreach(name ${RTOS_QEMU_TESTS})
    set(tgt qemu_${name}.elf)
    add_executable(${tgt}
        ${CMAKE_CURRENT_SOURCE_DIR}/${name}/main.cpp
        ${RTOS_ROOT}/external/st/STM32F10x/gcc/syscalls.c
        ${RTOS_ROOT}/external/st/STM32F10x/gcc/sysmem.c
        ${RTOS_ROOT}/external/st/STM32F10x/gcc/startup_stm32f103zetx.s
        ${RTOS_ROOT}/external/st/STM32F10x/system_stm32f1xx.c
    )
    target_include_directories(${tgt} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${tgt} PRIVATE cortex-m3-rtos-qemu)
    target_link_options(${tgt} PRIVATE
        -mcpu=cortex-m3
        -mthumb
        -T${RTOS_QEMU_LINKER}
        --specs=nosys.specs
        -Wl,-Map=${name}_qemu.map
        -Wl,--gc-sections
        -static
        --specs=nano.specs
        -mfloat-abi=soft
        -Wl,--start-group -lc -lm -lstdc++ -lsupc++ -Wl,--end-group
    )

    if(QEMU_SYSTEM_ARM)
        add_test(
            NAME qemu.${name}
            COMMAND ${CMAKE_COMMAND}
                -DQEMU=${QEMU_SYSTEM_ARM}
                -DKERNEL=$<TARGET_FILE:${tgt}>
                -DTIMEOUT=30
                "-DEXPECT=${RTOS_QEMU_EXPECT_${name}}"
                -P ${CMAKE_CURRENT_SOURCE_DIR}/run_qemu_test.cmake
        )
        set_tests_properties(qemu.${name} PROPERTIES
            TIMEOUT 40
            FAIL_REGULAR_EXPRESSION "QEMU_TEST_FAIL"
            PASS_REGULAR_EXPRESSION "QEMU_TEST_PASS"
        )
    endif()
endforeach()

if(QEMU_SYSTEM_ARM)
    add_custom_target(qemu_tests
        COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure -R "^qemu\\."
        WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
        DEPENDS
            qemu_blinky.elf
            qemu_create_task.elf
            qemu_critical_section.elf
            qemu_serial_interrupt.elf
            qemu_software_timers.elf
            qemu_task_sleep.elf
            qemu_using_interrupt.elf
            qemu_waitForMultipleObjects.elf
            qemu_waitForSingleObject.elf
        COMMENT "Run QEMU example tests"
    )
else()
    message(WARNING "qemu-system-arm not found; QEMU tests are built but not registered with CTest")
endif()
