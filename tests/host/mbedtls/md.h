#pragma once
#include <openssl/hmac.h>
#define MBEDTLS_MD_SHA1 1
inline auto mbedtls_md_info_from_type(int) { return EVP_sha1(); }
inline int mbedtls_md_hmac(const EVP_MD* md, const uint8_t* key, size_t keyLen,
                          const uint8_t* data, size_t len, uint8_t* digest) {
    return HMAC(md, key, keyLen, data, len, digest, nullptr) ? 0 : -1;
}
