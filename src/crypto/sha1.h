// Реализация хеш-функции SHA-1 (RFC 3174).
// Используется как основа для HMAC-SHA1 в протоколе TOTP.
// Длина хеша — 160 бит (20 байт).

#pragma once
#include <cstdint>
#include <cstddef>

class SHA1 {
public:
    SHA1();
    
    // Добавление данных для хеширования
    void update(const uint8_t* data, size_t len);
    
    // Завершение хеширования и получение результата (20 байт)
    void final(uint8_t hash[20]);

private:
    uint32_t state_[5];      // Текущее состояние (5 слов по 32 бита)
    uint64_t count_;         // Счётчик обработанных битов
    uint8_t buffer_[64];     // Буфер для неполных блоков
    
    // Обработка одного 512-битного блока
    void transform(const uint8_t block[64]);
};