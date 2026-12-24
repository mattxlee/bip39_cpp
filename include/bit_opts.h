#ifndef BIT_OPTS_HPP
#define BIT_OPTS_HPP

#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <type_traits>

#include <vector>
#include <bitset>

namespace bip39 {

class Bits {
public:
    using ElementType = uint8_t;
    using IntType = uint64_t;
    using Container = std::vector<ElementType>;

    static constexpr int NumElementBits = sizeof(ElementType) * 8;
    static constexpr int NumIntBits = sizeof(IntType) * 8;

    Bits();

    Bits(std::vector<uint8_t> const& from, uint32_t num_bits);

    static ElementType MakeMask(uint8_t num_bits);

    static uint16_t MakeInt16FromTwoBytes(uint8_t b1, uint8_t b2, int total_bits);

    template <typename T>
    static T FirstNBits(int num_bits, T val)
    {
        if (num_bits < 0 || num_bits > static_cast<int>(sizeof(T) * 8)) {
            throw std::runtime_error("number of bits out of range");
        }
        if (num_bits == 0) {
            return 0;
        }
        using U = std::make_unsigned_t<T>;
        int const total_bits = static_cast<int>(sizeof(T) * 8);
        if (num_bits == total_bits) {
            return val;
        }
        int num_padding_bits = total_bits - num_bits;
        U mask = static_cast<U>(~U(0));
        mask <<= num_padding_bits;
        return static_cast<T>((static_cast<U>(val) & mask) >> num_padding_bits);
    }

    uint16_t FrontBitsToUInt16(int num_front_bits) const;

    void ShiftToLeft(int num_bits_to_shift);

    void AddBits(int num_bits, uint16_t val);

    int GetNumBits() const;

    Container const& GetData() const;

private:
    Container container_;
    int num_bits_;
};

template <typename StreamType>
StreamType& operator<<(StreamType& s, Bits const& bits)
{
    for (uint8_t ch : bits.GetData()) {
        std::bitset<8> byte(ch);
        s << byte << " ";
    }
    return s;
}

} // namespace bip39

#endif
