#include "toolbox.h"

#include <cctype>
#include <cstddef>
#include <stdexcept>

#include <fstream>
#include <sstream>

namespace bip39 {

uint8_t CharToInt(char ch)
{
    if (ch >= '0' && ch <= '9') {
        return static_cast<uint8_t>(ch - '0');
    } else if (ch >= 'a' && ch <= 'f') {
        return static_cast<uint8_t>(ch - 'a' + 0x0a);
    }
    throw std::runtime_error("invalid hex char");
}

std::vector<uint8_t> ParseHex(std::string_view hex)
{
    if (hex.size() % 2 != 0) {
        throw std::runtime_error("invalid length of the incoming hex string");
    }
    std::vector<uint8_t> res;
    res.reserve(hex.size() / 2);
    std::string str{hex};
    uint8_t val{0};
    bool paired{false};
    for (auto& ch : str) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
        val = static_cast<uint8_t>(val + CharToInt(ch));
        if (paired) {
            res.push_back(val);
            val = 0;
            paired = false;
        } else {
            val = static_cast<uint8_t>(val << 4);
            paired = true;
        }
    }
    return res;
}

std::string ToHex(std::vector<uint8_t> const& data)
{
    static char const digits[] = "0123456789abcdef";
    std::string res;
    res.reserve(data.size() * 2);
    for (uint8_t byte : data) {
        res.push_back(digits[(byte >> 4) & 0x0f]);
        res.push_back(digits[byte & 0x0f]);
    }
    return res;
}

std::vector<std::string> ParseWords(std::string_view words, std::string_view delimiter)
{
    if (delimiter.empty()) {
        throw std::runtime_error("delimiter cannot be empty");
    }
    std::vector<std::string> res;
    std::size_t p{0};
    std::size_t f = words.find(delimiter);
    while (f != std::string_view::npos) {
        res.emplace_back(words.substr(p, f - p));
        p = f + delimiter.size();
        f = words.find(delimiter, p);
    }
    res.emplace_back(words.substr(p));
    return res;
}

std::string GenerateWords(std::vector<std::string> const& word_list, std::string_view delimiter)
{
    std::stringstream ss;
    bool first{true};
    for (auto const& word : word_list) {
        if (first) {
            ss << word;
            first = false;
        } else {
            ss << delimiter << word;
        }
    }
    return ss.str();
}

std::string GetDelimiterByLang(std::string_view lang)
{
    return (lang == "japanese") ? u8"\u3000" : u8"\u0020";
}

} // namespace bip39
