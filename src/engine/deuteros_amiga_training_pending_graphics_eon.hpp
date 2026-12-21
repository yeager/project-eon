#pragma once

#include "engine/deuteros_amiga_released_training_call_eon.hpp"
#include "engine/deuteros_amiga_training_pending_audio_eon.hpp"
#include "engine/deuteros_amiga_turn_mode_dispatch_eon.hpp"

namespace eon {

// $2e438 dispatches the pending Training animation through $2e45e.
// Decode only the six admitted sprites and the $13 background. The native
// screen is published after the source's synchronous six-frame loop.
[[nodiscard]] inline bool advance_deuteros_amiga_training_pending_graphics(
    const DeuterosTurnModeDispatchEon& dispatch, const DeuterosAmigaReleasedTrainingCallEon& call,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    if (!dispatch.accepted || dispatch.original_execution_observed || dispatch.mode != 1
        || dispatch.target != 0x2423c || !deuteros_released_training_call_valid(call)
        || call.generation != graphics.generation || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x413a4, 2) != 11
        || !matches(memory, 0x2e438, 0x128, "3dba1865e34b0e32f21cbb4f4732a51ace2e06b53420e70e65c71d87998804a2")
        || !matches(memory, 0x41bb4, 0xbe, "178f8da539c39647891d5a3c6c102f208446872a4b3f363e3eb8e47267bc8e8f")
        || !matches(memory, 0x41c72, 0x1d0, "2da98198508e0b825a55dc08377507d59100485f90849a6042b69b04d430952b")
        || !matches(memory, 0x41eb0, 0x82, "96e344839df3e0fc7b2106541b7fea45de269e0c14e5d592a4ad3debbfe7448f")
        || !matches(memory, 0x2d580, 0x42, "9de158cebcc92555d89d86e05ac3dae9d0396a5f2912df2f1cf11f4edbad0940")
        || !matches(memory, 0x41faa, 0x50, "6b968a4e9f0d51b39ca29c82fe4ca6ba1a23d1951e059ab2cdadaa84391789aa")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2"))
        return false;
    const auto flags = memory.read_linear_range(0x2e432, 3);
    if (!flags || (*flags)[0] > 3 || (*flags)[1] > 3 || (*flags)[2] > 3
        || !(((*flags)[0] | (*flags)[1] | (*flags)[2]) & 1U)) return false;
    constexpr std::array<std::uint32_t, 7> addresses{
        0x4915e, 0x4a6f4, 0x4abbe, 0x4b0bc, 0x4b5de, 0x4bb96, 0x4c14e};
    constexpr std::array<std::uint32_t, 7> lengths{5526, 1226, 1278, 1314, 1464, 1464, 1466};
    constexpr std::array<std::string_view, 7> hashes{
        "e7e9a6a067a2420f0fcaac2bf5efebb56446f271d3b61c811313c8316918792e",
        "d6e685a310fee828558e0bacf752bc1a9529c350f59cc1fa9431576eb142349d",
        "9484f162f5b305db48b39fe13d4923438edae9961b0b7118a9dbff1bbff60098",
        "f1041fcf2309c627d68963d21c8c6ccdff4bcad9c58555e9ea7053134320cc26",
        "fceb22d2728366df2b633c6e4f66c6b9e54f24b04e7249f5a3973e1fde9d45cc",
        "313738afd8269d09dcf7846ff4e4c8d576d73c947d65eab1644c660b4be1269b",
        "8ddf013c6a1d2091eeb587ba8d99da9369a2830ee82b1d6c3d5408c784deca04"};
    constexpr std::array<std::string_view, 7> output_hashes{
        "aeef15824609e36e62b3f82c7eb7addc1afb43e17a47c18fa835ca78e3ad6c3a",
        "f7049b3c252433a018ce6b9ef62c26b587560c131b3f2a64bdd84c40903f1a6f",
        "38c9a211318d2ebdefdcafecaf195cf8a252dcacb9c565d04e43f27ef02a1f6e",
        "21b1be1ee3b29e8e4512cea2afa7007b0e818f31709918702e3ad552ee8fb504",
        "572b8eb0336485bd5854e95d6c3cf340b66de81a2c61e1d19ce8b02091c27233",
        "0523add1e649585e5567a345462779474dff8f2c970096cb962d8cdc2dd5d557",
        "cb9fdba77159e020fd02855c6871a2a87ae696796bc6869a4ad0a77123a67077"};
    std::array<std::vector<std::uint8_t>, 7> sprites;
    for (unsigned index = 0; index < sprites.size(); ++index) {
        const auto source = memory.read_linear_range(addresses[index], lengths[index]);
        if (!source || to_hex(sha256(*source)) != hashes[index]) return false;
        const unsigned width = (unsigned((*source)[0]) << 8U) | (*source)[1];
        const unsigned height = (unsigned((*source)[2]) << 8U) | (*source)[3];
        if (width != (index ? 12U : 44U) || (height & 0x7fffU) != 78
            || ((height & 0x8000U) != 0) != (index == 0 || index >= 4)) return false;
        auto& output = sprites[index];
        const auto size = width * 78U * 2U;
        std::size_t cursor = 4;
        const auto emit = [&](std::uint8_t a, std::uint8_t b) {
            output.push_back(a); output.push_back(b);
        };
        while (output.size() < size) {
            if (cursor >= source->size()) return false;
            const auto control = (*source)[cursor++];
            const auto family = control >> 6U;
            unsigned count = control & 63U;
            if (!family) {
                if (!count) count = 256;
                while (count-- && output.size() < size) {
                    if (cursor + 2 > source->size()) return false;
                    emit((*source)[cursor], (*source)[cursor + 1]); cursor += 2;
                }
            } else {
                std::uint8_t a, b;
                if (family == 1) {
                    if (!count) count = 65536;
                    if (cursor >= source->size()) return false;
                    a = b = (*source)[cursor++];
                } else {
                    if (family == 2) {
                        if (cursor >= source->size()) return false;
                        count = (count << 8U) | (*source)[cursor++];
                    }
                    if (!count) count = 65536;
                    if (cursor + 2 > source->size()) return false;
                    b = (*source)[cursor++]; a = (*source)[cursor++];
                }
                while (count-- && output.size() < size) emit(a, b);
            }
        }
        if (to_hex(sha256(output)) != output_hashes[index]) return false;
    }
    const auto original = memory.read_linear_range(0x256c0, 0x6900);
    if (!original) return false;
    auto scratch = *original;
    const auto decode = [&](unsigned index, unsigned x, unsigned y) {
        const unsigned groups = index ? 3U : 11U;
        if (x + groups > 28 || y + 78 > 120) return false;
        for (unsigned word = 0; word < groups * 78U * 4U; ++word) {
            const bool planar = index == 0 || index >= 4;
            const auto plane = planar ? word / (groups * 78U) : word % 4U;
            const auto row = planar ? (word / groups) % 78U : word / (groups * 4U);
            const auto col = planar ? word % groups : (word / 4U) % groups;
            const auto dest = plane * 0x1a40U + (y + row) * 56U + (x + col) * 2U;
            if (dest + 1 >= scratch.size()) return false;
            scratch[dest] = sprites[index][word * 2U];
            scratch[dest + 1] = sprites[index][word * 2U + 1];
        }
        return true;
    };
    const auto composite = [&](unsigned index, unsigned x, unsigned y) {
        const unsigned groups = index ? 3U : 11U;
        for (unsigned row = 0; row < 78; ++row)
            for (unsigned col = 0; col < groups * 2U; ++col) {
                const auto src = (y + row) * 56U + x * 2U + col;
                const auto dst = row * 56U + 28U + col;
                if (src + 3U * 0x1a40U >= scratch.size() || dst + 3U * 0x1a40U >= scratch.size()) return false;
                std::uint8_t mask = 0;
                for (unsigned p = 0; p < 4; ++p) mask |= scratch[src + p * 0x1a40U];
                for (unsigned p = 0; p < 4; ++p) {
                    auto& target = scratch[dst + p * 0x1a40U];
                    target = (target & static_cast<std::uint8_t>(~mask)) | scratch[src + p * 0x1a40U];
                }
            }
        return true;
    };
    // The three descriptors have distinct X positions and share the scratch.
    for (unsigned i = 0; i < 3; ++i) {
        const auto d = 0x413b2U + i * 14U;
        if (read(memory, d + 2, 2) != i * 4U || read(memory, d + 4, 2) != 0
            || read(memory, d + 6, 4) != 0x256c0 || read(memory, d + 10, 2) != 0x1a3e
            || read(memory, d + 12, 2) != 56) return false;
    }
    const std::array<std::optional<std::uint32_t>, 3> gates{
        read(memory, 0x19d64, 2), read(memory, 0x19d66, 2), read(memory, 0x19d68, 2)};
    if (!gates[0] || !gates[1] || !gates[2]) return false;
    // $2e476..$2e516 restores the background for each frame, then draws
    // the pending first indicator. The final pass restores it once more.
    for (int frame = 5; frame >= 0; --frame) {
        if (!decode(0, 0, 0) || !decode(1U + static_cast<unsigned>(frame), 0, 0)
            || !composite(1U + static_cast<unsigned>(frame), 0, 0)) return false;
    }
    if (!decode(0, 0, 0)) return false;
    for (unsigned i = 0; i < 3; ++i) if (*gates[i]) {
        if (!decode(6, i * 4U, 0) || !composite(6, i * 4U, 0)) return false;
    }
    NativeRuntimeEffectBatch effects{"deuteros-training-pending-graphics-" + std::to_string(call.generation)
        + "-" + std::to_string(call.host_event_count), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    using W = MemoryTransferElementWidth;
    for (unsigned i = 0; i < scratch.size(); ++i)
        if (scratch[i] != (*original)[i]) add(0x256c0U + i, W::byte, scratch[i]);
    for (unsigned plane = 0; plane < 4; ++plane)
        for (unsigned row = 0; row < 78; ++row)
            for (unsigned col = 0; col < 22; ++col) {
                const auto dest = graphics.display_base + 0xe98U + plane * 0x1f40U + row * 40U + col;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, dest})) return false;
                add(dest, W::byte, scratch[plane * 0x1a40U + row * 56U + col]);
            }
    for (unsigned i = 0; i < 3; ++i) add(0x2e432U + i, W::byte, (*flags)[i] & 2U);
    add(0x2e436, W::byte, 1);
    add(0x410c8, W::word, 12); add(0x410ca, W::word, 0x804e);
    add(0x410cc, W::word, 3); add(0x410ce, W::word, 78);
    for (unsigned i = 0; i < 3; ++i) if (i == 0 || *gates[i])
        add(0x413b2U + i * 14U, W::word, *gates[i] ? 0x8011 : 0x800c);
    auto next = memory;
    if (!advance_deuteros_amiga_training_pending_audio(call, next)
        || !next.apply(effects).accepted) return false;
    memory = std::move(next);
    return true;
}

} // namespace eon
