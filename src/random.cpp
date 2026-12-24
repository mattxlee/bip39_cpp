#include "random.h"

#include <cstddef>
#include <stdexcept>

#include <openssl/rand.h>

namespace bip39 {

RandomBytes::RandomBytes(int n)
    : n_(n)
{
    if (n <= 0) {
        throw std::runtime_error("invalid number of random bytes");
    }
}

std::vector<uint8_t> RandomBytes::Random()
{
    std::vector<uint8_t> res(static_cast<std::size_t>(n_));
    if (1 != RAND_bytes(res.data(), n_)) {
        throw std::runtime_error("failed to generate random bytes");
    }
    return res;
}

} // namespace bip39
