#include "sha256.h"

#include <cstddef>
#include <stdexcept>
#include <utility>

#include <openssl/evp.h>

namespace bip39 {

SHA256::SHA256()
    : mdctx_(EVP_MD_CTX_new())
{
    if (mdctx_ == nullptr) {
        throw std::runtime_error("create new md context object is failed");
    }
    if (1 != EVP_DigestInit_ex(mdctx_, EVP_sha256(), nullptr)) {
        EVP_MD_CTX_free(mdctx_);
        mdctx_ = nullptr;
        throw std::runtime_error("cannot initialize md context object");
    }
}

SHA256::~SHA256()
{
    if (mdctx_) {
        EVP_MD_CTX_free(mdctx_);
    }
}

void SHA256::Update(void const* data, int n)
{
    if (!res_.empty()) {
        throw std::runtime_error("cannot update data after the digest was calculated");
    }
    if (n < 0) {
        throw std::runtime_error("invalid data size");
    }
    if (1 != EVP_DigestUpdate(mdctx_, data, static_cast<std::size_t>(n))) {
        throw std::runtime_error("cannot update data to md context object");
    }
}

std::vector<uint8_t> const& SHA256::GetResult()
{
    if (res_.empty()) {
        int md_size = EVP_MD_size(EVP_sha256());
        if (md_size <= 0) {
            throw std::runtime_error("invalid digest size");
        }
        std::vector<uint8_t> tmp(static_cast<std::size_t>(md_size));
        unsigned int len = 0;
        if (1 != EVP_DigestFinal_ex(mdctx_, tmp.data(), &len)) {
            throw std::runtime_error("cannot calculate sha256 digest");
        }
        if (len != static_cast<unsigned int>(md_size)) {
            throw std::runtime_error("unexpected sha256 digest size");
        }
        res_ = std::move(tmp);
    }
    return res_;
}

} // namespace bip39
