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
    add_test(NAME BIP39Test COMMAND ${CMAKE_CURRENT_BINARY_DIR}/bip39_test)
endif()

# bip39 tool-box
if (BUILD_MNTOOL)
    find_package(cxxopts CONFIG REQUIRED)
    set(MNEMONICTOOL_SRC ./src/mnemonic-toolbox/main.cpp)
    add_executable(mntool ${MNEMONICTOOL_SRC})
    target_link_libraries(mntool PRIVATE bip39_cpp cxxopts::cxxopts)

    if (BUILD_TEST)
        add_test(NAME MnToolHelp COMMAND mntool -h)
        add_test(NAME MnToolGenerate COMMAND mntool -n 12 -l english)
        add_test(NAME MnToolGenerateJapanese COMMAND mntool -n 24 -l japanese)
        add_test(NAME MnToolInvalidSentenceCount COMMAND mntool -n 13)
        add_test(NAME MnToolInvalidLanguage COMMAND mntool -l unknown)
        add_test(NAME MnToolUnknownOption COMMAND mntool --unknown-option)
        set_tests_properties(
            MnToolInvalidSentenceCount MnToolInvalidLanguage MnToolUnknownOption
            PROPERTIES WILL_FAIL TRUE
        )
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
