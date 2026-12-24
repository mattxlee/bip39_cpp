# BIP39 C++ implementation

Another BIP39 implementation written in C++.

[BIP039](https://github.com/bitcoin/bips/blob/master/bip-0039.mediawiki)

Quote from BIP039 website:

This BIP describes the implementation of a mnemonic code or mnemonic sentence -- a group of easy to remember words -- for the generation of deterministic wallets.

## Dependencies

### Tools need to be installed

* CMake - You need to install CMake 3.10 or higher version in order to generate the compile script.

* unzip - Install unzip allow vcpkg download and extract files

* pkg-config - This tool is also required by Vcpkg.

### Download this repo and initialize

Vcpkg is added as a submodule to manage required libraries, you need to initialize the submodules after the repo is cloned. You also need to initialize vcpkg from the dir. Following the instructions below to do the initialization.

```bash
git clone https://github.com/mattxlee/bip39_cpp && cd bip39_cpp && git submodule update --init # initialize git repo
cd vcpkg && ./bootstrap-vcpkg.sh # initialize vcpkg
```

## Components included

* A library - Linking with this library to build your own mnemonic tool.

* Test cases - All test cases are copied from BIP39 official website, and they should pass.

* Mnemonic sentences generating tool - Provide a tool can generate new mnemonic sentences with different lengths or languages.

## Compiling instructions

Before you do this step, the vcpkg should be initialized successfully and all the required tools are installed as well.

1. Clone this repo: `git clone https://github.com/mattxlee/bip39_cpp`

2. Create build dir inside the project root: `mkdir build && cd build`

3. Prepare Makefile in easy way: `cmake ..`

The script will not build the binary of test cases in default, you can add arg: `-DBUILD_TEST=1` to prepare the build script. After the compiling procedure, the test program should be ready from this path `build/bip39_test`. Run the program directly or run `make test` you should get the test result.

4. Run this command: `make` to start the compiling procedure, and the required binaries should be ready after the compiling procedure is finished without any error.

## How to use the mnemonic generating tool

Combine the arg `-DBUILD_MNTOOL=1` to prepare the build script before starting the compiling procedure. The binary file of mnemonic generating tool should be ready from the path `build/mntool`.

* Simply run command: `build/mntool` to generate a new mnemonic 24 sentences in english.

* Specify the number of sentences by adding arg: `-n [number]`. For example: run `build/mntool -n 12` will generate a mnemonic with 12 sentences.

* Specify the language name by adding arg: `-l [lang name]`, the default language name is `english`.

* Print the generated entropy: add `--entropy` to print `entropy: <hex>`. For example: `build/mntool -n 12 --entropy`.

* Print the BIP39 seed: add `--seed`, optionally with `-p [passphrase]` (default empty passphrase). For example: `build/mntool -n 12 --seed -p TREZOR`. `--passphrase` requires `--seed`. The seed is derived with PBKDF2-HMAC-SHA512 (2048 rounds, 64 bytes). Note that a passphrase passed on the command line is visible in shell history and process listings; prefer an empty passphrase or be aware of this exposure when running in shared environments.

* Create a mnemonic from an existing entropy hex string: `build/mntool --from-entropy <hex> -l english` (entropy must be 16, 20, 24, 28 or 32 bytes; the mnemonic and entropy lines are printed).

* Validate an existing mnemonic and print its entropy: `build/mntool --from-mnemonic "<words>" -l english`. Use `--from-mnemonic -` to read the mnemonic from stdin. Both ASCII whitespace and the Japanese ideographic space are accepted as separators. Add `--seed` (and `-p`) to also print the seed.

* `--from-entropy`/`--from-mnemonic` cannot be used together, and neither can be combined with an explicit `--num`.

* Output format:

```text
mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about
entropy: 00000000000000000000000000000000
seed: c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04
```

  `entropy:` is printed when `--entropy` is used in generate mode, and always in `--from-entropy`/`--from-mnemonic` modes. `seed:` is printed only when `--seed` is given.

* Check help doc by adding arg: `-h`, you can find all supported language names and options from the help doc.

## How to use the library

### Via CMake (recommended)

Build and install this library first (`cmake -DCMAKE_INSTALL_PREFIX=<prefix> .. && make install`), then in your own project:

```cmake
find_package(bip39_cpp CONFIG REQUIRED)
target_link_libraries(my_program PRIVATE bip39_cpp::bip39_cpp)
```

CMake automatically links the dependencies (`utf8proc`, `OpenSSL::Crypto`) in the correct order. Note that `--host-triplet x64-mingw-static` builds **static** dependencies, so point `CMAKE_PREFIX_PATH` (or `bip39_cpp_DIR`) at the install/vcpkg-installed directory and use the same triplet in your project.

### Manual linking with g++ (static library)

If you link `libbip39_cpp.a` by hand, the linker resolves static libraries left-to-right, so the dependencies must come **after** `-lbip39_cpp` (putting `-lutf8proc` first causes `undefined reference to 'utf8proc_NFKD'`):

```bash
g++ --std=c++17 main.cpp \
  -I/path/to/bip39_cpp/include \
  -L/path/to/bip39_cpp/build -lbip39_cpp \
  -L/path/to/vcpkg_installed/x64-mingw-static/lib -lutf8proc -lcrypto \
  -o my_program
```

Only `OpenSSL::Crypto` (`-lcrypto`) is needed, not `-lssl`.

The main class to convert between entropy and words is `Mnemonic`, the class is included by `include/mnemonic.h`. An object of `Mnemonic` also stores the language it was created with, and can create a seed with a passphrase string.

### Create Mnemonic object from words

Construct an object of class `Mnemonic` with `word list` and `language name`

```C++
Mnemonic(WordList const& word_list, std::string const& lang)
```

* The number of words must equal 12, 15, 18, 21 or 24, otherwise the constructor will throw an exception

* The checksum bits of the words are validated; the constructor throws an exception if the checksum is invalid or a word is not in the word list

* There are 10 languages the library currently supports: chinese_simplified, chinese_traditional, czech, english, french, italian, japanese, korean, portuguese, spanish. The constructor will throw an exception when the provided argument `lang` is not one of them.

### Create Mnemonic object from entropy

```C++
explicit Mnemonic(std::vector<uint8_t> entropy, std::string const& lang)
```

* The entropy size must be 16, 20, 24, 28 or 32 bytes (128, 160, 192, 224 or 256 bits), otherwise the constructor will throw an exception

* The language name must be valid otherwise an exception will be thrown.

### Create seed with passphrase

```C++
std::vector<uint8_t> CreateSeed(std::string_view passphrase) const
std::vector<uint8_t> CreateSeed(std::string_view passphrase, std::string_view lang) const
```

The method `Mnemonic::CreateSeed` will use current entropy(mnemonic words) to create a seed with a passphrase string. The first overload uses the language stored in the `Mnemonic` object (the one passed to the constructor); the second overload uses the explicitly provided `lang`. You can also pass an empty string as the passphrase, but we strongly suggest a stronger passphrase should be passed to this method. A 512-bit(64 bytes) seed buffer will be returned. An exception is thrown if the passphrase is not valid UTF-8 or contains a NUL character.

### Entropy and words

Once the mnemonic object is created, you can retrieve its properties by calling the following methods:

```C++
WordList GetWordList() const
WordList GetWordList(std::string const& lang) const
```

```C++
std::vector<uint8_t> const& GetEntropyData() const
```

```C++
std::string const& GetLang() const
```

The language stored in the object is the one passed to the constructor; `GetWordList(lang)` only converts using the given language and does not change the stored language. If a mnemonic may use a non-English language, pass that language to the constructor (or pass it explicitly to `CreateSeed`).

## Test

All the test cases are downloaded from [https://github.com/trezor/python-mnemonic/blob/master/vectors.json](https://github.com/trezor/python-mnemonic/blob/master/vectors.json) and it has been converted into C++ source file `src/test/test.cpp`
