#pragma once

#include <cstdint>

// Borrowed from Boost
// https://github.com/boostorg/container_hash/blob/c8b954f35a0b0f85d3f92550c60690f592b1ba1b/include/boost/container_hash/detail/hash_mix.hpp#L69

inline uint64_t hash_mix(uint64_t x) {
    const uint64_t m = 0xe9846af9b1a615d;
    x ^= x >> 32;
    x *= m;
    x ^= x >> 32;
    x *= m;
    x ^= x >> 28;
    return x;
}

inline void hash_combine(uint64_t& seed, const uint64_t v) { seed = hash_mix(seed + 0x9e3779b9 + v); }

