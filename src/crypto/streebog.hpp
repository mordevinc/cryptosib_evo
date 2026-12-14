// Обёртка над библиотекой Botan для хеш-функции Стрибог (ГОСТ Р 34.11-2012).
// Поддерживает две длины дайджеста: 256 и 512 бит.
// Используется промышленная реализация из Botan для гарантии соответствия RFC 6986.

#pragma once
#include <botan/hash.h>
#include <botan/hex.h>
#include <memory>
#include <vector>
#include <string>

class Streebog {
public:
    // Длина выходного дайджеста: 256 бит (32 байта) или 512 бит (64 байта)
    enum class Bits { B256 = 256, B512 = 512 };

    // Конструктор: по умолчанию используется 256-битный хеш
    explicit Streebog(Bits bits = Bits::B256) : bits_(bits) {}

    // Вычисление хеша от произвольных данных.
    // Возвращает результат в виде вектора байтов (32 или 64 байта).
    std::vector<uint8_t> hash(const std::vector<uint8_t>& data) {
        const char* name = (bits_ == Bits::B256) ? "Streebog-256" : "Streebog-512";
        auto h = Botan::HashFunction::create(name);
        h->update(data.data(), data.size());
        return h->final_stdvec();
    }

    // Вычисление хеша с возвратом результата в виде hex-строки.
    // Удобно для отображения в интерфейсе и сохранения в файлы.
    std::string hash_hex(const std::vector<uint8_t>& data) {
        return Botan::hex_encode(hash(data));
    }

private:
    Bits bits_;  // Выбранная длина дайджеста
};