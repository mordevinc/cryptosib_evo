#include "KeyManager.hpp"
#include "CryptoManager.hpp"

// Генерация ключа Магмы через CryptoManager
std::string KeyManager::generate_magma_key_hex() {
    return CryptoManager::generate_magma_key();
}

// Генерация IV через CryptoManager
std::string KeyManager::generate_magma_iv_hex() {
    return CryptoManager::generate_magma_iv();
}

// Генерация пары ключей ЭЦП ГОСТ (PEM-строки)
KeyPair KeyManager::generate_gost_keypair() {
    auto pair = CryptoManager::generate_gost_keypair_pem();
    return KeyPair{ pair.first, pair.second };
}