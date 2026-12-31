#pragma once

#include "engine/deuteros_amiga_post_timer_main_load_view_eon.hpp"
#include "engine/deuteros_amiga_owned_commands.hpp"

namespace eon {

struct DeuterosPostTimerMainSoundStageEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t stop_before_address = 0;
};

// Follow $2177c -> $22a5a -> $22ab8 with sound zero and mask $000f.
// The two $22bea consumers are separate calls, still pending at $21782.
// ADF $6f7c/18, $825a/16 and $82b8/$d2 are source gates.
[[nodiscard]] inline DeuterosPostTimerMainSoundStageEon
advance_deuteros_post_timer_main_sound_stage(const DeuterosPostTimerMainLoadViewEon& view,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    DeuterosPostTimerMainSoundStageEon out;
    if (!view.accepted || view.original_execution_observed || view.stop_before_address != 0x2177c
        || view.view != 0x12e00 || !view.library || read(memory, 0x12fec, 4) != view.library
        || !matches(memory, 0x2177c, 18, "924dd79842039feea3fae60722dacaf1e985ef5afb32647a9e5a67e0d4901871")
        || !matches(memory, 0x22a5a, 16, "ec2f836b1613a0aaf24099396c38c467d04c937cafaaeb5d529494491700ecf9")
        || !matches(memory, 0x22ab8, 0xd2, "592bc54b35e0075154b66abcc615e3bab580626898d3801e2142cdf8bd658614")) {
        out.error = "Main sound stage lacks its owned caller or source"; return out;
    }
    // Sequential descriptor reads must see earlier writes. Publish the
    // private copy only after every source read and destination succeeds.
    auto next = memory;
    try {
        const auto read_owned = [&next](std::uint32_t address, std::uint32_t width) {
            const auto value = read(next, address, width);
            if (!value) throw std::runtime_error("Main sound stage read is unowned");
            return *value;
        };
        const auto write_owned = [&next](std::uint32_t address, W width, std::uint32_t value) {
            const auto applied = next.apply({"deuteros-main-sound-stage-" + std::to_string(next.revision()), true,
                {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                    NativeRuntimeByteOrder::big_endian, value}}});
            if (!applied.accepted) throw std::runtime_error(applied.error);
        };
        write_owned(0x22a30, W::byte, 0);
        std::uint32_t sound = 0;
        std::uint16_t channels = 15;
        stage_deuteros_amiga_owned_sound(sound, channels, read_owned, write_owned);
    } catch (const std::exception& error) {
        out.error = error.what(); return out;
    }
    memory = std::move(next);
    out.stop_before_address = 0x21782;
    out.accepted = true;
    return out;
}

} // namespace eon
