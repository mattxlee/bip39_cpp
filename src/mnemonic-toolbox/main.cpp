#include <cstddef>
#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include <cxxopts.hpp>

#include "langs.h"
#include "random.h"
#include "toolbox.h"
#include "mnemonic.h"

namespace {

std::vector<std::string> ParseMnemonicWords(std::string_view input)
{
    // Accept ASCII whitespace as well as the Japanese ideographic space.
    std::string normalized;
    normalized.reserve(input.size());
    for (std::size_t i = 0; i < input.size();) {
        if (input.compare(i, 3, "\xe3\x80\x80") == 0) {
            normalized.push_back(' ');
            i += 3;
        } else {
            normalized.push_back(input[i]);
            ++i;
        }
    }
    std::vector<std::string> words;
    std::istringstream iss(normalized);
    std::string word;
    while (iss >> word) {
        words.push_back(std::move(word));
    }
    return words;
}

std::string ReadStdin()
{
    std::ostringstream oss;
    oss << std::cin.rdbuf();
    return oss.str();
}

void PrintMnemonic(bip39::Mnemonic const& mnemonic, std::string const& lang,
    bool print_entropy, bool print_seed, std::string const& passphrase)
{
    auto word_list = mnemonic.GetWordList(lang);
    std::string mnemonic_sentences = bip39::GenerateWords(word_list, bip39::GetDelimiterByLang(lang));
    std::string entropy_hex;
    if (print_entropy) {
        entropy_hex = bip39::ToHex(mnemonic.GetEntropyData());
    }
    std::string seed_hex;
    if (print_seed) {
        seed_hex = bip39::ToHex(mnemonic.CreateSeed(passphrase, lang));
    }
    std::cout << "mnemonic (" << lang << "): " << mnemonic_sentences << std::endl;
    if (print_entropy) {
        std::cout << "entropy: " << entropy_hex << std::endl;
    }
    if (print_seed) {
        std::cout << "seed: " << seed_hex << std::endl;
    }
}

int Run_GenNewMnemonic(int num_sentences, std::string const& lang,
    bool print_entropy, bool print_seed, std::string const& passphrase)
{
    if (!bip39::Mnemonic::IsValidNumMnemonicSentences(num_sentences)) {
        throw std::runtime_error("invalid number of mnemonic sentences");
    }
    // generate entropy
    int bits_ent = bip39::Mnemonic::GetEntBitsByNumMnemonicSentences(num_sentences);
    int num_bytes = bits_ent / 8;
    bip39::RandomBytes rnd(num_bytes);
    auto ent = rnd.Random();
    // create mnemonic
    bip39::Mnemonic mnemonic(std::move(ent), lang);
    PrintMnemonic(mnemonic, lang, print_entropy, print_seed, passphrase);
    return 0;
}

int Run_FromEntropy(std::string const& entropy_hex, std::string const& lang,
    bool print_seed, std::string const& passphrase)
{
    auto entropy = bip39::ParseHex(entropy_hex);
    bip39::Mnemonic mnemonic(std::move(entropy), lang);
    PrintMnemonic(mnemonic, lang, true, print_seed, passphrase);
    return 0;
}

int Run_FromMnemonic(std::string const& words_arg, std::string const& lang,
    bool print_seed, std::string const& passphrase)
{
    std::string input = (words_arg == "-") ? ReadStdin() : words_arg;
    auto words = ParseMnemonicWords(input);
    bip39::Mnemonic mnemonic(words, lang);
    PrintMnemonic(mnemonic, lang, true, print_seed, passphrase);
    return 0;
}

} // namespace

int main(int argc, char *argv[])
{
    std::stringstream ss_lang;
    auto lang_list = bip39::utils::GetLangList();
    ss_lang << *std::cbegin(lang_list);
    for (auto i = std::cbegin(lang_list) + 1; i != std::cend(lang_list); ++i) {
        ss_lang << ", " << *i;
    }
    cxxopts::Options opts("Mnemonic tool", "A tool to generate and convert mnemonic passphrases");
    opts.add_options()
        ("h,help", "Show help")
        ("n,num", "The number of the new mnemonic sentences, valid numbers: (12, 15, 18, 21, 24)", cxxopts::value<int>()->default_value("24"))
        ("l,lang", std::string("The language name of the mnemonic, available languages: ") + ss_lang.str(), cxxopts::value<std::string>()->default_value("english"))
        ("e,from-entropy", "Create a mnemonic from the given entropy in hex instead of random bytes", cxxopts::value<std::string>())
        ("m,from-mnemonic", "Validate an existing mnemonic and print its entropy; use '-' to read from stdin", cxxopts::value<std::string>())
        ("entropy", "Print the entropy in hex (always printed with --from-entropy/--from-mnemonic)")
        ("p,passphrase", "Passphrase used with --seed (note: visible in shell history and process list)", cxxopts::value<std::string>()->default_value(""))
        ("seed", "Print the BIP39 seed in hex")
        ;
    try {
        auto result = opts.parse(argc, argv);
        if (result.count("help") > 0) {
            std::cout << opts.help() << std::endl;
            return 0;
        }
        bool has_from_entropy = result.count("from-entropy") > 0;
        bool has_from_mnemonic = result.count("from-mnemonic") > 0;
        if (has_from_entropy && has_from_mnemonic) {
            throw std::runtime_error("--from-entropy and --from-mnemonic cannot be used together");
        }
        if ((has_from_entropy || has_from_mnemonic) && result.count("num") > 0) {
            throw std::runtime_error("--num cannot be used with --from-entropy or --from-mnemonic");
        }
        bool print_seed = result.count("seed") > 0;
        if (result.count("passphrase") > 0 && !print_seed) {
            throw std::runtime_error("--passphrase requires --seed");
        }
        bool print_entropy = result.count("entropy") > 0;
        auto lang = result["lang"].as<std::string>();
        auto passphrase = result["passphrase"].as<std::string>();
        if (has_from_entropy) {
            return Run_FromEntropy(result["from-entropy"].as<std::string>(), lang, print_seed, passphrase);
        }
        if (has_from_mnemonic) {
            return Run_FromMnemonic(result["from-mnemonic"].as<std::string>(), lang, print_seed, passphrase);
        }
        return Run_GenNewMnemonic(result["num"].as<int>(), lang, print_entropy, print_seed, passphrase);
    } catch (std::exception& e) {
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
