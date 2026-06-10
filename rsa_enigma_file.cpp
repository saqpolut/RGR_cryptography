#include "rsa_enigma_file.h"
#include <fstream>
#include <stdexcept>
#include <filesystem>

namespace file {

std::vector<uint8_t> read_binary_file(const std::string& file_path) {
    std::ifstream file(file_path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) throw std::runtime_error("Cannot open file: " + file_path);
    
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<uint8_t> buffer(size);
    if (!file.read(reinterpret_cast<char*>(buffer.data()), size)) {
        throw std::runtime_error("Cannot read file: " + file_path);
    }
    return buffer;
}

void write_binary_file(const std::string& file_path, const std::vector<uint8_t>& data) {
    std::filesystem::path path(file_path);
    if (path.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(path.parent_path(), ec);
    }
    
    std::ofstream file(file_path, std::ios::binary);
    if (!file.is_open()) throw std::runtime_error("Cannot create file: " + file_path);
    
    file.write(reinterpret_cast<const char*>(data.data()), data.size());
    if (!file.good()) throw std::runtime_error("Cannot write to file: " + file_path);
}

}