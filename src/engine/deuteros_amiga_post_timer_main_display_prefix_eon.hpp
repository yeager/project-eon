#pragma once

#include "engine/deuteros_amiga_post_timer_main_sound_stage_eon.hpp"

namespace eon {

struct DeuterosPostTimerMainDisplayPrefixEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::array<std::uint32_t, 4> register_addresses{0xdff040, 0xdff042, 0xdff09a, 0xdff096};
    std::array<std::uint16_t, 4> register_values{0x7fff, 0x7fff, 0xc000, 0x87ff};
    std::array<std::uint32_t, 2> copper_pointer_cells{};
    std::array<DeuterosAmigaOwnedAudioResult, 2> audio{};
    std::uint32_t stop_before_address = 0;
};

// Follow the two $22bea consumers and $2178e's owned View pointer chains.
// Register writes are intents, not chipset readback. Stop before $217d8.
// ADF $6f8e/$4a SHA-256 e37dbad96c837438ad7fe848f9bfed50218cbcaf7794d5e5c44622d1ca180141.
// ADF $83ea/$438 SHA-256 ac71cc9f850f2b1165a42d7583d22c8ef7091fbc960f5610537311ee732b3dc7.
[[nodiscard]] inline DeuterosPostTimerMainDisplayPrefixEon
advance_deuteros_post_timer_main_display_prefix(const DeuterosPostTimerMainSoundStageEon& sound,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainDisplayPrefixEon out;
    if (!sound.accepted || sound.original_execution_observed || sound.stop_before_address != 0x21782
        || !matches(memory, 0x2177c, 18, "924dd79842039feea3fae60722dacaf1e985ef5afb32647a9e5a67e0d4901871")
        || !matches(memory, 0x2178e, 0x4a, "e37dbad96c837438ad7fe848f9bfed50218cbcaf7794d5e5c44622d1ca180141")
        || !matches(memory, 0x22bea, 0x438, "ac71cc9f850f2b1165a42d7583d22c8ef7091fbc960f5610537311ee732b3dc7")) {
        out.error = "Main display prefix lacks its owned audio caller"; return out;
    }
    auto next = memory;
    try {
        const auto read_owned = [&next](std::uint32_t address, std::uint32_t width) {
            const auto value = read(next, address, width);
            if (!value) throw std::runtime_error("Main display prefix read is unowned");
            return *value;
        };
        const auto write_owned = [&next](std::uint32_t address, W width, std::uint32_t value) {
            // Hardware intents are represented in the returned audio receipts.
            if (address == 0xdff096 || (address >= 0xdff0a0 && address < 0xdff0e0)) return;
            const auto applied = next.apply({"deuteros-main-display-prefix-" + std::to_string(next.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                    NativeRuntimeByteOrder::big_endian, value}}});
            if (!applied.accepted) throw std::runtime_error(applied.error);
        };
        for (auto& audio : out.audio)
            audio = consume_deuteros_amiga_owned_audio(read_owned, write_owned);
        for (std::uint32_t i = 0; i < 2; ++i) {
            const auto viewport = read_owned(0x12e04 + i * 0x100, 4);
            if (!viewport || (viewport & 1U) || viewport > 0xfffff8U)
                throw std::runtime_error("Main display viewport pointer is invalid");
            const auto copper = read_owned(viewport + 4, 4);
            if (!copper || (copper & 1U) || copper > 0xfffffaU)
                throw std::runtime_error("Main display copper pointer is invalid");
            out.copper_pointer_cells[i] = copper + 4U;
            write_owned(0x2197a + i * 4U, W::longword, copper + 4U);
        }
    } catch (const std::exception& error) {
        out.error = error.what(); return out;
    }
    memory = std::move(next);
    out.stop_before_address = 0x217d8;
    out.accepted = true;
    return out;
}

} // namespace eon
