#include "hmac_sha1.h"
#include "sha1.h"
#include <cstring>

// Реализация HMAC-SHA1 по RFC 2104
// Если ключ длиннее 64 байт, он хешируется SHA-1
// Затем ключ дополняется нулями до 64 байт
void hmac_sha1(const uint8_t* key, size_t key_len,
               const uint8_t* data, size_t data_len,
               uint8_t out[20]) {
    uint8_t k[64] = {0};
    
    // Если ключ длиннее 64 байт, хешируем его
    if (key_len > 64) {
        SHA1 s;
        s.update(key, key_len);
        s.final(k);
    } else {
        std::memcpy(k, key, key_len);
    }
    
    // Формируем ipad и opad (константы из RFC 2104)
    uint8_t ipad[64], opad[64];
    for (int i = 0; i < 64; ++i) {
        ipad[i] = k[i] ^ 0x36;  // 0x36 = 00110110
        opad[i] = k[i] ^ 0x5c;  // 0x5c = 01011100
    }
    
    // Внутренний хеш: H(ipad || message)
    uint8_t inner[20];
    SHA1 s1;
    s1.update(ipad, 64);
    s1.update(data, data_len);
    s1.final(inner);
    
    // Внешний хеш: H(opad || inner)
    SHA1 s2;
    s2.update(opad, 64);
    s2.update(inner, 20);
    s2.final(out);
}