#include "FileManager.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

// Чтение текстового файла
std::string FileManager::read_text(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// Запись текста в файл
bool FileManager::write_text(const std::string& path, const std::string& content) {
    std::ofstream file(path);
    if (!file.is_open()) return false;
    file << content;
    return true;
}

// Чтение бинарного файла
std::vector<uint8_t> FileManager::read_binary(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open())
        throw std::runtime_error("Cannot open file: " + path);
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<uint8_t> buffer(size);
    if (!file.read(reinterpret_cast<char*>(buffer.data()), size))
        throw std::runtime_error("Cannot read file: " + path);
    
    return buffer;
}

// Запись бинарных данных в файл
bool FileManager::write_binary(const std::string& path, const std::vector<uint8_t>& data) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    return true;
}