// Центральный класс-координатор криптографических операций.
// Объединяет в себе работу с Магмой, Стрибогом, ЭЦП ГОСТ и TOTP.
// Все методы статические — экземпляр класса не нужен.

#pragma once
#include <vector>
#include <string>
#include <utility>
#include "../crypto/magma.hpp"
#include "../crypto/streebog.hpp"

class CryptoManager {
public:
    // Шифрование/расшифрование файла алгоритмом Магма в режиме CBC
    static std::vector<uint8_t> encrypt_file(const std::vector<uint8_t>& data,
                                             const std::string& key_hex,
                                             const std::string& iv_hex);
    static std::vector<uint8_t> decrypt_file(const std::vector<uint8_t>& data,
                                             const std::string& key_hex,
                                             const std::string& iv_hex);

    // Хеш-функция Стрибог-256, возвращает hex-строку
    static std::string hash_file(const std::vector<uint8_t>& data);

    // Генерация TOTP-кода по RFC 6238 (HMAC-SHA1, шаг 30 сек)
    static std::string totp_code(const std::string& secret_hex,
                                 uint64_t unix_time, int step = 30);

    // Генераторы случайных ключа и IV для Магмы
    static std::string generate_magma_key();
    static std::string generate_magma_iv();

    // ЭЦП ГОСТ Р 34.10-2012 через Botan (работа с файлами PEM)
    static bool generate_gost_keypair(const std::string& priv_pem_path,
                                      const std::string& pub_pem_path);
    static std::string sign_gost(const std::vector<uint8_t>& data,
                                 const std::string& priv_pem_path);
    static bool verify_gost(const std::vector<uint8_t>& data,
                            const std::string& signature_hex,
                            const std::string& pub_pem_path);

    // ЭЦП через PEM-строки (для KeyManager, без записи на диск)
    static std::pair<std::string, std::string> generate_gost_keypair_pem();
    static std::string sign_gost_pem(const std::vector<uint8_t>& data,
                                     const std::string& priv_pem);
    static bool verify_gost_pem(const std::vector<uint8_t>& data,
                                const std::string& signature_hex,
                                const std::string& pub_pem);
};