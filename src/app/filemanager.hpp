// Менеджер файловых операций: чтение и запись текстовых/бинарных данных.
// Обеспечивает безопасную работу с файлами ключей и подписей.

#pragma once
#include <string>
#include <vector>
#include <cstdint>

class FileManager {
public:
    // Чтение текстового файла в строку
    static std::string read_text(const std::string& path);
    
    // Запись строки в текстовый файл
    static bool write_text(const std::string& path, const std::string& content);
    
    // Чтение бинарного файла в вектор байтов
    static std::vector<uint8_t> read_binary(const std::string& path);
    
    // Запись вектора байтов в бинарный файл
    static bool write_binary(const std::string& path, const std::vector<uint8_t>& data);
};