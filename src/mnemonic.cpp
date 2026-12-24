#include "mnemonic.h"

#include <algorithm>
#include <stdexcept>
#include <utility>

#include <utf8proc.h>

#include <openssl/evp.h>

#include "langs.h"
#include "toolbox.h"

#include "sha256.h"
#include "bit_opts.h"

namespace bip39 {

bool Mnemonic::IsValidNumMnemonicSentences(int n)
{
    return !(n % 3 != 0 || n < 12 || n > 24);
}

bool Mnemonic::IsValidEntropySize(std::size_t size)
{
    return size == 16 || size == 20 || size == 24 || size == 28 || size == 32;
}

namespace {

std::string NormalizeString(std::string_view src)
{
    if (src.find('\0') != std::string_view::npos) {
        throw std::runtime_error("invalid string: contains NUL character");
    }
    std::string input(src);
    uint8_t* sz = utf8proc_NFKD(reinterpret_cast<uint8_t const*>(input.c_str()));
    if (sz == nullptr) {
        throw std::runtime_error("failed to normalize string: invalid UTF-8 input");
    }
    std::string res(reinterpret_cast<char const*>(sz));
    utf8proc_free(sz);
    return res;
}

} // namespace

int Mnemonic::GetEntBitsByNumMnemonicSentences(int n)
{
    if (!IsValidNumMnemonicSentences(n)) {
        throw std::runtime_error("invalid number of mnemonic sentences");
    }
    return n * 32 / 3;
}

Mnemonic::Mnemonic(std::vector<uint8_t> entropy, std::string const& lang)
    : entropy_(std::move(entropy))
    , lang_(lang)
{
    if (!IsValidEntropySize(entropy_.size())) {
        throw std::runtime_error("invalid entropy size");
    }
    if (!utils::LangExists(lang_)) {
        throw std::runtime_error("invalid lang name");
    }
}

Mnemonic::Mnemonic(WordList const& word_list, std::string const& lang)
    : lang_(lang)
{
    if (word_list.size() % 3 != 0 || word_list.size() < 12 || word_list.size() > 24) {
        throw std::runtime_error("invalid number of words to convert");
    }
    if (!utils::LangExists(lang_)) {
        throw std::runtime_error("invalid lang name");
    }
    Bits bits;
    for (auto const& word : word_list) {
        int index = utils::GetLangIndex(lang_, NormalizeString(word));
        if (index == -1) {
            throw std::runtime_error("index of the word cannot be found");
        }
        bits.AddBits(11, static_cast<uint16_t>(index));
    }
    int num_ent_bits = static_cast<int>(word_list.size()) * 32 / 3;
    int num_entropy_bytes = num_ent_bits / 8;
    int num_check_sum = static_cast<int>(word_list.size()) / 3;
    auto const& data = bits.GetData();
    entropy_.assign(std::cbegin(data), std::cbegin(data) + num_entropy_bytes);

    SHA256 sha;
    sha.Update(entropy_.data(), static_cast<int>(entropy_.size()));
    auto const& sha_res = sha.GetResult();
    uint8_t expected_check_sum = static_cast<uint8_t>(sha_res[0] >> (8 - num_check_sum));
    uint8_t actual_check_sum = static_cast<uint8_t>(data[num_entropy_bytes] >> (8 - num_check_sum));
    if (expected_check_sum != actual_check_sum) {
        throw std::runtime_error("invalid checksum of mnemonic words");
    }
}

WordList Mnemonic::GetWordList(std::string const& lang) const
{
    if (!IsValidEntropySize(entropy_.size())) {
        throw std::runtime_error("invalid entropy size");
    }
    if (!utils::LangExists(lang)) {
        throw std::runtime_error("invalid lang name");
    }
    auto data = entropy_;
    int num_bits = static_cast<int>(entropy_.size()) * 8;
    SHA256 sha;
    sha.Update(data.data(), static_cast<int>(data.size()));
    auto const& sha_res = sha.GetResult();
    int num_check_sum = num_bits / 32;
    uint8_t check_sum = sha_res[0] & (Bits::MakeMask(static_cast<uint8_t>(num_check_sum)));
    data.push_back(check_sum);
    int total_bits = num_bits + num_check_sum;
    if (total_bits % 11 != 0) {
        throw std::runtime_error("invalid entropy size");
    }
    int num_words = total_bits / 11;
    Bits bits(data, static_cast<uint32_t>(total_bits));
    WordList word_list;
    word_list.reserve(static_cast<std::size_t>(num_words));
    for (int i = 0; i < num_words; ++i) {
        int word_index = bits.FrontBitsToUInt16(11);
        word_list.push_back(langs.at(lang)[static_cast<std::size_t>(word_index)]);
        bits.ShiftToLeft(11);
    }
    return word_list;
}

WordList Mnemonic::GetWordList() const
{
    return GetWordList(lang_);
}

std::vector<uint8_t> const& Mnemonic::GetEntropyData() const
{
    return entropy_;
}

std::string const& Mnemonic::GetLang() const
{
    return lang_;
}

std::vector<uint8_t> Mnemonic::CreateSeed(std::string_view passphrase) const
{
    return CreateSeed(passphrase, lang_);
}

std::vector<uint8_t> Mnemonic::CreateSeed(std::string_view passphrase, std::string_view lang) const
{
    std::string salt = NormalizeString(std::string(u8"mnemonic") + std::string(passphrase));
    int const out_len{512 / 8};
    std::vector<uint8_t> out(out_len);
    std::string words = NormalizeString(GenerateWords(GetWordList(std::string(lang)), GetDelimiterByLang(lang)));
    int res = PKCS5_PBKDF2_HMAC(words.c_str(), static_cast<int>(words.size()),
        reinterpret_cast<uint8_t const*>(salt.c_str()), static_cast<int>(salt.size()),
        2048, EVP_sha512(), out_len, out.data());
    if (1 != res) {
        throw std::runtime_error("failed to run algorithm: PBKDF2");
    }
    return out;
}

} // namespace bip39
