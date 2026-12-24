if(NOT DEFINED MNTOOL)
    message(FATAL_ERROR "MNTOOL is not defined")
endif()

if(DEFINED ARGS AND NOT ARGS STREQUAL "")
    string(REPLACE "|" ";" ARG_LIST "${ARGS}")
else()
    set(ARG_LIST "")
endif()

if(NOT DEFINED EXPECTED_EXIT OR EXPECTED_EXIT STREQUAL "")
    set(EXPECTED_EXIT 0)
endif()

if(DEFINED INPUT_FILE AND NOT INPUT_FILE STREQUAL "")
    execute_process(
        COMMAND "${MNTOOL}" ${ARG_LIST}
        INPUT_FILE "${INPUT_FILE}"
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err
        RESULT_VARIABLE res
    )
else()
    execute_process(
        COMMAND "${MNTOOL}" ${ARG_LIST}
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err
        RESULT_VARIABLE res
    )
endif()

if(NOT res STREQUAL "${EXPECTED_EXIT}")
    message(FATAL_ERROR "expected exit ${EXPECTED_EXIT}, got ${res}\nstdout:\n${out}\nstderr:\n${err}")
endif()

# C++ stdout on Windows is text mode and may translate LF to CRLF.
string(REPLACE "\r\n" "\n" out "${out}")

if(DEFINED EXPECTED_OUTPUT_FILE AND NOT EXPECTED_OUTPUT_FILE STREQUAL "")
    file(READ "${EXPECTED_OUTPUT_FILE}" expected)
    string(REPLACE "\r\n" "\n" expected "${expected}")
    if(NOT out STREQUAL expected)
        message(FATAL_ERROR "stdout mismatch\nexpected:\n${expected}\nactual:\n${out}")
    endif()
endif()

if(DEFINED EXPECTED_STDOUT_REGEX AND NOT EXPECTED_STDOUT_REGEX STREQUAL "")
    string(REPLACE "||" ";" REGEX_LIST "${EXPECTED_STDOUT_REGEX}")
    foreach(regex IN LISTS REGEX_LIST)
        if(NOT out MATCHES "${regex}")
            message(FATAL_ERROR "stdout does not match '${regex}'\nactual stdout:\n${out}")
        endif()
    endforeach()
endif()

if(EXPECT_STDERR_NONEMPTY)
    if(err STREQUAL "")
        message(FATAL_ERROR "expected non-empty stderr, stdout was:\n${out}")
    endif()
endif()
