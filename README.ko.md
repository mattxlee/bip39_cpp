# BIP39 C++ 구현

[English](README.md) | [日本語](README.ja.md) | 한국어 | [中文](README.zh.md)

C++로 작성된 BIP39 구현입니다.

[BIP039](https://github.com/bitcoin/bips/blob/master/bip-0039.mediawiki)

BIP039 웹사이트 인용:

This BIP describes the implementation of a mnemonic code or mnemonic sentence -- a group of easy to remember words -- for the generation of deterministic wallets.

## 의존성

### 설치해야 하는 도구

* CMake - 컴파일 스크립트를 생성하려면 CMake 3.10 이상이 필요합니다.

* unzip - vcpkg가 파일을 다운로드하고 압축을 해제하기 위해 필요합니다.

* pkg-config - Vcpkg에서도 필요한 도구입니다.

### 저장소 다운로드 및 초기화

Vcpkg는 필요한 라이브러리를 관리하기 위해 서브모듈로 추가되어 있습니다. 저장소를 클론한 뒤 서브모듈을 초기화하고, `vcpkg` 디렉터리에서 vcpkg를 초기화해야 합니다.

```bash
git clone https://github.com/mattxlee/bip39_cpp && cd bip39_cpp && git submodule update --init # 저장소 초기화
cd vcpkg && ./bootstrap-vcpkg.sh # vcpkg 초기화
```

## 포함된 구성 요소

* 라이브러리 - 이 라이브러리를 링크하여 자신만의 니모닉 도구를 만들 수 있습니다.

* 테스트 케이스 - 모든 테스트 케이스는 BIP39 공식 웹사이트에서 가져왔으며 모두 통과해야 합니다.

* 니모닉 문장 생성 도구 - 다양한 길이와 언어로 새로운 니모닉 문장을 생성할 수 있는 도구를 제공합니다.

## 컴파일 방법

이 단계를 진행하기 전에 vcpkg 초기화가 완료되었고 필요한 도구가 모두 설치되어 있는지 확인하세요.

1. 저장소를 클론합니다: `git clone https://github.com/mattxlee/bip39_cpp`

2. 프로젝트 루트 안에 빌드 디렉터리를 만듭니다: `mkdir build && cd build`

3. 간단하게 Makefile을 준비합니다: `cmake ..`

기본적으로 테스트 케이스 바이너리는 빌드되지 않습니다. `-DBUILD_TEST=1` 인자를 추가하여 빌드 스크립트를 준비하세요. 컴파일이 끝나면 테스트 프로그램은 `build/bip39_test`에서 사용할 수 있습니다. 직접 실행하거나 `make test`를 실행하면 테스트 결과를 확인할 수 있습니다.

4. `make`를 실행하여 컴파일을 시작합니다. 오류 없이 완료되면 필요한 바이너리가 준비됩니다.

## 니모닉 생성 도구(`mntool`) 사용법

컴파일 전에 `-DBUILD_MNTOOL=1`를 지정하여 빌드합니다:

```bash
cmake -S . -B build -DBUILD_MNTOOL=1
cmake --build build
```

실행 파일은 `build/mntool`입니다.

### 옵션

| 옵션 | 설명 | 기본값 |
| --- | --- | --- |
| `-h`, `--help` | 도움말과 지원 언어 목록을 표시합니다 | - |
| `-n`, `--num <number>` | 생성할 단어 수: 12, 15, 18, 21, 24 | `24` |
| `-l`, `--lang <name>` | 니모닉 언어: `chinese_simplified`, `chinese_traditional`, `czech`, `english`, `french`, `italian`, `japanese`, `korean`, `portuguese`, `spanish` | `english` |
| `-e`, `--from-entropy <hex>` | 무작위 바이트 대신 16진수 엔트로피 문자열(16, 20, 24, 28, 32바이트)로 니모닉을 생성합니다 | - |
| `-m`, `--from-mnemonic <words>` | 기존 니모닉을 검증하고 엔트로피를 출력합니다. `-`를 지정하면 표준 입력에서 읽습니다 | - |
| `--entropy` | 생성 모드에서 `entropy: <hex>`를 출력합니다(변환 모드에서는 항상 출력) | 꺼짐 |
| `--seed` | `CreateSeed`를 사용하여 `seed: <hex>`를 출력합니다(PBKDF2-HMAC-SHA512, 2048회, 64바이트) | 꺼짐 |
| `-p`, `--passphrase <str>` | `--seed`와 함께 사용하는 패스프레이즈이며 `--seed`가 필요합니다 | 빈 문자열 |

참고:

* `--from-entropy`와 `--from-mnemonic`은 함께 사용할 수 없으며, 둘 다 명시적인 `--num`과 함께 사용할 수 없습니다.
* `--from-mnemonic -`는 구분자로 ASCII 공백과 일본어 전각 공백(U+3000)을 모두 허용합니다.
* 명령줄로 전달한 패스프레이즈는 셸 기록과 프로세스 목록에 노출됩니다. 공유 환경에서 실행할 때는 이 점을 주의하세요.
* 오류(잘못된 옵션, 잘못된 언어, 잘못된 엔트로피/16진수, 잘못된 니모닉 또는 체크섬, 잘못된 UTF-8, 옵션 충돌)는 표준 오류에 출력되고 종료 코드 1로 종료됩니다.

### 예제

```bash
# 무작위 24단어 영어 니모닉 생성(기본값)
./build/mntool

# 영어, 일본어, 한국어로 12단어 생성
./build/mntool -n 12 -l english
./build/mntool -n 12 -l japanese
./build/mntool -n 12 -l korean

# 엔트로피와 시드 출력
./build/mntool -n 12 --entropy --seed -p TREZOR

# 엔트로피에서 니모닉 생성(16~32바이트 16진수)
./build/mntool --from-entropy 00000000000000000000000000000000 -l english

# 기존 니모닉 검증 후 엔트로피/시드 출력
./build/mntool --from-mnemonic "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about" -l english --seed -p TREZOR

# 표준 입력에서 니모닉 읽기
printf 'abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\n' \
  | ./build/mntool --from-mnemonic - -l english
```

### 출력 형식

```text
mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about
entropy: 00000000000000000000000000000000
seed: c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04
```

`mnemonic (<lang>): ...` 줄은 항상 출력됩니다. `entropy:`는 생성 모드에서 `--entropy`를 지정한 경우와 `--from-entropy`/`--from-mnemonic` 모드에서 항상 출력됩니다. `seed:`는 `--seed`를 지정한 경우에만 출력됩니다.

### 난수 생성과 보안

생성 모드(`-n`/`--num`으로 `mntool` 실행)에서 엔트로피는 `RandomBytes`(`src/random.cpp`)가 생성하며, 내부적으로 OpenSSL의 `RAND_bytes`를 호출합니다. `RAND_bytes`는 암호학적으로 안전한 의사 난수 생성기(CSPRNG)로, 운영체제의 엔트로피 원천(예: Linux의 `getrandom`/`/dev/urandom`, Windows의 `BCryptGenRandom`, macOS의 OS 엔트로피 API)을 시드로 사용합니다. 반환값을 검사하므로 OpenSSL이 난수를 생성하지 못하면 약한 난수나 0으로 채워진 엔트로피로 대체하지 않고 오류를 출력하고 종료 코드 1로 종료합니다.

엔트로피 길이는 12, 15, 18, 21, 24단어에 대해 각각 128, 160, 192, 224, 256비트입니다. BIP39 체크섬은 이 엔트로피에서 SHA-256으로 계산되며 추가 엔트로피가 아닙니다.

따라서 생성의 보안성은 실행 중인 시스템의 OpenSSL 라이브러리와 운영체제 엔트로피 원천의 보안 수준과 같습니다. 침해된 시스템, 오래되었거나 잘못 설정된 OpenSSL, 그리고 터미널 출력·셸 기록/프로세스 인자(`-p`)·생성된 니모닉/엔트로피/시드를 관찰할 수 있는 공격자로부터 보호하지는 못합니다. 생성된 비밀 정보를 안전하게 보관하고 신뢰할 수 있는 최신 시스템에서 `mntool`을 실행하세요. `--from-entropy` 모드에서는 난수를 생성하지 않고 호출자가 제공한 엔트로피를 사용합니다.

## 라이브러리 사용법

### CMake 사용(권장)

먼저 이 라이브러리를 빌드하고 설치한 뒤(`cmake -DCMAKE_INSTALL_PREFIX=<prefix> .. && make install`), 자신의 프로젝트에 다음을 추가합니다:

```cmake
find_package(bip39_cpp CONFIG REQUIRED)
target_link_libraries(my_program PRIVATE bip39_cpp::bip39_cpp)
```

CMake가 의존성(`utf8proc`, `OpenSSL::Crypto`)을 올바른 순서로 자동으로 링크합니다. `--host-triplet x64-mingw-static`은 **정적** 의존성을 빌드하므로 `CMAKE_PREFIX_PATH`(또는 `bip39_cpp_DIR`)를 설치 위치/vcpkg 설치 디렉터리로 지정하고 프로젝트에서도 동일한 triplet을 사용하세요.

### g++로 수동 링크(정적 라이브러리)

`libbip39_cpp.a`를 직접 링크하는 경우 정적 링커는 왼쪽에서 오른쪽으로 해석하므로 의존 라이브러리는 `-lbip39_cpp` **뒤**에 와야 합니다(`-lutf8proc`을 앞에 두면 `undefined reference to 'utf8proc_NFKD'` 오류가 발생합니다):

```bash
g++ --std=c++17 main.cpp \
  -I/path/to/bip39_cpp/include \
  -L/path/to/bip39_cpp/build -lbip39_cpp \
  -L/path/to/vcpkg_installed/x64-mingw-static/lib -lutf8proc -lcrypto \
  -o my_program
```

`OpenSSL::Crypto`(`-lcrypto`)만 필요하며 `-lssl`은 필요하지 않습니다.

엔트로피와 단어를 상호 변환하는 주요 클래스는 `Mnemonic`이며 `include/mnemonic.h`에 포함되어 있습니다. `Mnemonic` 객체는 생성 시 사용한 언어도 저장하며, 패스프레이즈 문자열로 시드를 만들 수 있습니다.

### 단어로 Mnemonic 객체 생성

단어 목록과 언어 이름으로 `Mnemonic` 객체를 생성합니다:

```C++
Mnemonic(WordList const& word_list, std::string const& lang)
```

* 단어 수는 12, 15, 18, 21, 24 중 하나여야 하며, 그렇지 않으면 생성자가 예외를 던집니다.

* 단어의 체크섬 비트가 검증되며, 체크섬이 잘못되었거나 단어 목록에 없는 단어가 있으면 예외를 던집니다.

* 현재 지원하는 언어는 10가지입니다: chinese_simplified, chinese_traditional, czech, english, french, italian, japanese, korean, portuguese, spanish. `lang`이 이 중 하나가 아니면 예외를 던집니다.

### 엔트로피로 Mnemonic 객체 생성

```C++
explicit Mnemonic(std::vector<uint8_t> entropy, std::string const& lang)
```

* 엔트로피 크기는 16, 20, 24, 28, 32바이트(128, 160, 192, 224, 256비트)여야 하며, 그렇지 않으면 예외를 던집니다.

* 언어 이름이 유효하지 않으면 예외를 던집니다.

### 패스프레이즈로 시드 생성

```C++
std::vector<uint8_t> CreateSeed(std::string_view passphrase) const
std::vector<uint8_t> CreateSeed(std::string_view passphrase, std::string_view lang) const
```

`Mnemonic::CreateSeed`는 현재 엔트로피(니모닉 단어)와 패스프레이즈 문자열로 시드를 생성합니다. 첫 번째 오버로드는 `Mnemonic` 객체에 저장된 언어(생성자에 전달한 언어)를 사용하고, 두 번째 오버로드는 명시적으로 지정한 `lang`을 사용합니다. 빈 문자열을 패스프레이즈로 전달할 수도 있지만 더 강력한 패스프레이즈를 전달할 것을 강력히 권장합니다. 512비트(64바이트) 시드 버퍼가 반환됩니다. 패스프레이즈가 유효한 UTF-8이 아니거나 NUL 문자를 포함하면 예외를 던집니다.

### 엔트로피와 단어

`Mnemonic` 객체를 생성한 후 다음 메서드로 속성을 가져올 수 있습니다:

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

객체에 저장되는 언어는 생성자에 전달한 언어입니다. `GetWordList(lang)`은 지정한 언어로 변환만 하며 저장된 언어를 변경하지 않습니다. 영어가 아닌 언어의 니모닉을 다루는 경우 생성자에 해당 언어를 전달하세요(또는 `CreateSeed`에 명시적으로 전달하세요).

## 테스트

모든 테스트 케이스는 [https://github.com/trezor/python-mnemonic/blob/master/vectors.json](https://github.com/trezor/python-mnemonic/blob/master/vectors.json)에서 다운로드되었으며 C++ 소스 파일 `src/test/test.cpp`로 변환되었습니다.
