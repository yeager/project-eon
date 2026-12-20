#pragma once

#include "engine/deuteros_amiga_second_training_queue_eon.hpp"
#include <vector>

namespace eon::deuteros_third_training_detail {

struct ExpiryResult {
    bool accepted = false;
    std::string error;
    std::uint32_t remaining = 0, timer = 0, status = 0;
};

// $22fe8 distributes the expired queue over four slots in order. The
// caller owns the $22fc0 entry and commits this working copy only on success.
[[nodiscard]] inline ExpiryResult distribute(std::uint64_t generation, std::uint64_t pulse,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    ExpiryResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto count = read(memory, 0x19d5e, 2);
    if (!generation || !pulse || !count || !*count || read(memory, 0x19d68, 2) != 1
        || !matches(memory, 0x22d86, 0x50, "531dfde360c4cc0e7871f5c8ca2cad2ad9f0e61d15f7d08a3846da8d77436b5c")
        || !matches(memory, 0x22dd6, 0x18, "eb0fffa3773b9e43de38565055f761c493d6b8ff4cfedc3bcd333a4505680006")
        || !matches(memory, 0x22e26, 0x60, "8e6f67fadef256013b914a083fe3bf41d0bfc4f54dff0b4adb37688aa5a030d8"))
        return reject("Deuteros third Training expiry lacks its owned service source");
    auto next = memory;
    unsigned sequence = 0;
    const auto write = [&next, &sequence, generation, pulse](const std::vector<std::pair<std::uint32_t, std::uint32_t>>& bytes) {
        NativeRuntimeEffectBatch batch{"deuteros-third-expiry-" + std::to_string(generation) + "-"
            + std::to_string(pulse) + "-" + std::to_string(sequence++), true, {}};
        for (const auto& [at, value] : bytes)
            batch.effects.push_back({batch.effects.size() + 1U, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
                Width::byte, NativeRuntimeByteOrder::big_endian, value & 0xffU});
        return next.apply(batch).accepted;
    };
    const auto word = [&write](std::uint32_t at, std::uint32_t value) {
        return write({{at, value >> 8U}, {at + 1U, value}});
    };
    auto remaining = *count;
    for (unsigned slot = 0; slot < 4; ++slot) {
        const auto slot_at = 0x19e0aU + slot * 2U;
        auto team = read(next, slot_at, 2);
        if (!team) return reject("Deuteros third Training team slot is unowned");
        if (!*team) continue;
        if (*team > 170) return reject("Deuteros third Training team is outside the bitmap");
        const auto at = 0x197c2U + (*team - 1U) * 8U;
        const auto record = next.read_linear_range(at, 8);
        if (!record) return reject("Deuteros third Training team record is unowned");
        if (((*record)[0] & 0xc0U) || (*record)[2] >= 40) continue;
        const auto room = 40U - (*record)[2];
        if ((remaining & 0xffU) < room) {
            if (!write({{at + 2U, (*record)[2] + (remaining & 0xffU)}}))
                return reject("Deuteros third Training progress could not be stored");
            remaining = 0;
            break;
        }
        remaining = (remaining & 0xff00U) | ((remaining - room) & 0xffU);
        if (!word(0x19d5e, remaining) || !write({{at + 2U, 40}}))
            return reject("Deuteros third Training progress could not be stored");
        if (!remaining) break;
    }
    if (!remaining) {
        if (!word(0x19d5e, 0) || !word(0x19d68, 0) || !write({{0x2e434, 3}}))
            return reject("Deuteros third Training completion could not be stored");
        result.status = 3; result.accepted = true; memory = std::move(next); return result;
    }
    // $2304e searches for an empty slot. If none exists it returns directly,
    // retaining the expired timer and status 3.
    unsigned empty = 4;
    for (unsigned slot = 0; slot < 4; ++slot)
        if (read(next, 0x19e0aU + slot * 2U, 2) == 0) { empty = slot; break; }
    if (empty == 4) {
        if (!write({{0x2e434, 3}})) return reject("Deuteros third Training status could not be stored");
        result.remaining = remaining; result.timer = 1; result.status = 3;
        result.accepted = true; memory = std::move(next); return result;
    }
    const auto bitmap = next.read_linear_range(0x137f7, 22);
    if (!bitmap) return reject("Deuteros third Training bitmap is unowned");
    std::uint32_t team = 0, byte = 0, mask = 0;
    for (std::uint32_t i = 0; i < bitmap->size() && !team; ++i)
        for (std::uint32_t bit = 0; bit < 8; ++bit)
            if (!((*bitmap)[i] & (0x80U >> bit))) {
                team = 1U + i * 8U + bit; byte = i; mask = 0x80U >> bit; break;
            }
    if (!team || team > 170) return reject("Deuteros third Training has no supported free team");
    const auto at = 0x197c2U + (team - 1U) * 8U;
    if (!next.read_linear_range(at, 8)) return reject("Deuteros third Training team is unowned");
    const auto counter = read(next, 0x1380e, 2), aggregate = read(next, 0x1378e, 4);
    const auto sprite = next.read_linear_range(0x1c2e2, 88);
    const auto sprite_header = next.read_linear_range(0x39398, 6);
    if (!counter || *counter >= 170 || !aggregate || *aggregate > 655359999U || !sprite || !sprite_header
        || !matches(next, 0x393a0, 0x60, "469c88edc6e726b41433ddeaa37a796ccc067cb2927af3f5c33a1501d9836dcc")
        || !matches(next, 0x22dee, 16, "aa0a08c180d834553ce9182861e8a26b98e57c60c8d7be7e4832f0b63911f4b8"))
        return reject("Deuteros third Training new-team display service is unsupported");
    const auto name = *counter + 1U >= 170U ? 1U : *counter + 1U;
    const auto category = read(next, 0x22dee, 1);
    if (category != 10) return reject("Deuteros third Training initial skill is unsupported");
    std::vector<std::pair<std::uint32_t, std::uint32_t>> bytes{{0x137f7U + byte, (*bitmap)[byte] | mask}};
    for (unsigned i = 0; i < 8; ++i) bytes.emplace_back(at + i, 0);
    if (!write(bytes) || !word(0x19e0aU + empty * 2U, team) || !word(0x1380e, name)
        || !write({{at + 1U, name}, {at + 3U, *category}, {at, 1}}) || !word(0x39396, 1))
        return reject("Deuteros third Training new team could not be stored");
    // $393a0 copies 88 bytes, replaces the first eight with its header,
    // writes the formatted aggregate, and marks the display dirty.
    bytes.clear();
    for (unsigned i = 0; i < sprite->size(); ++i) bytes.emplace_back(0x1c2daU + i, (*sprite)[i]);
    bytes[0].second = 0; bytes[1].second = 1;
    for (unsigned i = 0; i < 6; ++i) bytes[2U + i].second = (*sprite_header)[i];
    const auto formatted = ((*aggregate / 10000U) % 10U) * 100U + (*aggregate % 10000U) / 100U;
    bytes[4].second = formatted >> 8U; bytes[5].second = formatted & 0xffU;
    bytes.emplace_back(0x3939e, 1);
    if (!write(bytes)) return reject("Deuteros third Training display could not be stored");
    // The newly named team consumes one trainee. $2309a uses byte
    // comparisons and word arithmetic for the remaining amount.
    remaining = (remaining - 1U) & 0xffffU;
    const auto sum = remaining;
    const bool overflow = (sum & 0xffU) >= 41U;
    const auto rest = overflow ? (sum - 40U) & 0xffffU : 0U;
    if (!write({{at + 2U, overflow ? 40U : sum & 0xffU}, {0x2e434, overflow ? 2U : 3U}})
        || !word(0x19d5e, rest) || !word(0x19d68, overflow ? 4U : 0U))
        return reject("Deuteros third Training result could not be stored");
    result.remaining = rest; result.timer = overflow ? 4U : 0U; result.status = overflow ? 2U : 3U;
    result.accepted = true; memory = std::move(next); return result;
}

} // namespace eon::deuteros_third_training_detail
