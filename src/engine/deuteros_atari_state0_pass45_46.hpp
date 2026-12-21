#pragma once

#include "engine/deuteros_atari_state0_pass44.hpp"

namespace eon {

// Pass 45 decrements the type-3 waits. Pass 46 enters +$3c6,
// adjusts Y, sets X and establishes the next type-3 wait.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_pass45_46(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video, const unsigned pass,
    const std::span<std::uint8_t> slots,
    const std::span<const std::uint8_t> previous_screen,
    const std::span<std::uint8_t> screen,
    const std::span<const std::uint8_t> scratch, const DeuterosAtariSpriteCache& cache) {
    if ((pass != 45 && pass != 46) || !payload.generation || video.generation != payload.generation
        || !video.setscreen_applied || video.waiting_vsync
        || video.logical_screen != (pass == 45 ? 0x71100U : 0xb000U)
        || video.physical_screen != video.logical_screen
        || slots.size() != 4 * 0x18 || previous_screen.size() != 32000 || screen.size() != 32000
        || scratch.size() != 0x3020 || cache.key != 0x8000 || cache.width != 28 || cache.height != 0x804d
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
        || to_hex(sha256(previous_screen)) != "4a493888a348979ecb5761a5522e681795ddfd64eb017bb380147e852066db56")
        return std::nullopt;
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800 || setup->next_address != 0x273a2 + 0x29d8
        || setup->last_address != 0x273a2 + 0x2c58) return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto longword = [&](std::size_t i) -> std::uint32_t {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    const auto sw = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(slots[i]) << 8U) | slots[i + 1];
    };
    const auto sl = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(sw(i)) << 16U) | sw(i + 2);
    };
    const unsigned elapsed = pass - 45;
    if (sw(0) != 2 || sw(2) != 8 || sw(4) != 102 || sw(6) != 3 || sw(8) != 46 - pass
        || sl(0x10) != 0x273a2 + 0x3c6 || sw(0x18) != 0x8000 || sw(0x1a) != 7
        || sw(0x1c) != 121 || sw(0x1e) != 3 || sw(0x20) != 23 - elapsed
        || sl(0x28) != 0x273a2 + 0x6e
        || word(0x3c6) != 8 || word(0x3c8) != 1 || word(0x3ca) != 1
        || word(0x3cc) != 3 || word(0x3ce) != 3 || word(0x3d0) != 1)
        return std::nullopt;
    for (std::size_t n = 2; n < 4; ++n) {
        const auto i = n * 0x18;
        if (sw(i) != 0xff || sw(i + 6) != 3 || sw(i + 8) != 37 - elapsed) return std::nullopt;
    }
    std::array<std::uint8_t, 77 * 56> packed{};
    for (std::size_t r = 0; r < 77; ++r)
        std::copy_n(scratch.begin() + static_cast<std::ptrdiff_t>(r * 160), 56,
            packed.begin() + static_cast<std::ptrdiff_t>(r * 56));
    if (to_hex(sha256(packed)) != "091021fb6c45ee46c22f083f8a3c166b70f1f3f86e9996e9b74687d849f232db")
        return std::nullopt;
    std::array<std::uint8_t, 32000> raster{};
    if (pass == 45) {
        std::copy(previous_screen.begin(), previous_screen.end(), raster.begin());
    } else {
        const auto source = static_cast<std::size_t>(0x2c58 + longword(0x29d8 + 12));
        if (source > payload.requested_bytes - 4 || word(source) != 16 || word(source + 2) != 17)
            return std::nullopt;
        std::size_t cursor = source + 4, emitted = 0;
        constexpr std::size_t total = 16 * 17;
        const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
            const auto at = (103 + emitted / 16) * 160 + 8 * 8 + (emitted % 16) * 2;
            raster[at] = hi; raster[at + 1] = lo; ++emitted;
        };
        while (emitted < total) {
            if (cursor >= payload.requested_bytes) return std::nullopt;
            const auto tag = bytes[cursor++];
            std::size_t count = tag & 0x3fU;
            if (!count && tag < 0x80) return std::nullopt;
            if (tag < 0x40) {
                for (std::size_t i = 0; i < count && emitted < total; ++i) {
                    if (cursor + 2 > payload.requested_bytes) return std::nullopt;
                    const auto hi = bytes[cursor++], lo = bytes[cursor++]; emit(hi, lo);
                }
            } else if (tag < 0x80) {
                if (cursor >= payload.requested_bytes) return std::nullopt;
                const auto v = bytes[cursor++];
                for (std::size_t i = 0; i < count && emitted < total; ++i) emit(v, v);
            } else {
                if (tag < 0xc0) {
                    if (cursor >= payload.requested_bytes) return std::nullopt;
                    count = (count << 8U) | bytes[cursor++];
                }
                if (!count || cursor + 2 > payload.requested_bytes) return std::nullopt;
                const auto lo = bytes[cursor++], hi = bytes[cursor++];
                for (std::size_t i = 0; i < count && emitted < total; ++i) emit(hi, lo);
            }
        }
        for (std::size_t r = 0; r < 77; ++r)
            for (std::size_t g = 0; g < 7; ++g) {
                std::uint16_t mask = 0;
                std::array<std::uint16_t, 4> planes{};
                for (std::size_t p = 0; p < 4; ++p) {
                    const auto at = r * 160 + g * 8 + p * 2;
                    planes[p] = static_cast<std::uint16_t>((scratch[at] << 8U) | scratch[at + 1]);
                    mask |= planes[p];
                }
                for (std::size_t p = 0; p < 4; ++p) {
                    const auto at = (121 + r) * 160 + 56 + g * 8 + p * 2;
                    const auto old = static_cast<std::uint16_t>((raster[at] << 8U) | raster[at + 1]);
                    const auto v = static_cast<std::uint16_t>((old & ~mask) | planes[p]);
                    raster[at] = static_cast<std::uint8_t>(v >> 8U);
                    raster[at + 1] = static_cast<std::uint8_t>(v);
                }
            }
    }
    const auto put = [&](std::size_t i, unsigned v) {
        slots[i] = static_cast<std::uint8_t>(v >> 8U); slots[i + 1] = static_cast<std::uint8_t>(v);
    };
    if (pass == 46) {
        // $03 has operand 1 at +$3d0. The immediate $152be
        // decrement leaves zero, so the next script runs on pass 47.
        put(0, 3); put(4, 103); put(8, 0);
        const auto pointer = 0x273a2U + 0x3d2;
        put(0x10, pointer >> 16U); put(0x12, pointer);
    } else put(8, 0);
    put(0x20, 22 - elapsed);
    put(2 * 0x18 + 8, 36 - elapsed); put(3 * 0x18 + 8, 36 - elapsed);
    std::copy(raster.begin(), raster.end(), screen.begin());
    return DeuterosAtariState0Tick{payload.generation, static_cast<std::uint16_t>(pass),
        pass == 45 ? 0xb000U : 0x71100U, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_pass45_46_setscreen(
    const DeuterosAtariState0Tick& tick, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || (tick.frame_counter != 45 && tick.frame_counter != 46) || tick.stop_before_address != 0x155c4
        || tick.screen_address != (tick.frame_counter == 45 ? 0xb000U : 0x71100U)
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX)
        return std::nullopt;
    video.logical_screen = tick.screen_address;
    video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon
