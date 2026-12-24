# BIP39 C++ 実装

[English](README.md) | 日本語 | [한국어](README.ko.md) | [中文](README.zh.md)

C++ で書かれた BIP39 の実装です。

[BIP039](https://github.com/bitcoin/bips/blob/master/bip-0039.mediawiki)

BIP039 のサイトからの引用：

This BIP describes the implementation of a mnemonic code or mnemonic sentence -- a group of easy to remember words -- for the generation of deterministic wallets.

## 依存関係

### インストールが必要なツール

* CMake - コンパイルスクリプトを生成するために CMake 3.10 以上が必要です。

* unzip - vcpkg がファイルをダウンロード・展開するために必要です。

* pkg-config - Vcpkg でも必要なツールです。

### リポジトリのダウンロードと初期化

Vcpkg は必要なライブラリを管理するためにサブモジュールとして追加されています。リポジトリをクローンした後にサブモジュールを初期化し、`vcpkg` ディレクトリで vcpkg を初期化してください。

```bash
git clone https://github.com/mattxlee/bip39_cpp && cd bip39_cpp && git submodule update --init # リポジトリを初期化
cd vcpkg && ./bootstrap-vcpkg.sh # vcpkg を初期化
```

## 含まれるコンポーネント

* ライブラリ - このライブラリをリンクして独自のニーモニックツールを構築できます。

* テストケース - すべてのテストケースは BIP39 公式サイトから取得したもので、すべて成功するはずです。

* ニーモニック文生成ツール - 異なる長さや言語で新しいニーモニック文を生成できるツールを提供します。

## コンパイル手順

この手順を行う前に、vcpkg の初期化が完了し、必要なツールがすべてインストールされていることを確認してください。

1. このリポジトリをクローンします：`git clone https://github.com/mattxlee/bip39_cpp`

2. プロジェクトルート内にビルドディレクトリを作成します：`mkdir build && cd build`

3. 簡単に Makefile を準備します：`cmake ..`

デフォルトではテストケースのバイナリはビルドされません。`-DBUILD_TEST=1` を追加してビルドスクリプトを準備してください。コンパイル完了後、テストプログラムは `build/bip39_test` から利用できます。直接実行するか、`make test` を実行するとテスト結果を確認できます。

4. `make` を実行してコンパイルを開始します。エラーがなければ必要なバイナリが完成します。

## ニーモニック生成ツール（`mntool`）の使い方

コンパイル前に `-DBUILD_MNTOOL=1` を指定してビルドします：

```bash
cmake -S . -B build -DBUILD_MNTOOL=1
cmake --build build
```

実行ファイルは `build/mntool` です。

### オプション

| オプション | 説明 | デフォルト |
| --- | --- | --- |
| `-h`, `--help` | ヘルプと対応言語の一覧を表示します | - |
| `-n`, `--num <number>` | 生成する語数：12、15、18、21、24 | `24` |
| `-l`, `--lang <name>` | ニーモニックの言語：`chinese_simplified`、`chinese_traditional`、`czech`、`english`、`french`、`italian`、`japanese`、`korean`、`portuguese`、`spanish` | `english` |
| `-e`, `--from-entropy <hex>` | ランダムバイトの代わりに 16 進数のエントロピー文字列（16、20、24、28、32 バイト）からニーモニックを生成します | - |
| `-m`, `--from-mnemonic <words>` | 既存のニーモニックを検証してエントロピーを出力します。`-` を指定すると標準入力から読み取ります | - |
| `--entropy` | 生成モードで `entropy: <hex>` を出力します（変換モードでは常に出力） | オフ |
| `--seed` | `CreateSeed` を使って `seed: <hex>` を出力します（PBKDF2-HMAC-SHA512、2048 ラウンド、64 バイト） | オフ |
| `-p`, `--passphrase <str>` | `--seed` で使うパスフレーズ。`--seed` が必要です | 空文字列 |

注意：

* `--from-entropy` と `--from-mnemonic` は同時に使用できません。また、どちらも明示的な `--num` と併用できません。
* `--from-mnemonic -` は区切り文字として ASCII の空白と日本語の全角空白（U+3000）の両方を受け付けます。
* コマンドラインで指定したパスフレーズはシェルの履歴やプロセス一覧に表示されます。共有環境で実行する場合はこの点に注意してください。
* エラー（不正なオプション、不正な言語、不正なエントロピー/16 進数、不正なニーモニックやチェックサム、不正な UTF-8、オプションの競合）は標準エラー出力に表示され、終了コード 1 で終了します。

### 使用例

```bash
# ランダムな 24 語の英語ニーモニックを生成（デフォルト）
./build/mntool

# 英語、日本語、韓国語で 12 語を生成
./build/mntool -n 12 -l english
./build/mntool -n 12 -l japanese
./build/mntool -n 12 -l korean

# エントロピーとシードを出力
./build/mntool -n 12 --entropy --seed -p TREZOR

# エントロピーからニーモニックを生成（16〜32 バイトの 16 進数）
./build/mntool --from-entropy 00000000000000000000000000000000 -l english

# 既存のニーモニックを検証してエントロピー/シードを出力
./build/mntool --from-mnemonic "abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about" -l english --seed -p TREZOR

# 標準入力からニーモニックを読み取る
printf 'abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about\n' \
  | ./build/mntool --from-mnemonic - -l english
```

### 出力形式

```text
mnemonic (english): abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon abandon about
entropy: 00000000000000000000000000000000
seed: c55257c360c07c72029aebc1b53c05ed0362ada38ead3e3e9efa3708e53495531f09a6987599d18264c1e1c92f2cf141630c7a3c4ab7c81b2f001698e7463b04
```

`mnemonic (<lang>): ...` の行は常に出力されます。`entropy:` は生成モードで `--entropy` を指定した場合、および `--from-entropy`/`--from-mnemonic` モードでは常に出力されます。`seed:` は `--seed` を指定した場合のみ出力されます。

### 乱数生成と安全性

生成モード（`-n`/`--num` を指定して `mntool` を実行）では、エントロピーは `RandomBytes`（`src/random.cpp`）によって生成され、OpenSSL の `RAND_bytes` を呼び出します。`RAND_bytes` は暗号学的に安全な擬似乱数生成器（CSPRNG）で、オペレーティングシステムのエントロピー源（例：Linux の `getrandom`/`/dev/urandom`、Windows の `BCryptGenRandom`、macOS の OS エントロピー API）をシードとして使用します。戻り値は検査され、OpenSSL が乱数を生成できない場合は、弱い乱数やゼロ埋めのエントロピーにフォールバックせず、エラーを報告して終了コード 1 で終了します。

エントロピーの長さは、12、15、18、21、24 語に対してそれぞれ 128、160、192、224、256 ビットです。BIP39 のチェックサムはこのエントロピーから SHA-256 で計算されるもので、追加のエントロピーではありません。

したがって、生成の安全性は、実行するマシン上の OpenSSL ライブラリとオペレーティングシステムのエントロピー源の安全性と同程度です。侵害されたシステム、古いまたは誤設定された OpenSSL、および端末出力・シェル履歴やプロセス引数（`-p`）・生成されたニーモニック/エントロピー/シードを覗ける攻撃者からは保護されません。生成された秘密情報は安全に保管し、信頼できる最新のシステムで `mntool` を実行してください。`--from-entropy` モードは乱数を生成せず、呼び出し元が指定したエントロピーを使用します。

## ライブラリの使い方

### CMake 経由（推奨）

まずこのライブラリをビルド・インストールし（`cmake -DCMAKE_INSTALL_PREFIX=<prefix> .. && make install`）、その後で自作プロジェクトに以下を追加します：

```cmake
find_package(bip39_cpp CONFIG REQUIRED)
target_link_libraries(my_program PRIVATE bip39_cpp::bip39_cpp)
```

CMake が依存関係（`utf8proc`、`OpenSSL::Crypto`）を正しい順序で自動的にリンクします。`--host-triplet x64-mingw-static` では **静的** 依存関係がビルドされるため、`CMAKE_PREFIX_PATH`（または `bip39_cpp_DIR`）をインストール先/vcpkg のインストール先ディレクトリに設定し、プロジェクトでも同じ triplet を使用してください。

### g++ による手動リンク（静的ライブラリ）

`libbip39_cpp.a` を手動でリンクする場合、静的リンカは左から右へ解決するため、依存ライブラリは `-lbip39_cpp` の **後** に指定する必要があります（`-lutf8proc` を先に置くと `undefined reference to 'utf8proc_NFKD'` になります）：

```bash
g++ --std=c++17 main.cpp \
  -I/path/to/bip39_cpp/include \
  -L/path/to/bip39_cpp/build -lbip39_cpp \
  -L/path/to/vcpkg_installed/x64-mingw-static/lib -lutf8proc -lcrypto \
  -o my_program
```

必要なのは `OpenSSL::Crypto`（`-lcrypto`）のみで、`-lssl` は不要です。

エントロピーと単語の相互変換を行うメインクラスは `Mnemonic` で、`include/mnemonic.h` に含まれています。`Mnemonic` オブジェクトは作成時の言語も保持し、パスフレーズ文字列からシードを作成できます。

### 単語から Mnemonic オブジェクトを作成

単語リストと言語名を指定して `Mnemonic` オブジェクトを作成します：

```C++
Mnemonic(WordList const& word_list, std::string const& lang)
```

* 単語数は 12、15、18、21、24 のいずれかである必要があり、それ以外の場合はコンストラクタが例外を投げます。

* 単語のチェックサムビットが検証され、チェックサムが不正な場合や単語リストに存在しない単語が含まれる場合は例外を投げます。

* 現在サポートしている言語は 10 種類です：chinese_simplified、chinese_traditional、czech、english、french、italian、japanese、korean、portuguese、spanish。`lang` がこれらのいずれでもない場合は例外を投げます。

### エントロピーから Mnemonic オブジェクトを作成

```C++
explicit Mnemonic(std::vector<uint8_t> entropy, std::string const& lang)
```

* エントロピーのサイズは 16、20、24、28、32 バイト（128、160、192、224、256 ビット）である必要があり、それ以外の場合は例外を投げます。

* 言語名が不正な場合も例外を投げます。

### パスフレーズでシードを作成

```C++
std::vector<uint8_t> CreateSeed(std::string_view passphrase) const
std::vector<uint8_t> CreateSeed(std::string_view passphrase, std::string_view lang) const
```

`Mnemonic::CreateSeed` は現在のエントロピー（ニーモニックの単語）とパスフレーズ文字列からシードを作成します。最初のオーバーロードは `Mnemonic` オブジェクトに保存された言語（コンストラクタに渡した言語）を使用し、2 番目のオーバーロードは明示的に指定した `lang` を使用します。空文字列をパスフレーズとして渡すこともできますが、より強力なパスフレーズを渡すことを強く推奨します。512 ビット（64 バイト）のシードバッファが返されます。パスフレーズが不正な UTF-8 である場合、または NUL 文字を含む場合は例外を投げます。

### エントロピーと単語

`Mnemonic` オブジェクトを作成した後、以下のメソッドでプロパティを取得できます：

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

オブジェクトに保存される言語はコンストラクタに渡した言語です。`GetWordList(lang)` は指定した言語で変換するだけで、保存されている言語は変更しません。英語以外の言語のニーモニックを扱う場合は、コンストラクタにその言語を渡してください（または `CreateSeed` に明示的に渡してください）。

## テスト

すべてのテストケースは [https://github.com/trezor/python-mnemonic/blob/master/vectors.json](https://github.com/trezor/python-mnemonic/blob/master/vectors.json) からダウンロードされ、C++ ソースファイル `src/test/test.cpp` に変換されています。
