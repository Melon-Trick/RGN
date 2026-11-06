// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <cstdint>

namespace rgn::steering_detail {
// SplitMix64's word permutation and increment, expressed as random access.
// Based on Sebastiano Vigna's public-domain/permissive reference (2015):
// https://prng.di.unimi.it/splitmix.c . See third_party.md for provenance.
// Unsigned wrapping is the generator's arithmetic. Callers bound the cursor.
inline std::uint64_t explorationWord(std::uint64_t seed, std::uint64_t offset) noexcept {
    auto word = seed + (offset + 1) * UINT64_C(0x9e3779b97f4a7c15);
    word = (word ^ (word >> 30)) * UINT64_C(0xbf58476d1ce4e5b9);
    word = (word ^ (word >> 27)) * UINT64_C(0x94d049bb133111eb);
    return word ^ (word >> 31);
}
}
