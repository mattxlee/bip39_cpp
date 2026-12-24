# BIP39 C++ 实现

[English](README.md) | [日本語](README.ja.md) | [한국어](README.ko.md) | 中文

另一个使用 C++ 编写的 BIP39 实现。

[BIP039](https://github.com/bitcoin/bips/blob/master/bip-0039.mediawiki)

引用自 BIP039 网站：

This BIP describes the implementation of a mnemonic code or mnemonic sentence -- a group of easy to remember words -- for the generation of deterministic wallets.

## 依赖

### 需要安装的工具

* CMake - 需要安装 CMake 3.10 或更高版本以生成编译脚本。

* unzip - 安装 unzip 以允许 vcpkg 下载并解压文件。

* pkg-config - Vcpkg 同样需要此工具。

### 下载本仓库并初始化

Vcpkg 作为子模块添加用于管理所需库。克隆仓库后需要初始化子模块，还需要在 `vcpkg` 目录中初始化 vcpkg。请按照以下说明进行初始化。

```bash
git clone https://github.com/mattxlee/bip39_cpp && cd bip39_cpp && git submodule update --init # 初始化 git 仓库
cd vcpkg && ./bootstrap-vcpkg.sh # 初始化 vcpkg
```

## 包含的组件

* 一个库 - 链接此库以构建你自己的助记词工具。

* 测试用例 - 所有测试用例均来自 BIP39 官方网站，且应当全部通过。

* 助记词句子生成工具 - 提供一个可以生成不同长度或不同语言的新助记词句子的工具。

## 编译说明

在执行这一步之前，应已成功初始化 vcpkg 并安装了所有必需工具。

1. 克隆本仓库：`git clone https://github.com/mattxlee/bip39_cpp`

2. 在项目根目录内创建构建目录：`mkdir build && cd build`

3. 以简单方式准备 Makefile：`cmake ..`

该脚本默认不会构建测试用例的二进制文件，可以添加参数 `-DBUILD_TEST=1` 来准备构建脚本。编译完成后，测试程序应位于 `build/bip39_test`。直接运行该程序或运行 `make test` 即可查看测试结果。

4. 运行命令 `make` 开始编译，编译完成后即可得到所需的二进制文件，且不应出现任何错误。

## 助记词生成工具（`mntool`）的使用方法

在编译前添加参数 `-DBUILD_MNTOOL=1` 来构建：

```bash
cmake -S . -B build -DBUILD_MNTOOL=1
cmake --build build
```

可执行文件为 `build/mntool`。

### 选项

| 选项 | 说明 | 默认值 |
| --- | --- | --- |
| `-h`, `--help` | 显示帮助和支持的语言列表 | - |
| `-n`, `--num <number>` | 生成的单词数：12、15、18、21 或 24 | `24` |
| `-l`, `--lang <name>` | 助记词语言：`chinese_simplified`、`chinese_traditional`、`czech`、`english`、`french`、`italian`、`japanese`、`korean`、`portuguese`、`spanish` | `english` |
| `-e`, `--from-entropy <hex>` | 从十六进制熵字符串（16、20、24、28 或 32 字节）生成助记词，而不是使用随机字节 | - |
| `-m`, `--from-mnemonic <words>` | 校验已有助记词并输出其熵；使用 `-` 从标准输入读取助记词 | - |
| `--entropy` | 在生成模式下输出 `entropy: <hex>`（转换模式下总是输出） | 关闭 |
| `--seed` | 使用 `CreateSeed` 输出 `seed: <hex>`（PBKDF2-HMAC-SHA512，2048 轮，64 字节） | 关闭 |
| `-p`, `--passphrase <str>` | 与 `--seed` 一起使用的口令；必须配合 `--seed` | 空字符串 |

注意事项：

* `--from-entropy` 与 `--from-mnemonic` 不能同时使用，且二者都不能与显式的 `--num` 一起使用。
* `--from-mnemonic -` 同时接受 ASCII 空白字符和日文全角空格（U+3000）作为分隔符。
* 通过命令行传入的口令会暴露在 shell 历史和进程列表中；在共享环境中运行时请注意这一风险。
* 错误（无效选项、无效语言、无效熵/十六进制、无效助记词或校验和、无效 UTF-8、冲突选项）会输出到标准错误并以退出码 1 退出。

### 示例

```bash
# 生成随机的 24 词英文助记词（默认）
./build/mntool

# 生成 12 词英文、日文或韩文助记词
./build/mntool -n 12 -l english
./build/mntool -n 12 -l japanese
./build/mntool -n 12 -l korean

# 输出熵和种子
./build/mntool -n 12 --entropy --seed -p TREZOR

# 从熵生成助记词（16~32 字节十六进制）
./build/mntool --from-entropy 00000000000000000000000000000000 -l english

# 校验已有助记词并输出熵/种子
./build/mntool --from-mnemonic "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about" -l english --seed -p TREZOR

# 从标准输入读取助记词
printf 'abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\n' \
  | ./build/mntool --from-mnemonic - -l english
```

### 输出格式

```text
mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about
entropy: 00000000000000000000000000000000
seed: c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04
```

`mnemonic (<lang>): ...` 行总是会输出。生成模式下使用 `--entropy` 时输出 `entropy:`，在 `--from-entropy`/`--from-mnemonic` 模式下总是输出 `entropy:`。只有指定 `--seed` 时才输出 `seed:`。

### 随机数与安全性

在生成模式（使用 `-n`/`--num` 运行 `mntool`）下，熵由 `RandomBytes`（`src/random.cpp`）生成，它调用 OpenSSL 的 `RAND_bytes`。`RAND_bytes` 是密码学安全的伪随机数生成器（CSPRNG），其种子来自操作系统的熵源（例如 Linux 上的 `getrandom`/`/dev/urandom`、Windows 上的 `BCryptGenRandom` 以及 macOS 上的系统熵 API）。`mntool` 会检查其返回值：如果 OpenSSL 无法生成随机字节，程序会报错并以退出码 1 退出，而不会退回到弱随机数或全零熵。

12、15、18、21、24 词对应的熵长度分别为 128、160、192、224、256 位。BIP39 校验和由该熵通过 SHA-256 计算得到，不会增加额外熵。

因此，生成过程的安全性取决于运行机器上的 OpenSSL 库和操作系统熵源的安全程度。它无法防御已被入侵的系统、过时或配置错误的 OpenSSL，以及能够观察终端输出、shell 历史/进程参数（`-p`）或生成助记词/熵/种子的攻击者。请妥善保管生成的敏感信息，并在可信、及时更新的系统上运行 `mntool`。`--from-entropy` 模式不会生成随机字节，而是使用调用方提供的熵。

## 如何使用库

### 通过 CMake（推荐）

先构建并安装本库（`cmake -DCMAKE_INSTALL_PREFIX=<prefix> .. && make install`），然后在你自己的项目中添加：

```cmake
find_package(bip39_cpp CONFIG REQUIRED)
target_link_libraries(my_program PRIVATE bip39_cpp::bip39_cpp)
```

CMake 会自动按正确顺序链接依赖（`utf8proc`、`OpenSSL::Crypto`）。注意 `--host-triplet x64-mingw-static` 会构建**静态**依赖，因此请将 `CMAKE_PREFIX_PATH`（或 `bip39_cpp_DIR`）指向安装目录/vcpkg 安装目录，并在你的项目中使用相同的 triplet。

### 使用 g++ 手动链接（静态库）

如果手动链接 `libbip39_cpp.a`，静态链接器从左到右解析，因此依赖库必须放在 `-lbip39_cpp` **之后**（如果把 `-lutf8proc` 放在前面，会出现 `undefined reference to 'utf8proc_NFKD'`）：

```bash
g++ --std=c++17 main.cpp \
  -I/path/to/bip39_cpp/include \
  -L/path/to/bip39_cpp/build -lbip39_cpp \
  -L/path/to/vcpkg_installed/x64-mingw-static/lib -lutf8proc -lcrypto \
  -o my_program
```

只需要 `OpenSSL::Crypto`（`-lcrypto`），不需要 `-lssl`。

用于在熵和单词之间转换的主要类是 `Mnemonic`，该类包含在 `include/mnemonic.h` 中。`Mnemonic` 对象还会保存创建时使用的语言，并且可以使用口令字符串生成种子。

### 从单词创建 Mnemonic 对象

使用单词列表和语言名称构造 `Mnemonic` 对象：

```C++
Mnemonic(WordList const& word_list, std::string const& lang)
```

* 单词数量必须为 12、15、18、21 或 24，否则构造函数会抛出异常。

* 会校验单词的校验和位；如果校验和无效或某个单词不在单词列表中，构造函数会抛出异常。

* 当前支持 10 种语言：chinese_simplified、chinese_traditional、czech、english、french、italian、japanese、korean、portuguese、spanish。如果传入的 `lang` 不在其中，构造函数会抛出异常。

### 从熵创建 Mnemonic 对象

```C++
explicit Mnemonic(std::vector<uint8_t> entropy, std::string const& lang)
```

* 熵大小必须为 16、20、24、28 或 32 字节（128、160、192、224 或 256 位），否则构造函数会抛出异常。

* 语言名称必须有效，否则会抛出异常。

### 使用口令创建种子

```C++
std::vector<uint8_t> CreateSeed(std::string_view passphrase) const
std::vector<uint8_t> CreateSeed(std::string_view passphrase, std::string_view lang) const
```

`Mnemonic::CreateSeed` 会使用当前熵（助记词）和口令字符串创建种子。第一个重载使用 `Mnemonic` 对象中保存的语言（构造时传入的语言）；第二个重载使用显式提供的 `lang`。也可以传入空字符串作为口令，但我们强烈建议传入更强的口令。返回 512 位（64 字节）的种子缓冲区。如果口令不是有效的 UTF-8 或包含 NUL 字符，会抛出异常。

### 熵与单词

创建 `Mnemonic` 对象后，可以通过以下方法获取其属性：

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

对象中保存的语言是构造时传入的语言；`GetWordList(lang)` 仅按指定语言进行转换，不会改变保存的语言。如果助记词可能使用非英语语言，请将语言传给构造函数（或显式传给 `CreateSeed`）。

## 测试

所有测试用例均下载自 [https://github.com/trezor/python-mnemonic/blob/master/vectors.json](https://github.com/trezor/python-mnemonic/blob/master/vectors.json)，并已转换为 C++ 源文件 `src/test/test.cpp`。
