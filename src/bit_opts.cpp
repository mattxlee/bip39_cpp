#include "bit_opts.h"

#include <stdexcept>

namespace bip39 {

Bits::Bits()
    : num_bits_(0)
{
}

Bits::Bits(std::vector<uint8_t> const& from, uint32_t num_bits)
    : num_bits_(0)
{
    if (num_bits > from.size() * NumElementBits) {
        throw std::runtime_error("number of bits exceeds the data size");
    }
    num_bits_ = static_cast<int>(num_bits);
    std::size_t num_bytes = (static_cast<std::size_t>(num_bits) + NumElementBits - 1) / NumElementBits;
    container_.assign(std::cbegin(from), std::cbegin(from) + num_bytes);
    int extra_bits = num_bits_ % NumElementBits;
    if (extra_bits != 0) {
        container_.back() &= MakeMask(static_cast<uint8_t>(extra_bits));
    }
}

Bits::ElementType Bits::MakeMask(uint8_t num_bits)
{
    if (num_bits == 0) {
        return 0;
    }
    if (num_bits > 8) {
        throw std::runtime_error("number of bits out of element range");
    }
    return static_cast<ElementType>(0xffu << (8 - num_bits));
}

uint16_t Bits::MakeInt16FromTwoBytes(uint8_t b1, uint8_t b2, int total_bits)
{
    if (total_bits < 0 || total_bits > 16) {
        throw std::runtime_error("out of number of bits range");
    }
    if (total_bits == 0) {
        return 0;
    }
    if (total_bits <= 8) {
        return static_cast<uint16_t>(b2 & ((1u << total_bits) - 1u));
    }
    int num_low_bits = total_bits - 8;
    uint16_t res = static_cast<uint16_t>(static_cast<uint16_t>(b1) << num_low_bits);
    uint16_t low = static_cast<uint16_t>(b2 & ((1u << num_low_bits) - 1u));
    return static_cast<uint16_t>(res | low);
}

uint16_t Bits::FrontBitsToUInt16(int num_front_bits) const
{
    if (num_front_bits < 0 || num_front_bits > 16) {
        throw std::runtime_error("number of bits out of integer range");
    }
    if (num_front_bits > num_bits_ || num_front_bits > static_cast<int>(container_.size()) * NumElementBits) {
        throw std::runtime_error("reach the limits of current data");
    }
    uint16_t res = 0;
    for (int i = 0; i < num_front_bits; ++i) {
        int byte_index = i / NumElementBits;
        int bit_offset = NumElementBits - 1 - (i % NumElementBits);
        uint16_t bit = static_cast<uint16_t>((container_[static_cast<std::size_t>(byte_index)] >> bit_offset) & 1u);
        res = static_cast<uint16_t>((res << 1) | bit);
    }
    return res;
}

void Bits::ShiftToLeft(int num_bits_to_shift)
{
    if (num_bits_to_shift < 0 || num_bits_to_shift > num_bits_) {
        throw std::runtime_error("invalid number of bits to shift");
    }
    int rm_n = (num_bits_to_shift / NumElementBits);
    if (rm_n > 0) {
        container_.erase(std::begin(container_), std::begin(container_) + rm_n);
    }
    int n = num_bits_to_shift % NumElementBits;
    int nn = NumElementBits - n;
    ElementType mask = MakeMask(n);
    for (int i = 0; i < container_.size(); ++i) {
        if (i > 0) {
            ElementType remaining_bits = (container_[i] & mask) >> nn;
            container_[i - 1] += remaining_bits;
        }
        container_[i] <<= n;
    }
    num_bits_ -= num_bits_to_shift;
    int bytes_after_shift = num_bits_ / 8 + ((num_bits_ % 8 > 0) ? 1 : 0);
    while (container_.size() > bytes_after_shift) {
        container_.erase(std::begin(container_) + (container_.size() - 1));
    }
}

void Bits::AddBits(int num_bits, uint16_t val)
{
    if (num_bits < 0 || num_bits > 16) {
        throw std::runtime_error("number of bits out of integer range");
    }
    if (num_bits == 0) {
        return;
    }
    int num_remaining_bits = num_bits;
    val <<= 16 - num_remaining_bits;
    int num_extra_bits = (num_bits_ % NumElementBits == 0) ? 0 : (NumElementBits - num_bits_ % NumElementBits);
    if (num_extra_bits > 0) {
        uint16_t extra_bits = FirstNBits(num_extra_bits, val);
        container_[container_.size() - 1] += extra_bits;
        val <<= num_extra_bits;
        num_remaining_bits -= num_extra_bits;
    }
    if (num_remaining_bits >= 8) {
        uint8_t new_byte = FirstNBits(8, val);
        container_.push_back(new_byte);
        val <<= 8;
        num_remaining_bits -= 8;
    }
    if (num_remaining_bits > 0) {
        uint8_t new_byte = FirstNBits(num_remaining_bits, val) << (8 - num_remaining_bits);
        container_.push_back(new_byte);
    }
    num_bits_ += num_bits;
}

int Bits::GetNumBits() const
{
    return num_bits_;
}

Bits::Container const& Bits::GetData() const
{
    return container_;
}

} // namespace bip39

