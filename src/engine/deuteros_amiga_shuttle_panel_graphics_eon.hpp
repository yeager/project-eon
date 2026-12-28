#pragma once

#include "engine/deuteros_amiga_callback_button_prefix_eon.hpp"

namespace eon {

// $30172 and $30184 call $41bb4 with $2e and $2f. The first
// stream uses the plane-major $41d44 branch; the second uses $41c94.
// Decode only these two source-bound rectangles into the owned display.
[[nodiscard]] inline bool draw_deuteros_amiga_shuttle_panel_graphics(
    std::uint64_t generation, std::uint64_t event, NativeRuntimeMemory& memory, std::string& error) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    if (!generation || !event || read(memory, 0x1be86, 1) != 2) {
        error = "shuttle panel mode unowned"; return false;
    }
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x3015e, 0x54, "1b9aaff8b0eece74e550d625312bb50888b050030f3dbd90b12b3b67c21f67d5"},
        {0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f"},
        {0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b"},
        {0x4151e, 28, "e8e3676ccfff63164f3cc1c47d865c18466dc5115b6294c9b65f0da0a2b40966"},
        {0x420aa, 8, "56d8e04aa76b2696aeb9111e3e1dc2ed5ddf01e366849cf163e71eb512f87dd0"}}) {
        if (!matches(memory, at, size, hash)) {
            error = "shuttle panel source mismatch at " + std::to_string(at); return false;
        }
    }
    const auto display = read(memory, 0x1f168, 4);
    if (!display || *display > 0x1000000U - 0x7d00U
        || !memory.read_linear_range(*display, 0x7d00)) { error = "shuttle panel display unowned"; return false; }
    NativeRuntimeEffectBatch effects{"deuteros-shuttle-panel-graphics-"
        + std::to_string(generation) + "-" + std::to_string(event), true, {}};
    const auto add = [&effects](std::uint32_t at, W width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    const auto draw = [&](std::uint32_t source, std::size_t size, std::string_view hash,
        unsigned x, unsigned y, unsigned width, unsigned height, bool wide,
        std::string_view output_hash) {
        const auto bytes = memory.read_linear_range(source, size);
        if (!bytes || to_hex(sha256(*bytes)) != hash || width % 4U
            || (*bytes)[0] != 0 || (*bytes)[1] != width
            || (*bytes)[2] != (wide ? 0x80 : 0) || (*bytes)[3] != height)
            return false;
        const unsigned total = width * height;
        std::vector<std::uint8_t> pixels;
        pixels.reserve(total * 2U);
        std::size_t cursor = 4;
        while (pixels.size() < total * 2U) {
            if (cursor >= size) return false;
            const auto control = (*bytes)[cursor++];
            const unsigned family = control >> 6U;
            unsigned count = control & 63U;
            if (!family) {
                count = control ? control : 65536U;
                while (count-- && pixels.size() < total * 2U) {
                    if (cursor + 2U > size) return false;
                    pixels.push_back((*bytes)[cursor++]); pixels.push_back((*bytes)[cursor++]);
                }
            } else {
                if (family == 2) {
                    if (cursor >= size) return false;
                    count = (count << 8U) | (*bytes)[cursor++];
                }
                if (!count) count = 65536U;
                std::uint8_t first, second;
                if (family == 1) {
                    if (cursor >= size) return false;
                    first = second = (*bytes)[cursor++];
                } else {
                    if (cursor + 2U > size) return false;
                    second = (*bytes)[cursor++]; first = (*bytes)[cursor++];
                }
                while (count-- && pixels.size() < total * 2U) {
                    pixels.push_back(first); pixels.push_back(second);
                }
            }
        }
        if (to_hex(sha256(pixels)) != output_hash) return false;
        if (wide) {
            add(0x410cc, W::word, width / 4U);
            add(0x410ce, W::word, height);
        }
        for (unsigned word = 0; word < total; ++word) {
            const unsigned group = wide ? word % (width / 4U) : (word / 4U) % (width / 4U);
            const unsigned row = wide ? (word / (width / 4U)) % height : word / width;
            const unsigned plane = wide ? word / (width / 4U * height) : word % 4U;
            const unsigned offset = plane * 0x1f40U + (y + row) * 40U + x * 2U + group * 2U;
            if (offset + 2U > 0x7d00U) return false;
            add(*display + offset, W::byte, pixels[word * 2U]);
            add(*display + offset + 1U, W::byte, pixels[word * 2U + 1U]);
        }
        return true;
    };
    if (!draw(0x69790, 56, "8fe2d4e25ec63316efdae5998f54890566df8a205798ce9d24427aec69f960af",
            10, 154, 4, 8, true, "99423289d513c88e0a12cf62862d9b1cd641c581df0c2df5bb2805c6adf8174e")
        || !draw(0x697c8, 122, "69ec8fcffcbaf82e7a050f5b439d529871860dcdaaf9e35e76726ad48d42183a",
            8, 171, 8, 11, false, "3b84b78dad2d7df922ceef9df05a9fc7b0edc7097cf78a96bcd3747f0b925c27"))
        { error = "shuttle panel stream differs"; return false; }
    // The second call overwrites the shared width and height words.
    add(0x410c8, W::word, 8);
    add(0x410ca, W::word, 11);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) error = applied.error;
    return applied.accepted;
}

} // namespace eon
