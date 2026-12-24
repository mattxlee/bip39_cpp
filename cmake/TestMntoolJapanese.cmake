if(NOT DEFINED MNTOOL OR NOT DEFINED WORK_DIR)
    message(FATAL_ERROR "MNTOOL and WORK_DIR must be defined")
endif()

set(ENTROPY_HEX "00000000000000000000000000000000")

execute_process(
    COMMAND "${MNTOOL}" -e "${ENTROPY_HEX}" -l japanese
    OUTPUT_VARIABLE generated
    ERROR_VARIABLE gen_err
    RESULT_VARIABLE gen_res
)
if(NOT gen_res STREQUAL "0")
    message(FATAL_ERROR "generation failed (${gen_res}): ${gen_err}")
endif()
string(REPLACE "\r\n" "\n" generated "${generated}")
if(NOT generated MATCHES "mnemonic \\(japanese\\): ([^\r\n]*)")
    message(FATAL_ERROR "unexpected generation output:\n${generated}")
endif()
set(JAPANESE_WORDS "${CMAKE_MATCH_1}")
string(ASCII 227 128 128 ideographic_space)
string(FIND "${JAPANESE_WORDS}" "${ideographic_space}" space_pos)
if(space_pos EQUAL -1)
    message(FATAL_ERROR "expected Japanese ideographic space in:\n${JAPANESE_WORDS}")
endif()

set(INPUT_FILE "${WORK_DIR}/mntool_japanese_input.txt")
file(WRITE "${INPUT_FILE}" "${JAPANESE_WORDS}\n")

execute_process(
    COMMAND "${MNTOOL}" --from-mnemonic - --lang japanese
    INPUT_FILE "${INPUT_FILE}"
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE res
)
if(NOT res STREQUAL "0")
    message(FATAL_ERROR "mntool failed (${res}): ${err}")
endif()
string(REPLACE "\r\n" "\n" out "${out}")
set(EXPECTED "mnemonic (japanese): ${JAPANESE_WORDS}\nentropy: ${ENTROPY_HEX}\n")
if(NOT out STREQUAL EXPECTED)
    message(FATAL_ERROR "stdout mismatch\nexpected:\n${EXPECTED}\nactual:\n${out}")
endif()
