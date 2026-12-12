# Collect gcov notes after rtos_unit_tests has been run.
if(NOT COVERAGE_ROOT OR NOT SOURCE_ROOT)
    message(FATAL_ERROR "COVERAGE_ROOT and SOURCE_ROOT must be set")
endif()

file(TO_CMAKE_PATH "${COVERAGE_ROOT}" COVERAGE_ROOT)
file(TO_CMAKE_PATH "${SOURCE_ROOT}" SOURCE_ROOT)

file(GLOB_RECURSE GCDA_FILES "${COVERAGE_ROOT}/*.gcda")
if(NOT GCDA_FILES)
    message(FATAL_ERROR "No .gcda files under ${COVERAGE_ROOT}. Run the tests first.")
endif()

file(MAKE_DIRECTORY "${COVERAGE_ROOT}/coverage")

# Default --filter is --root (the repo). Do not pass --filter source/:
# gcovr treats that as a directory prefix and drops every file. Search the
# build tree for .gcda; --root is only the source prefix used in the report.
if(GCOVR)
    set(GCOVR_COMMAND
        "${GCOVR}"
        --root "${SOURCE_ROOT}"
        --exclude ".*test/unit_test.*"
        --exclude ".*cpputest.*"
    )
    if(GCOV)
        get_filename_component(GCOV_NAME "${GCOV}" NAME)
        if(GCOV_NAME STREQUAL "llvm-cov")
            list(APPEND GCOVR_COMMAND --gcov-executable "${GCOV} gcov")
        else()
            list(APPEND GCOVR_COMMAND --gcov-executable "${GCOV}")
        endif()
    endif()
    list(APPEND GCOVR_COMMAND
        --print-summary
        --txt "${COVERAGE_ROOT}/coverage/coverage.txt"
        --html-details "${COVERAGE_ROOT}/coverage/index.html"
        "${COVERAGE_ROOT}"
    )
    execute_process(
        COMMAND ${GCOVR_COMMAND}
        WORKING_DIRECTORY "${COVERAGE_ROOT}"
        RESULT_VARIABLE GCOVR_RESULT
        OUTPUT_VARIABLE GCOVR_OUTPUT
        ERROR_VARIABLE GCOVR_ERROR
    )
    message("${GCOVR_OUTPUT}${GCOVR_ERROR}")
    if(NOT GCOVR_RESULT EQUAL 0)
        message(FATAL_ERROR "gcovr failed with ${GCOVR_RESULT}")
    endif()
elseif(GCOV)
    execute_process(
        COMMAND "${GCOV}" -b -c -p ${GCDA_FILES}
        WORKING_DIRECTORY "${COVERAGE_ROOT}/coverage"
        RESULT_VARIABLE GCOV_RESULT
        OUTPUT_VARIABLE GCOV_OUTPUT
        ERROR_VARIABLE GCOV_ERROR
    )
    message("${GCOV_OUTPUT}${GCOV_ERROR}")
    if(NOT GCOV_RESULT EQUAL 0)
        message(FATAL_ERROR "gcov failed with ${GCOV_RESULT}")
    endif()
else()
    message(WARNING "gcov/gcovr not found; .gcda files are in ${COVERAGE_ROOT}")
endif()
