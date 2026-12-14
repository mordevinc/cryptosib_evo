// Класс Magma реализует блочный шифр «Магма» по ГОСТ Р 34.12-2015.
// Длина блока — 64 бита, длина ключа — 256 бит.
// Используется сеть Фейстеля из 32 раундов с S-блоками paramSetA.
// Режим CBC реализован для шифрования файлов произвольной длины.

#pragma once
#include <cstdint>
#include <vector>
#include <string>

class Magma {
public:
    // Конструктор принимает ключ в hex (64 символа), режим и IV в hex (16 символов).
    // Для режима CBC IV обязателен.
    Magma(const std::string& key_hex, const std::string& mode = "CBC",
          const std::string& iv_hex = "");

    // Шифрование и расшифрование данных произвольной длины.
    // При шифровании данные дополняются нулями до кратности 8 байтам.
    std::vector<uint8_t> encrypt(const std::vector<uint8_t>& data);
    std::vector<uint8_t> decrypt(const std::vector<uint8_t>& data);

private:
    uint32_t key[8]{};          // Раундовые ключи (8 слов по 32 бита)
    std::string mode_;          // Режим шифрования ("CBC")
    uint64_t iv_{};             // Вектор инициализации (64 бита)

    // Шифрование/дешифрование одного блока (64 бита = 8 байт)
    void encrypt_block(const uint8_t in[8], uint8_t out[8]);
    void decrypt_block(const uint8_t in[8], uint8_t out[8]);
    
    // Преобразование hex-строки в массив байтов
    static void hex_to_bytes(const std::string& hex, uint8_t* out, size_t len);
};