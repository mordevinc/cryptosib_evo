// Менеджер ключей: генерация и хранение ключевых данных.
// Отвечает за создание ключей Магмы, IV и пар ключей ЭЦП ГОСТ.

#pragma once
#include <string>
#include <utility>

// Структура для хранения пары ключей ЭЦП
struct KeyPair {
    std::string private_pem;  // Приватный ключ в формате PEM
    std::string public_pem;   // Публичный ключ в формате PEM
};

class KeyManager {
public:
    // Генерация случайного 256-битного ключа Магмы (64 hex-символа)
    static std::string generate_magma_key_hex();
    
    // Генерация случайного 64-битного IV (16 hex-символов)
    static std::string generate_magma_iv_hex();
    
    // Генерация пары ключей ЭЦП ГОСТ Р 34.10-2012 (256 бит)
    static KeyPair generate_gost_keypair();
};