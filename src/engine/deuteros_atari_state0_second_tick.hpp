#pragma once

#include "engine/deuteros_atari_state0_setscreen.hpp"

namespace eon {

struct DeuterosAtariState0Tick {
    std::uint64_t generation = 0;
    std::uint16_t frame_counter = 0;
    std::uint32_t screen_address = 0;
    bool busy = false;
    std::uint32_t stop_before_address = 0;
};

// The third pass contains the first visible sprite. The source's
// $14bfa/$14d74 path expands its word runs into screen scanlines.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_third_tick(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    const std::uint16_t counter_before, const std::uint32_t screen_25f0,
    const std::uint32_t screen_25f4, const std::uint32_t owned_screen_address,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800 || counter_before != 2
        || !video.setscreen_applied || video.waiting_vsync || video.generation != payload.generation
        || video.logical_screen != screen_25f4 || video.physical_screen != screen_25f4
        || owned_screen_address != screen_25f0 || owned_screen_address < 0x8000
        || owned_screen_address > 0x80000U - 32000 || (owned_screen_address & 0xffU)
        || slots.size() != 4 * 0x18 || screen.size() != 32000 || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto longword = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    const auto slot_word = [&](std::size_t i) {
        return (static_cast<unsigned>(slots[i]) << 8U) | slots[i + 1];
    };
    const auto slot_long = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(slot_word(i)) << 16U) | slot_word(i + 2);
    };
    constexpr std::array<std::size_t, 4> scripts{0x398, 0x4e, 0x940, 0xa8c};
    constexpr std::array<unsigned, 4> waits{0, 0, 0x4f, 0x4f};
    for (std::size_t n = 0; n < 4; ++n) {
        const auto i = n * 0x18;
        if (slot_word(i) != 0xff || slot_word(i + 6) != 3
            || slot_word(i + 8) != waits[n] || slot_long(i + 0x10) != 0x273a2U + scripts[n])
            return std::nullopt;
    }
    if (word(0x398) != 1 || word(0x39a) != 1 || word(0x39c) != 2
        || longword(0x39e) != 0x000800b7 || word(0x3a2) != 3 || word(0x3a4) != 1
        || word(0x4e) != 3 || word(0x50) != 1)
        return std::nullopt;
    const auto table = setup->next_address - 0x273a2U;
    const auto base = setup->last_address - 0x273a2U;
    if (table > payload.requested_bytes - 8 || base > payload.requested_bytes - 4)
        return std::nullopt;
    const auto sprite = static_cast<std::size_t>(base) + longword(table + 4);
    if (sprite > payload.requested_bytes - 4 || word(sprite) != 12 || word(sprite + 2) != 17)
        return std::nullopt;
    std::array<std::uint8_t, 32000> raster{};
    std::size_t cursor = sprite + 4, emitted = 0;
    const auto emit = [&](std::uint8_t hi, std::uint8_t lo) {
        const auto dst = (183 + emitted / 12) * 160 + 8 * 8 + (emitted % 12) * 2;
        raster[dst] = hi; raster[dst + 1] = lo; ++emitted;
    };
    while (emitted < 12 * 17) {
        if (cursor >= payload.requested_bytes) return std::nullopt;
        const auto tag = bytes[cursor++];
        std::size_t count = tag & 0x3fU;
        if (!count && tag < 0x80) return std::nullopt;
        if (tag < 0x40) {
            for (std::size_t i = 0; i < count && emitted < 12 * 17; ++i) {
                if (cursor + 2 > payload.requested_bytes) return std::nullopt;
                const auto hi = bytes[cursor++], lo = bytes[cursor++];
                emit(hi, lo);
            }
        } else if (tag < 0x80) {
            if (cursor >= payload.requested_bytes) return std::nullopt;
            const auto value = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < 12 * 17; ++i) emit(value, value);
        } else {
            if (tag < 0xc0) {
                if (cursor >= payload.requested_bytes) return std::nullopt;
                count = (count << 8U) | bytes[cursor++];
            }
            if (!count || cursor + 2 > payload.requested_bytes) return std::nullopt;
            const auto lo = bytes[cursor++], hi = bytes[cursor++];
            for (std::size_t i = 0; i < count && emitted < 12 * 17; ++i) emit(hi, lo);
        }
    }
    const auto put_word = [&](std::size_t i, unsigned value) {
        slots[i] = static_cast<std::uint8_t>(value >> 8U);
        slots[i + 1] = static_cast<std::uint8_t>(value);
    };
    const auto put_pointer = [&](std::size_t i, std::uint32_t value) {
        for (unsigned n = 0; n < 4; ++n)
            slots[i + n] = static_cast<std::uint8_t>(value >> (24U - n * 8U));
    };
    put_word(0, 1);
    put_word(2, 8);
    put_word(4, 0xb7);
    put_word(8, 0);
    put_pointer(0x10, 0x273a2U + 0x3a6);
    put_word(0x18 + 8, 0);
    put_pointer(0x18 + 0x10, 0x273a2U + 0x52);
    put_word(2 * 0x18 + 8, 0x4e);
    put_word(3 * 0x18 + 8, 0x4e);
    std::copy(raster.begin(), raster.end(), screen.begin());
    return DeuterosAtariState0Tick{payload.generation, 3, owned_screen_address, true, 0x155c4};
}

// The first resumed $1528c pass for the verified state-0 payload.
// Execute only the source commands encountered here. The virtual
// palette operation and all buffers must be explicitly owned.
[[nodiscard]] inline std::optional<DeuterosAtariState0Tick>
advance_deuteros_atari_state0_second_tick(
    const std::span<const std::uint8_t> loaded,
    const DeuterosAtariState0InitialPayload& payload,
    const DeuterosAtariState0VirtualVideo& video,
    DeuterosAtariVirtualPaletteMemory& palette, const bool allow_virtual_xbios6,
    const std::uint16_t counter_before, const std::uint32_t screen_25f0,
    const std::uint32_t screen_25f4, const std::uint32_t owned_screen_address,
    const std::span<std::uint8_t> slots, const std::span<std::uint8_t> sprites,
    const std::span<std::uint8_t> screen) {
    const auto setup = project_deuteros_atari_state0_palette(payload);
    if (!setup || payload.logical_offset != 0x16800 || setup->object_count != 4
        || !allow_virtual_xbios6 || counter_before != 1 || !video.setscreen_applied
        || video.waiting_vsync || video.generation != payload.generation
        || palette.generation != payload.generation || palette.sequence == UINT64_MAX
        || video.physical_screen != screen_25f0 || video.logical_screen != screen_25f0
        || owned_screen_address != screen_25f4 || owned_screen_address < 0x8000
        || owned_screen_address > 0x80000U - 32000 || (owned_screen_address & 0xffU)
        || slots.size() != 4 * 0x18 || sprites.size() != 0x3e6 || screen.size() != 32000
        || loaded.size() != 0x4800
        || to_hex(sha256(loaded)) != "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2")
        return std::nullopt;
    const auto bytes = std::span(payload.payload_read);
    const auto word = [&](std::size_t i) -> unsigned {
        return (static_cast<unsigned>(bytes[i]) << 8U) | bytes[i + 1];
    };
    const auto longword = [&](std::size_t i) {
        return (static_cast<std::uint32_t>(word(i)) << 16U) | word(i + 2);
    };
    std::array<std::uint8_t, 4 * 0x18> next_slots{};
    std::array<std::uint8_t, 0x3e6> next_sprites{};
    std::copy(slots.begin(), slots.end(), next_slots.begin());
    std::copy(sprites.begin(), sprites.end(), next_sprites.begin());
    auto next_palette = palette.display_palette;
    const auto put_word = [](auto& dest, std::size_t i, unsigned value) {
        dest[i] = static_cast<std::uint8_t>(value >> 8U);
        dest[i + 1] = static_cast<std::uint8_t>(value);
    };
    const auto put_long = [&](auto& dest, std::size_t i, std::uint32_t value) {
        put_word(dest, i, value >> 16U);
        put_word(dest, i + 2, value);
    };
    constexpr std::array<std::size_t, 4> scripts{0x38c, 0x46, 0x93c, 0xa88};
    for (std::size_t n = 0; n < 4; ++n) {
        const auto i = n * 0x18;
        const auto pointer = (static_cast<std::uint32_t>(next_slots[i + 0x10]) << 24U)
            | (static_cast<std::uint32_t>(next_slots[i + 0x11]) << 16U)
            | (static_cast<std::uint32_t>(next_slots[i + 0x12]) << 8U) | next_slots[i + 0x13];
        if (pointer != 0x273a2U + scripts[n] || next_slots[i] != 0
            || next_slots[i + 1] != 0xff || next_slots[i + 6] != 0
            || next_slots[i + 7] != 3 || next_slots[i + 8] || next_slots[i + 9])
            return std::nullopt;
    }
    // $153a6 commands $13, $0b, $01 and $03 in object zero.
    if (word(0x38c) != 0x13 || word(0x38e) != 0x0b || word(0x390) != 1
        || word(0x392) != 1 || word(0x394) != 3 || word(0x396) != 1
        || word(0x46) != 4 || word(0x48) != 1 || word(0x4a) != 3 || word(0x4c) != 1
        || word(0x93c) != 3 || word(0x93e) != 0x50
        || word(0xa88) != 3 || word(0xa8a) != 0x50)
        return std::nullopt;
    for (std::size_t n = 0; n < 4; ++n) {
        const auto i = n * 0x18;
        // $152bc revisits the newly set type immediately. Type 3
        // decrements its wait before the loop advances to the next slot.
        const auto wait = n < 2 ? 0U : 0x4fU;
        const auto script = scripts[n] + (n == 0 ? 12 : n == 1 ? 8 : 4);
        put_word(next_slots, i + 6, 3);
        put_word(next_slots, i + 8, wait);
        put_long(next_slots, i + 0x10, static_cast<std::uint32_t>(0x273a2 + script));
    }
    // $1744a selects entry 1 of the relocated sprite table.
    constexpr std::size_t sprite_base = 0xbd6, record = sprite_base + 0x1c;
    if (word(record) != 0 || word(record + 2) != 0xf8) return std::nullopt;
    put_long(next_sprites, 0x16f06 - 0x16ee4, 0);
    put_word(next_sprites, 0, 0xf8);
    for (unsigned n = 0; n < 6; ++n) {
        const auto offset = longword(record + 4 + n * 4);
        const auto source = sprite_base + offset;
        if ((offset & 1U) || source > payload.requested_bytes - 2) return std::nullopt;
        const auto count = static_cast<unsigned>(static_cast<std::uint16_t>(word(source) << 3U)) + 1;
        if (count > 80 || count * 2 > payload.requested_bytes - source - 2) return std::nullopt;
        const auto dest = 0x16f0aU + n * 0xa0U;
        if (dest - 0x16ee4U + count * 2 > next_sprites.size()) return std::nullopt;
        put_long(next_sprites, 0x16eee - 0x16ee4 + n * 4, dest);
        for (unsigned i = 0; i < count; ++i)
            put_word(next_sprites, dest - 0x16ee4 + i * 2, word(source + 2 + i * 2));
    }
    // $153e8 selects palette 1 relative to $1519e.
    const auto palette_offset = setup->palette_address - 0x273a2U + 32;
    if (palette_offset > payload.requested_bytes - 32) return std::nullopt;
    for (std::size_t i = 0; i < next_palette.size(); ++i) {
        const auto colour = word(palette_offset + i * 2);
        if (colour & 0xf888U) return std::nullopt;
        next_palette[i] = static_cast<std::uint16_t>(colour);
    }
    std::copy(next_slots.begin(), next_slots.end(), slots.begin());
    std::copy(next_sprites.begin(), next_sprites.end(), sprites.begin());
    std::fill(screen.begin(), screen.end(), 0);
    palette.display_palette = next_palette;
    ++palette.sequence;
    return DeuterosAtariState0Tick{payload.generation, 2, owned_screen_address, true, 0x155c4};
}

[[nodiscard]] inline std::optional<DeuterosAtariState0VsyncTrap>
advance_deuteros_atari_state0_tick_setscreen(
    const DeuterosAtariState0Tick& tick, const bool allow_virtual_setscreen,
    DeuterosAtariState0VirtualVideo& video) {
    if (!allow_virtual_setscreen || !tick.generation || tick.generation != video.generation
        || (tick.frame_counter != 2 && tick.frame_counter != 3) || tick.stop_before_address != 0x155c4
        || !video.setscreen_applied || video.waiting_vsync || video.sequence == UINT64_MAX
        || tick.screen_address < 0x8000 || tick.screen_address > 0x80000U - 32000
        || (tick.screen_address & 0xffU)) return std::nullopt;
    video.logical_screen = tick.screen_address;
    video.physical_screen = tick.screen_address;
    video.waiting_vsync = true;
    ++video.sequence;
    return DeuterosAtariState0VsyncTrap{video.generation, video.sequence, 0x155d0};
}

} // namespace eon
