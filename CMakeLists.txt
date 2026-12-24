cmake_minimum_required(VERSION 3.10)

set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake"
  CACHE STRING "Vcpkg toolchain file")

project(bip39_cpp VERSION 0.5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)

include(GNUInstallDirs)

option(BUILD_MNTOOL "build mnemonic-toolbox binary" OFF)
option(BUILD_TEST "generate test binaries" OFF)

find_package(utf8proc CONFIG REQUIRED)
find_package(OpenSSL REQUIRED)

# bip39 library
set(BIP39_CPP_SRC
    ./src/bit_opts.cpp
    ./src/byteswap.cpp
    ./src/mnemonic.cpp
    ./src/random.cpp
    ./src/sha256.cpp
    ./src/toolbox.cpp
    ./src/langs.cpp
)
add_library(bip39_cpp ${BIP39_CPP_SRC})
add_library(bip39_cpp::bip39_cpp ALIAS bip39_cpp)
# utf8proc/OpenSSL are only used in .cpp files, but for a STATIC library
# consumers still need them at link time (in this order, after bip39_cpp).
# PRIVATE keeps them out of the public headers while CMake propagates them
# to downstream targets as a link-only dependency.
target_link_libraries(bip39_cpp PRIVATE utf8proc::utf8proc OpenSSL::Crypto)
target_include_directories(bip39_cpp
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${OpenSSL_INCLUDE_DIR}
)

# bip39 test
if (BUILD_TEST)
    find_package(GTest CONFIG REQUIRED)
    set(TEST_SRCS
        ./src/test/test.cpp
    )
    add_executable(bip39_test ${TEST_SRCS})
    target_link_libraries(bip39_test PRIVATE bip39_cpp GTest::gtest GTest::gtest_main)

    enable_testing()
    add_test(NAME BIP39Test COMMAND bip39_test)
endif()

# bip39 tool-box
if (BUILD_MNTOOL)
    find_package(cxxopts CONFIG REQUIRED)
    set(MNEMONICTOOL_SRC ./src/mnemonic-toolbox/main.cpp)
    add_executable(mntool ${MNEMONICTOOL_SRC})
    target_link_libraries(mntool PRIVATE bip39_cpp cxxopts::cxxopts)

    if (BUILD_TEST)
        set(MNTOOL_TEST_DIR "${CMAKE_CURRENT_BINARY_DIR}")
        set(MNTOOL_CASE_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/cmake/RunMntoolCase.cmake")
        file(WRITE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy.txt"
            "mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\nentropy: 00000000000000000000000000000000\n")
        file(WRITE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy_seed.txt"
            "mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\nentropy: 00000000000000000000000000000000\nseed: c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04\n")
        file(WRITE "${MNTOOL_TEST_DIR}/mntool_test_mnemonic.txt"
            "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\n")
        file(WRITE "${MNTOOL_TEST_DIR}/mntool_test_bad_mnemonic.txt"
            "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon\n")
        file(WRITE "${MNTOOL_TEST_DIR}/mntool_test_empty.txt" "")

        macro(add_mntool_case name)
            cmake_parse_arguments(MT "" "ARGS;INPUT_FILE;EXPECTED_EXIT;EXPECTED_OUTPUT_FILE;EXPECTED_STDOUT_REGEX;EXPECT_STDERR_NONEMPTY" "" ${ARGN})
            set(_cmd ${CMAKE_COMMAND} "-DMNTOOL=$<TARGET_FILE:mntool>")
            if(DEFINED MT_ARGS)
                list(APPEND _cmd "-DARGS=${MT_ARGS}")
            endif()
            if(DEFINED MT_INPUT_FILE)
                list(APPEND _cmd "-DINPUT_FILE=${MT_INPUT_FILE}")
            endif()
            if(DEFINED MT_EXPECTED_EXIT)
                list(APPEND _cmd "-DEXPECTED_EXIT=${MT_EXPECTED_EXIT}")
            endif()
            if(DEFINED MT_EXPECTED_OUTPUT_FILE)
                list(APPEND _cmd "-DEXPECTED_OUTPUT_FILE=${MT_EXPECTED_OUTPUT_FILE}")
            endif()
            if(DEFINED MT_EXPECTED_STDOUT_REGEX)
                list(APPEND _cmd "-DEXPECTED_STDOUT_REGEX=${MT_EXPECTED_STDOUT_REGEX}")
            endif()
            if(DEFINED MT_EXPECT_STDERR_NONEMPTY)
                list(APPEND _cmd "-DEXPECT_STDERR_NONEMPTY=${MT_EXPECT_STDERR_NONEMPTY}")
            endif()
            add_test(NAME ${name} COMMAND ${_cmd} -P "${MNTOOL_CASE_SCRIPT}")
        endmacro()

        add_mntool_case(MnToolHelp
            ARGS "-h"
            EXPECTED_STDOUT_REGEX "--from-entropy||--from-mnemonic||--entropy||--seed")
        add_mntool_case(MnToolGenerate
            ARGS "-n|12|-l|english"
            EXPECTED_STDOUT_REGEX "mnemonic")
        add_mntool_case(MnToolGenerateJapanese
            ARGS "-n|24|-l|japanese"
            EXPECTED_STDOUT_REGEX "mnemonic")
        add_mntool_case(MnToolGenerateDefault
            EXPECTED_STDOUT_REGEX "mnemonic")
        foreach(num 15 18 21)
            add_mntool_case(MnToolGenerateNum${num}
                ARGS "--num|${num}|--lang|english"
                EXPECTED_STDOUT_REGEX "mnemonic")
        endforeach()
        add_mntool_case(MnToolGenerateWithEntropy
            ARGS "--num|12|--entropy"
            EXPECTED_STDOUT_REGEX "entropy: [0-9a-f]+")
        add_mntool_case(MnToolGenerateWithSeed
            ARGS "-n|12|--seed|-p|TREZOR"
            EXPECTED_STDOUT_REGEX "seed: [0-9a-f]+")

        add_mntool_case(MnToolFromEntropy
            ARGS "--from-entropy|00000000000000000000000000000000|--lang|english"
            EXPECTED_OUTPUT_FILE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy.txt")
        add_mntool_case(MnToolFromEntropyWithEntropyFlag
            ARGS "--from-entropy|00000000000000000000000000000000|--lang|english|--entropy"
            EXPECTED_OUTPUT_FILE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy.txt")
        add_mntool_case(MnToolFromEntropySeed
            ARGS "--from-entropy|00000000000000000000000000000000|--lang|english|--seed|--passphrase|TREZOR"
            EXPECTED_OUTPUT_FILE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy_seed.txt")
        add_mntool_case(MnToolFromEntropySeedDefaultPassphrase
            ARGS "--from-entropy|00000000000000000000000000000000|--seed"
            EXPECTED_STDOUT_REGEX "seed: 5eb00bbddcf069084889a8ab9155568165f5c453ccb85e70811aaed6f6da5fc19a5ac40b389cd370d086206dec8aa6c43daea6690f20ad3d8d48b2d2ce9e38e4")
        add_mntool_case(MnToolFromEntropyUppercase
            ARGS "--from-entropy|0000000000000000000000000000000A|--lang|english"
            EXPECTED_STDOUT_REGEX "entropy: 0000000000000000000000000000000a")
        foreach(entropy_bytes 20 24 28 32)
            math(EXPR hex_len "${entropy_bytes} * 2")
            string(REPEAT "0" ${hex_len} zero_hex)
            add_mntool_case(MnToolFromEntropySize${entropy_bytes}
                ARGS "--from-entropy|${zero_hex}|--lang|english"
                EXPECTED_STDOUT_REGEX "entropy: ${zero_hex}")
        endforeach()

        add_mntool_case(MnToolFromMnemonic
            ARGS "--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about|--lang|english"
            EXPECTED_OUTPUT_FILE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy.txt")
        add_mntool_case(MnToolFromMnemonicStdin
            ARGS "--from-mnemonic|-|--lang|english|--seed|--passphrase|TREZOR"
            INPUT_FILE "${MNTOOL_TEST_DIR}/mntool_test_mnemonic.txt"
            EXPECTED_OUTPUT_FILE "${MNTOOL_TEST_DIR}/mntool_expected_from_entropy_seed.txt")
        add_test(NAME MnToolFromMnemonicJapanese
            COMMAND ${CMAKE_COMMAND}
                "-DMNTOOL=$<TARGET_FILE:mntool>"
                "-DWORK_DIR=${MNTOOL_TEST_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TestMntoolJapanese.cmake")

        add_mntool_case(MnToolInvalidSentenceCount ARGS "-n|13" EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidLanguage ARGS "-l|unknown" EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolUnknownOption ARGS "--unknown-option" EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolConflictEntropyMnemonic
            ARGS "--from-entropy|00000000000000000000000000000000|--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolConflictNumWithEntropy
            ARGS "--from-entropy|00000000000000000000000000000000|--num|12"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolConflictNumWithMnemonic
            ARGS "--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about|--num|12"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidEntropyHex
            ARGS "--from-entropy|zz"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidEntropyOddHex
            ARGS "--from-entropy|000"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidEntropySize
            ARGS "--from-entropy|00"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidMnemonicChecksum
            ARGS "--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon|--lang|english"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidMnemonicWordCount
            ARGS "--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon|--lang|english"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidMnemonicWord
            ARGS "--from-mnemonic|notaword abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about|--lang|english"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolInvalidMnemonicLanguage
            ARGS "--from-mnemonic|abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about|--lang|unknown"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolPassphraseWithoutSeed
            ARGS "--passphrase|secret"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolFromMnemonicStdinBadChecksum
            ARGS "--from-mnemonic|-|--lang|english"
            INPUT_FILE "${MNTOOL_TEST_DIR}/mntool_test_bad_mnemonic.txt"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_mntool_case(MnToolFromMnemonicStdinEmpty
            ARGS "--from-mnemonic|-|--lang|english"
            INPUT_FILE "${MNTOOL_TEST_DIR}/mntool_test_empty.txt"
            EXPECTED_EXIT 1 EXPECT_STDERR_NONEMPTY 1)
        add_test(NAME MnToolInvalidMnemonicUtf8
            COMMAND ${CMAKE_COMMAND}
                "-DMNTOOL=$<TARGET_FILE:mntool>"
                "-DWORK_DIR=${MNTOOL_TEST_DIR}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TestMntoolInvalidMnemonicUtf8.cmake")
        if(NOT WIN32)
            add_test(NAME MnToolInvalidUtf8Passphrase
                COMMAND ${CMAKE_COMMAND}
                    "-DMNTOOL=$<TARGET_FILE:mntool>"
                    -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/TestMntoolInvalidUtf8.cmake")
        endif()
    endif()
endif()

# Install / export so downstream projects can simply do:
#   find_package(bip39_cpp CONFIG REQUIRED)
#   target_link_libraries(my_app PRIVATE bip39_cpp::bip39_cpp)
# CMake then links utf8proc/OpenSSL::Crypto automatically, in the right order.
include(CMakePackageConfigHelpers)

install(TARGETS bip39_cpp EXPORT bip39_cppTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    FILES_MATCHING PATTERN "*.h"
)
install(EXPORT bip39_cppTargets
    FILE bip39_cppTargets.cmake
    NAMESPACE bip39_cpp::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bip39_cpp
)
configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/bip39_cppConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/bip39_cppConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bip39_cpp
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/bip39_cppConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/bip39_cppConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/bip39_cppConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bip39_cpp
)
