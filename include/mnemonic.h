#ifndef MNEMONIC_HPP
#define MNEMONIC_HPP

#include <cstddef>
#include <cstdint>

#include <vector>

#include <string>
#include <string_view>

namespace bip39 {

using WordList = std::vector<std::string>;

class Mnemonic {
public:
    static bool IsValidNumMnemonicSentences(int n);

    static bool IsValidEntropySize(std::size_t size);

    static int GetEntBitsByNumMnemonicSentences(int n);

    explicit Mnemonic(std::vector<uint8_t> entropy, std::string const& lang = "english");

    Mnemonic(WordList const& word_list, std::string const& lang);

    WordList GetWordList(std::string const& lang) const;

    WordList GetWordList() const;

    std::vector<uint8_t> const& GetEntropyData() const;

    std::string const& GetLang() const;

    std::vector<uint8_t> CreateSeed(std::string_view passphrase) const;

    std::vector<uint8_t> CreateSeed(std::string_view passphrase, std::string_view lang) const;

private:
    std::vector<uint8_t> entropy_;
    std::string lang_;
};

} // namespace bip39

#endif
