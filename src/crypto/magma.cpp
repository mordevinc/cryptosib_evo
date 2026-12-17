#include "magma.hpp"
#include <cstring>
#include <stdexcept>

// S-блоки алгоритма «Магма» по ГОСТ Р 34.12-2015 (paramSetA).
// Каждый S-блок преобразует 4-битный вход в 4-битный выход.
// Всего 8 S-блоков, применяемых к каждому 32-битному слову.
static const uint8_t S[8][16] = {
    { 9,  6,  3,  2,  8, 11,  1,  7, 10,  4, 14, 15, 12,  0, 13,  5 },
    { 3,  7, 14,  9,  8, 10, 15,  0,  5,  2,  6, 12, 11,  4, 13,  1 },
    {14,  4,  6,  2, 11,  3, 13,  8, 12, 15,  5, 10,  0,  7,  1,  9 },
    {14,  7, 10, 12, 13,  1,  3,  9,  0,  2, 11,  4, 15,  8,  5,  6 },
    {11,  5,  1,  9,  8, 13, 15,  0, 14,  4,  2,  3, 12,  7, 10,  6 },
    { 3, 10, 13, 12,  1,  2,  0, 11,  7,  5,  9,  4,  8, 15, 14,  6 },
    { 1, 13,  2,  9,  7, 10,  6,  0,  8, 12,  4,  5, 15,  3, 11, 14 },
    {11, 10, 15,  5,  0, 12, 14,  8,  6,  9,  3,  1, 13,  4,  7,  2 }
};

// Конструктор: парсит ключ и IV из hex-строк в бинарный формат
Magma::Magma(const std::string& key_hex, const std::string& mode, const std::string& iv_hex)
    : mode_(mode) {
    if (key_hex.size() != 64)
        throw std::invalid_argument("Magma key must be 64 hex chars (32 bytes)");
    hex_to_bytes(key_hex, reinterpret_cast<uint8_t*>(key), 32);

    if (mode_ == "CBC") {
        if (iv_hex.size() != 16)
            throw std::invalid_argument("Magma CBC IV must be 16 hex chars (8 bytes)");
        hex_to_bytes(iv_hex, reinterpret_cast<uint8_t*>(&iv_), 8);
    }
}

// Циклический сдвиг 32-битного слова влево на n бит
static inline uint32_t rotl32(uint32_t x, int n) {
    return (x << n) | (x >> (32 - n));
}

// Раундовая функция f: сложение с ключом, замена через S-блоки, циклический сдвиг на 11 бит
static uint32_t f(uint32_t x, const uint32_t key[8], int round) {
    uint32_t k = key[round % 8];
    uint32_t sum = (x + k) & 0xFFFFFFFF;
    uint32_t out = 0;
    // Применяем 8 S-блоков к каждому 4-битному полубайту
    for (int i = 0; i < 8; ++i) {
        uint8_t nibble = (sum >> (4 * i)) & 0xF;
        out |= (S[i][nibble] << (4 * i));
    }
    return rotl32(out, 11);
}

// Шифрование одного блока (64 бита) сетью Фейстеля из 32 раундов
void Magma::encrypt_block(const uint8_t in[8], uint8_t out[8]) {
    // Разбиваем блок на две половины n1 и n2 (младшие и старшие 32 бита)
    uint32_t n1 = (in[0] | (in[1] << 8) | (in[2] << 16) | (in[3] << 24));
    uint32_t n2 = (in[4] | (in[5] << 8) | (in[6] << 16) | (in[7] << 24));

    // 32 раунда сети Фейстеля
    for (int round = 0; round < 32; ++round) {
        uint32_t tmp = n1;
        n1 = n2 ^ f(n1, key, round);
        n2 = tmp;
    }
    // Финальная перестановка: меняем n1 и n2 местами при записи
    out[0] = n2 & 0xFF; out[1] = (n2 >> 8) & 0xFF;
    out[2] = (n2 >> 16) & 0xFF; out[3] = (n2 >> 24) & 0xFF;
    out[4] = n1 & 0xFF; out[5] = (n1 >> 8) & 0xFF;
    out[6] = (n1 >> 16) & 0xFF; out[7] = (n1 >> 24) & 0xFF;
}

// Расшифрование одного блока: те же 32 раунда, но ключи в обратном порядке
void Magma::decrypt_block(const uint8_t in[8], uint8_t out[8]) {
    uint32_t n1 = (in[0] | (in[1] << 8) | (in[2] << 16) | (in[3] << 24));
    uint32_t n2 = (in[4] | (in[5] << 8) | (in[6] << 16) | (in[7] << 24));

    for (int round = 31; round >= 0; --round) {
        uint32_t tmp = n1;
        n1 = n2 ^ f(n1, key, round);
        n2 = tmp;
    }
    out[0] = n2 & 0xFF; out[1] = (n2 >> 8) & 0xFF;
    out[2] = (n2 >> 16) & 0xFF; out[3] = (n2 >> 24) & 0xFF;
    out[4] = n1 & 0xFF; out[5] = (n1 >> 8) & 0xFF;
    out[6] = (n1 >> 16) & 0xFF; out[7] = (n1 >> 24) & 0xFF;
}

// Шифрование данных произвольной длины в режиме CBC с PKCS#7 паддингом.
// PKCS#7 добавляет N байт со значением N, где N = 8 - (len % 8).
// Если длина кратна 8, добавляется полный блок из 8 байт 0x08 —
// это необходимо, чтобы при расшифровании однозначно определить размер паддинга.
std::vector<uint8_t> Magma::encrypt(const std::vector<uint8_t>& data) {
    size_t pad = 8 - (data.size() % 8);
    std::vector<uint8_t> buf = data;
    buf.resize(data.size() + pad, static_cast<uint8_t>(pad));

    std::vector<uint8_t> out(buf.size());
    uint64_t chain = iv_;  // Цепочка блоков для CBC (для первого блока — IV)

    for (size_t i = 0; i < buf.size(); i += 8) {
        uint8_t block[8];
        std::memcpy(block, buf.data() + i, 8);

        if (mode_ == "CBC") {
            // XOR текущего открытого блока с предыдущим шифротекстом (или IV)
            uint64_t b = 0;
            for (int j = 0; j < 8; ++j) b |= (uint64_t)block[j] << (8 * j);
            b ^= chain;
            for (int j = 0; j < 8; ++j) block[j] = (b >> (8 * j)) & 0xFF;
        }

        encrypt_block(block, out.data() + i);

        if (mode_ == "CBC") {
            // Сохраняем зашифрованный блок для следующей итерации CBC-цепочки
            chain = 0;
            for (int j = 0; j < 8; ++j) chain |= (uint64_t)out[i + j] << (8 * j);
        }
    }
    return out;
}

// Расшифрование данных в режиме CBC со снятием PKCS#7 паддинга.
// Проверяет корректность паддинга: последний байт задаёт его длину,
// и все байты паддинга должны быть равны этому значению.
std::vector<uint8_t> Magma::decrypt(const std::vector<uint8_t>& data) {
    if (data.empty() || data.size() % 8 != 0)
        throw std::invalid_argument("Magma ciphertext length must be positive multiple of 8");

    std::vector<uint8_t> out(data.size());
    uint64_t chain = iv_;

    for (size_t i = 0; i < data.size(); i += 8) {
        uint8_t block[8];
        decrypt_block(data.data() + i, block);

        if (mode_ == "CBC") {
            // XOR расшифрованного блока с предыдущим шифротекстом
            uint64_t b = 0;
            for (int j = 0; j < 8; ++j) b |= (uint64_t)block[j] << (8 * j);
            b ^= chain;
            for (int j = 0; j < 8; ++j) block[j] = (b >> (8 * j)) & 0xFF;
            // Сохраняем текущий шифротекст для следующей итерации
            chain = 0;
            for (int j = 0; j < 8; ++j) chain |= (uint64_t)data[i + j] << (8 * j);
        }

        std::memcpy(out.data() + i, block, 8);
    }

    // Снятие PKCS#7 паддинга
    uint8_t pad = out.back();
    if (pad < 1 || pad > 8)
        throw std::invalid_argument("Invalid PKCS#7 padding: pad value out of range");
    // Проверяем, что все pad байт в хвосте равны pad
    for (size_t i = out.size() - pad; i < out.size(); ++i) {
        if (out[i] != pad)
            throw std::invalid_argument("Invalid PKCS#7 padding: inconsistent bytes");
    }
    out.resize(out.size() - pad);
    return out;
}

// Преобразование hex-строки в массив байтов
void Magma::hex_to_bytes(const std::string& hex, uint8_t* out, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        auto hexval = [](char c) -> uint8_t {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            if (c >= 'A' && c <= 'F') return c - 'A' + 10;
            throw std::invalid_argument("Invalid hex character");
        };
        out[i] = (hexval(hex[2 * i]) << 4) | hexval(hex[2 * i + 1]);
    }
}