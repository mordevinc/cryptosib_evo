#include "sha1.h"
#include <cstring>

// Макросы для циклического сдвига и базовых операций SHA-1
#define ROTL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

// Функции раунда SHA-1 (разные для разных диапазонов раундов)
#define F0(b, c, d) (((b) & (c)) | ((~(b)) & (d)))
#define F1(b, c, d) ((b) ^ (c) ^ (d))
#define F2(b, c, d) (((b) & (c)) | ((b) & (d)) | ((c) & (d)))
#define F3(b, c, d) ((b) ^ (c) ^ (d))

// Инициализация начальных значений состояния (по стандарту SHA-1)
SHA1::SHA1() {
    state_[0] = 0x67452301;
    state_[1] = 0xEFCDAB89;
    state_[2] = 0x98BADCFE;
    state_[3] = 0x10325476;
    state_[4] = 0xC3D2E1F0;
    count_ = 0;
}

// Обработка одного 512-битного блока (64 байта)
// Выполняется 80 раундов с расширением сообщения до 80 слов
void SHA1::transform(const uint8_t block[64]) {
    uint32_t w[80];
    
    // Расширение сообщения: первые 16 слов — из блока
    for (int i = 0; i < 16; ++i) {
        w[i] = (block[i * 4] << 24) | (block[i * 4 + 1] << 16) |
               (block[i * 4 + 2] << 8) | block[i * 4 + 3];
    }
    
    // Остальные 64 слова вычисляются через XOR и сдвиги
    for (int i = 16; i < 80; ++i) {
        w[i] = ROTL(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
    
    uint32_t a = state_[0];
    uint32_t b = state_[1];
    uint32_t c = state_[2];
    uint32_t d = state_[3];
    uint32_t e = state_[4];
    
    // 80 раундов с разными функциями и константами
    for (int i = 0; i < 80; ++i) {
        uint32_t f, k;
        if (i < 20) {
            f = F0(b, c, d);
            k = 0x5A827999;
        } else if (i < 40) {
            f = F1(b, c, d);
            k = 0x6ED9EBA1;
        } else if (i < 60) {
            f = F2(b, c, d);
            k = 0x8F1BBCDC;
        } else {
            f = F3(b, c, d);
            k = 0xCA62C1D6;
        }
        
        uint32_t temp = ROTL(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = ROTL(b, 30);
        b = a;
        a = temp;
    }
    
    // Обновляем состояние
    state_[0] += a;
    state_[1] += b;
    state_[2] += c;
    state_[3] += d;
    state_[4] += e;
}

// Добавление данных для хеширования
// Данные накапливаются в буфере, при заполнении блока (64 байта) вызывается transform
void SHA1::update(const uint8_t* data, size_t len) {
    size_t index = count_ / 8 % 64;
    count_ += len * 8;
    
    size_t i = 0;
    
    // Если в буфере есть неполный блок, дополняем его
    if (index) {
        size_t part_len = 64 - index;
        if (len >= part_len) {
            std::memcpy(buffer_ + index, data, part_len);
            transform(buffer_);
            i = part_len;
        } else {
            std::memcpy(buffer_ + index, data, len);
            return;
        }
    }
    
    // Обрабатываем полные блоки по 64 байта
    for (; i + 64 <= len; i += 64) {
        transform(data + i);
    }
    
    // Сохраняем остаток в буфер
    if (i < len) {
        std::memcpy(buffer_, data + i, len - i);
    }
}

// Завершение хеширования с дополнением по стандарту SHA-1
// Добавляется бит 1, затем нули, затем длина сообщения в битах (64 бита)
void SHA1::final(uint8_t hash[20]) {
    uint8_t finalcount[8];
    for (int i = 0; i < 8; ++i) {
        finalcount[i] = (uint8_t)((count_ >> ((7 - i) * 8)) & 0xFF);
    }
    
    // Добавляем бит 1 (0x80)
    uint8_t c = 0x80;
    update(&c, 1);
    
    // Дополняем нулями до 56 байт (чтобы осталось место для длины)
    while ((count_ % 512) != 448) {
        c = 0;
        update(&c, 1);
    }
    
    // Добавляем длину сообщения в битах
    update(finalcount, 8);
    
    // Записываем результат в big-endian
    for (int i = 0; i < 5; ++i) {
        hash[i * 4] = (state_[i] >> 24) & 0xFF;
        hash[i * 4 + 1] = (state_[i] >> 16) & 0xFF;
        hash[i * 4 + 2] = (state_[i] >> 8) & 0xFF;
        hash[i * 4 + 3] = state_[i] & 0xFF;
    }
}