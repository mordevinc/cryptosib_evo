#include "CryptoManager.hpp"
#include "../crypto/magma.hpp"
#include "../crypto/streebog.hpp"
#include "../crypto/hmac_sha1.h"

#include <sstream>
#include <iomanip>
#include <vector>
#include <cstdio>
#include <random>
#include <fstream>
#include <stdexcept>

// Botan для ЭЦП ГОСТ Р 34.10-2012
#include <botan/gost_3410.h>
#include <botan/pk_algs.h>
#include <botan/pubkey.h>
#include <botan/auto_rng.h>
#include <botan/hex.h>
#include <botan/pkcs8.h>
#include <botan/x509_key.h>
#include <botan/data_src.h>
#include <botan/pem.h>

// Шифрование файла алгоритмом Магма (режим CBC)
std::vector<uint8_t> CryptoManager::encrypt_file(
    const std::vector<uint8_t>& data,
    const std::string& key_hex, const std::string& iv_hex) {
    Magma magma(key_hex, "CBC", iv_hex);
    return magma.encrypt(data);
}

// Расшифрование файла (CBC)
std::vector<uint8_t> CryptoManager::decrypt_file(
    const std::vector<uint8_t>& data,
    const std::string& key_hex, const std::string& iv_hex) {
    Magma magma(key_hex, "CBC", iv_hex);
    return magma.decrypt(data);
}

// Хеш-функция Стрибог-256 (обёртка над Botan)
std::string CryptoManager::hash_file(const std::vector<uint8_t>& data) {
    Streebog st(Streebog::Bits::B256);
    return st.hash_hex(data);
}

// Генерация TOTP-кода по RFC 6238.
// secret_hex — общий секрет в виде hex-строки (20 байт = 40 hex).
// unix_time — текущее время в секундах с эпохи Unix.
// step — длина шага в секундах (по умолчанию 30).
std::string CryptoManager::totp_code(const std::string& secret_hex,
                                     uint64_t unix_time, int step) {
    // Парсим hex-строку в байты
    std::vector<uint8_t> key;
    key.reserve(secret_hex.size() / 2);
    auto hv = [](char c) -> uint8_t {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return 0;
    };
    for (size_t i = 0; i + 1 < secret_hex.size(); i += 2)
        key.push_back((hv(secret_hex[i]) << 4) | hv(secret_hex[i + 1]));

    // Счётчик TOTP = floor(unix_time / step)
    uint64_t t = unix_time / (uint64_t)step;
    // Представляем счётчик как 8 байт в big-endian
    uint8_t msg[8];
    for (int i = 0; i < 8; ++i)
        msg[i] = (uint8_t)((t >> (56 - 8 * i)) & 0xFF);

    // HMAC-SHA1 от счётчика с секретным ключом
    uint8_t mac[20];
    hmac_sha1(key.data(), key.size(), msg, 8, mac);

    // Динамическое усечение (RFC 4226, раздел 5.3)
    int offset = mac[19] & 0x0F;
    uint32_t binary = ((uint32_t)(mac[offset] & 0x7F) << 24)
                    | ((uint32_t)mac[offset + 1] << 16)
                    | ((uint32_t)mac[offset + 2] << 8)
                    |  (uint32_t)mac[offset + 3];
    // 6-значный код
    uint32_t code = binary % 1000000;

    char buf[8];
    std::snprintf(buf, sizeof(buf), "%06u", code);
    return std::string(buf);
}

// Генерация случайного 256-битного ключа Магмы
std::string CryptoManager::generate_magma_key() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);
    std::stringstream ss;
    for (int i = 0; i < 32; ++i)
        ss << std::hex << std::setw(2) << std::setfill('0') << dis(gen);
    return ss.str();
}

// Генерация случайного 64-битного IV
std::string CryptoManager::generate_magma_iv() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 255);
    std::stringstream ss;
    for (int i = 0; i < 8; ++i)
        ss << std::hex << std::setw(2) << std::setfill('0') << dis(gen);
    return ss.str();
}

// Генерация пары ключей ГОСТ Р 34.10-2012 (256 бит) с сохранением в PEM-файлы
bool CryptoManager::generate_gost_keypair(const std::string& priv_pem_path,
                                          const std::string& pub_pem_path) {
    try {
        Botan::AutoSeeded_RNG rng;
        // Создаём приватный ключ на кривой id-tc26-gost-3410-2012-256
        auto priv = Botan::create_private_key("GOST-34.10-2012-256", rng);
        auto pub  = dynamic_cast<const Botan::Public_Key*>(priv.get());
        if (!pub) throw std::runtime_error("failed to get public key");

        // Приватный ключ в формате PKCS#8 (PEM)
        std::ofstream priv_out(priv_pem_path, std::ios::binary);
        if (!priv_out) throw std::runtime_error("cannot open private key file");
        priv_out << Botan::PKCS8::PEM_encode(*priv);
        priv_out.close();

        // Публичный ключ в формате SPKI (PEM)
        std::ofstream pub_out(pub_pem_path, std::ios::binary);
        if (!pub_out) throw std::runtime_error("cannot open public key file");
        pub_out << Botan::X509::PEM_encode(*pub);
        pub_out.close();

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

// Подписание файла приватным ключом из PEM-файла.
// Возвращает hex-строку подписи (пустую при ошибке).
std::string CryptoManager::sign_gost(const std::vector<uint8_t>& data,
                                     const std::string& priv_pem_path) {
    try {
        Botan::AutoSeeded_RNG rng;
        Botan::DataSource_Stream ds(priv_pem_path);
        auto priv = Botan::PKCS8::load_key(ds, rng);

        // Схема подписи: ГОСТ 34.10-2012 + хеш Стрибог-256
        Botan::PK_Signer signer(*priv, rng, "EMSA1(Streebog-256)");
        signer.update(data.data(), data.size());
        auto sig = signer.signature(rng);

        return Botan::hex_encode(sig);
    } catch (const std::exception&) {
        return "";
    }
}

// Проверка подписи публичным ключом из PEM-файла
bool CryptoManager::verify_gost(const std::vector<uint8_t>& data,
                                const std::string& signature_hex,
                                const std::string& pub_pem_path) {
    try {
        Botan::AutoSeeded_RNG rng;
        Botan::DataSource_Stream ds(pub_pem_path);
        auto pub = Botan::X509::load_key(ds);

        auto sig = Botan::hex_decode(signature_hex);

        Botan::PK_Verifier verifier(*pub, "EMSA1(Streebog-256)");
        verifier.update(data.data(), data.size());
        return verifier.check_signature(sig);
    } catch (const std::exception&) {
        return false;
    }
}

// Генерация пары ключей ГОСТ с возвратом PEM-строк (без записи на диск)
std::pair<std::string, std::string>
CryptoManager::generate_gost_keypair_pem() {
    Botan::AutoSeeded_RNG rng;
    auto priv = Botan::create_private_key("GOST-34.10-2012-256", rng);
    auto pub  = dynamic_cast<const Botan::Public_Key*>(priv.get());
    if (!pub) throw std::runtime_error("cannot get public key");

    return { Botan::PKCS8::PEM_encode(*priv),
             Botan::X509::PEM_encode(*pub) };
}

// Подписание данных PEM-строкой приватного ключа
std::string CryptoManager::sign_gost_pem(const std::vector<uint8_t>& data,
                                         const std::string& priv_pem) {
    try {
        Botan::AutoSeeded_RNG rng;
        Botan::DataSource_Memory ds(priv_pem);
        auto priv = Botan::PKCS8::load_key(ds, rng);

        Botan::PK_Signer signer(*priv, rng, "EMSA1(Streebog-256)");
        signer.update(data.data(), data.size());
        return Botan::hex_encode(signer.signature(rng));
    } catch (...) { return ""; }
}

// Проверка подписи PEM-строкой публичного ключа
bool CryptoManager::verify_gost_pem(const std::vector<uint8_t>& data,
                                    const std::string& sig_hex,
                                    const std::string& pub_pem) {
    try {
        Botan::DataSource_Memory ds(pub_pem);
        auto pub = Botan::X509::load_key(ds);
        auto sig = Botan::hex_decode(sig_hex);

        Botan::PK_Verifier v(*pub, "EMSA1(Streebog-256)");
        v.update(data.data(), data.size());
        return v.check_signature(sig);
    } catch (...) { return false; }
}