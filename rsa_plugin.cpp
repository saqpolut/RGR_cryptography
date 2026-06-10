#include "plugin_api.h"
#include "rsa_key_generate.h"
#include <cstdlib>
#include <cstring>
#include <stdexcept>

static uint64_t mod_pow(uint64_t base, uint64_t exp, uint64_t mod) {
    uint64_t result = 1;
    base %= mod;
    while (exp) {
        if (exp & 1) result = (result * base) % mod;
        base = (base * base) % mod;
        exp >>= 1;
    }
    return result;
}

extern "C" {

PLUGIN_EXPORT const char* plugin_get_name() { return "RSA"; }
PLUGIN_EXPORT const char* plugin_get_key_format() { return "n,ключ"; }

PLUGIN_EXPORT void plugin_generate_key(char* out_key, size_t max_len) {
    rsa_keygen::generate(out_key, max_len);
}

PLUGIN_EXPORT void plugin_process_data(const uint8_t* input, size_t len, const char* key, uint8_t* output) {
    char key_copy[256];
    std::strncpy(key_copy, key, sizeof(key_copy) - 1);
    key_copy[sizeof(key_copy) - 1] = '\0';
    
    char* token = std::strtok(key_copy, ",");
    if (!token) throw std::runtime_error("Invalid key format");
    uint64_t n = std::strtoull(token, nullptr, 10);
    
    token = std::strtok(nullptr, ",");
    if (!token) throw std::runtime_error("Invalid key format");
    while (*token == ' ') token++;
    uint64_t exp_key = std::strtoull(token, nullptr, 10);
    
    if (n <= 255) throw std::runtime_error("n must be > 255");
    
    for (size_t i = 0; i < len; ++i) {
        output[i] = static_cast<uint8_t>(mod_pow(input[i], exp_key, n));
    }
}

}