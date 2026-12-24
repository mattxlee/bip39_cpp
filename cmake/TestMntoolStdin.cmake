if(NOT DEFINED MNTOOL OR NOT DEFINED INPUT_FILE OR NOT DEFINED EXPECTED_ENTROPY OR NOT DEFINED EXPECTED_SEED)
    message(FATAL_ERROR "Missing required variables for stdin test")
endif()

execute_process(
    COMMAND "${MNTOOL}" -m - -l english --seed -p TREZOR
    INPUT_FILE "${INPUT_FILE}"
    OUTPUT_VARIABLE out
    ERROR_VARIABLE err
    RESULT_VARIABLE res
)

if(NOT res EQUAL 0)
    message(FATAL_ERROR "mntool exited with ${res}: ${err}")
endif()
if(NOT out MATCHES "entropy: ${EXPECTED_ENTROPY}")
    message(FATAL_ERROR "unexpected or missing entropy in output:\n${out}")
endif()
if(NOT out MATCHES "seed: ${EXPECTED_SEED}")
    message(FATAL_ERROR "unexpected or missing seed in output:\n${out}")
endif()
