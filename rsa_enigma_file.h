#ifndef RSA_ENIGMA_FILE_H
#define RSA_ENIGMA_FILE_H

#include <string>
#include <vector>
#include <cstdint>

namespace file {
    std::vector<uint8_t> read_binary_file(const std::string& file_path);
    void write_binary_file(const std::string& file_path, const std::vector<uint8_t>& data);
}

#endif 