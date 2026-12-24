if(NOT DEFINED MNTOOL OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "MNTOOL and WORK_DIR must be defined")
endif()

string(ASCII 255 invalid_byte)
set(INPUT_FILE "${WORK_DIR}/mntool_invalid_utf8_mnemonic.txt")
file(WRITE "${INPUT_FILE}" "${invalid_byte} abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon\n")

execute_process(
    COMMAND "${MNTOOL}" --from-mnemonic - --lang english
    INPUT_FILE "${INPUT_FILE}"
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
