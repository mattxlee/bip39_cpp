# Registered only on non-Windows hosts: Windows argv is UTF-16, so raw invalid
# UTF-8 bytes cannot be reliably passed through the command line.
if(NOT DEFINED MNTOOL)
    message(FATAL_ERROR "MNTOOL is not defined")
endif()

string(ASCII 255 invalid_byte)
execute_process(
    COMMAND "${MNTOOL}" --from-entropy 00000000000000000000000000000000 --seed --passphrase "${invalid_byte}"
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE res
)
if(NOT res STREQUAL "1")
    message(FATAL_ERROR "expected exit 1, got ${res}\nstdout:\n${out}\nstderr:\n${err}")
endif()
if(err STREQUAL "")
    message(FATAL_ERROR "expected non-empty stderr, stdout:\n${out}")
endif()
