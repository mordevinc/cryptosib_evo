// Реализация HMAC-SHA1 (RFC 2104).
// Используется для генерации TOTP-кодов по RFC 6238.
// HMAC = H((K' ⊕ opad) || H((K' ⊕ ipad) || message))

#pragma once
#include <cstdint>
#include <cstddef>

// Вычисление HMAC-SHA1
// key — ключ (произвольной длины)
// data — сообщение
// out — результат (20 байт)
void hmac_sha1(const uint8_t* key, size_t key_len,
               const uint8_t* data, size_t data_len,
               uint8_t out[20]);