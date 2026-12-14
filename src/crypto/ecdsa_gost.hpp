#pragma once
#include <vector>
#include <string>

class ECDSAGost {
public:
    // Генерация пары ключей (упрощённо — заглушка)
    static void generate_keypair(std::string& priv_hex, std::string& pub_hex);

    // Подпись хеша (32 байта)
    static std::vector<uint8_t> sign(const std::string& priv_hex,
                                     const std::vector<uint8_t>& hash);

    // Проверка подписи
    static bool verify(const std::string& pub_hex,
                       const std::vector<uint8_t>& hash,
                       const std::vector<uint8_t>& sig);
};