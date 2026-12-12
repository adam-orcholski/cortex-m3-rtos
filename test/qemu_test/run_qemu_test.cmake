# CTest wrapper: run firmware in qemu-system-arm and require QEMU_TEST_PASS.
if(NOT DEFINED QEMU OR NOT DEFINED KERNEL)
    message(FATAL_ERROR "QEMU and KERNEL must be set")
endif()

if(NOT DEFINED TIMEOUT)
    set(TIMEOUT 30)
endif()

get_filename_component(QEMU_BIN_DIR "${QEMU}" DIRECTORY)
if(WIN32)
    set(ENV{PATH} "${QEMU_BIN_DIR};$ENV{PATH}")
else()
    set(ENV{PATH} "${QEMU_BIN_DIR}:$ENV{PATH}")
endif()

execute_process(
    COMMAND
        "${QEMU}"
        -machine netduino2
        -nographic
        -monitor none
        -serial null
        -semihosting
        -semihosting-config enable=on,target=native
        -kernel "${KERNEL}"
    RESULT_VARIABLE QEMU_RESULT
    OUTPUT_VARIABLE QEMU_OUTPUT
    ERROR_VARIABLE QEMU_ERROR
    TIMEOUT ${TIMEOUT}
)

set(COMBINED "${QEMU_OUTPUT}${QEMU_ERROR}")
message("${COMBINED}")

if(COMBINED MATCHES "QEMU_TEST_FAIL")
    message(FATAL_ERROR "QEMU test reported QEMU_TEST_FAIL (exit ${QEMU_RESULT})")
endif()

if(NOT COMBINED MATCHES "QEMU_TEST_PASS")
    message(FATAL_ERROR "QEMU test did not print QEMU_TEST_PASS (exit ${QEMU_RESULT})")
endif()

if(DEFINED EXPECT AND NOT EXPECT STREQUAL "")
    foreach(pattern IN LISTS EXPECT)
        if(NOT COMBINED MATCHES "${pattern}")
            message(FATAL_ERROR "QEMU output missing expected pattern: ${pattern}")
        endif()
    endforeach()
endif()
