#include "rsa_key_generate.h"
#include <cstdint>
#include <random>
#include <cstdio>
#include <cinttypes>

namespace rsa_keygen {

static uint64_t gcd(uint64_t a, uint64_t b) {
    while (b) { uint64_t t = b; b = a % b; a = t; }
    return a;
}

static int64_t mod_inverse(int64_t e, int64_t m) {
    int64_t m0 = m, x0 = 0, x1 = 1;
    if (m == 1) return 0;
    while (e > 1) {
        int64_t q = e / m, t = m;
        m = e % m, e = t;
        t = x0, x0 = x1 - q * x0, x1 = t;
    }
    return x1 < 0 ? x1 + m0 : x1;
}

static bool is_prime(uint64_t n) {
    if (n <= 3) return n > 1;
    if (n % 2 == 0 || n % 3 == 0) return false;
    for (uint64_t i = 5; i * i <= n; i += 6)
        if (n % i == 0 || n % (i + 2) == 0) return false;
    return true;
}

static uint64_t random_prime(uint64_t min_val, uint64_t max_val) {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<uint64_t> dis(min_val, max_val);
    uint64_t num = dis(gen);
    while (!is_prime(num)) num = dis(gen);
    return num;
}

void generate(char* out_key, size_t max_len) {
    uint64_t p = random_prime(100, 300);
    uint64_t q = random_prime(100, 300);
    while (p == q) q = random_prime(100, 300);
    
    uint64_t n = p * q;
    uint64_t phi = (p - 1) * (q - 1);
    
    uint64_t e = 65537;
    while (e >= phi || gcd(e, phi) != 1) {
        e -= 2;
        if (e < 3) e = 65537;
    }
    
    uint64_t d = mod_inverse(e, phi);
    std::snprintf(out_key, max_len, "%" PRIu64 ",%" PRIu64 ",%" PRIu64, n, e, d);
}

}