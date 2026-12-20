#pragma once

#include "engine/deuteros_amiga_callback_mode_text_render_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackPostTextInputEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackPostTextInputEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackPostTextInputEonCheckpoint checkpoint;
};

// After the credit's terminator, return to $40574 and inspect only the
// source-defined input gate. No mouse or button state is generated here.
[[nodiscard]] inline DeuterosAmigaCallbackPostTextInputEonResult
advance_deuteros_amiga_callback_post_text_input(
    const DeuterosAmigaCallbackModeTextRenderEonCheckpoint& previous, NativeRuntimeMemory& memory) {
    DeuterosAmigaCallbackPostTextInputEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_rendered || !previous.generation || (previous.glyph_count != 28 && previous.glyph_count != 27)
        || previous.cursor_after != previous.position + previous.glyph_count
        || !matches(0x1fa22, 6, "55feac07a969da90211649ed8663b9e4429dde6ffd8fa19f9007c7876fdbd43c")
        || !matches(0x1fbae, 4, "d3df7f0d34f02070fec81ffbad9a42fb8db973fa596356bf3e6ec16cd63be3ab")
        || !matches(0x40574, 12, "0c676a12208e4a1fe7a8a84a202c655eb7674a5a63cb2bcf5259e0cf67944e49")
        || !matches(0x222c0, 12, "bf6ba02a13452012285da2d42206886fe60363e05819d4ce8c7c7f4d3dd4d1c9")
        || !matches(0x223aa, 16, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        result.error = "Deuteros post-credit input gate lacks its owned caller or code"; return result;
    }
    const auto input = memory.read_linear_range(0x1ffd4, 2);
    if (!input || !memory.read_linear_range(0x222be, 1)) {
        result.error = "Deuteros post-credit input state is unowned"; return result;
    }
    const auto word = static_cast<std::uint16_t>((std::uint16_t{(*input)[0]} << 8U) | (*input)[1]);
    if ((word & 1U) == 0) {
        const auto applied = memory.apply({"deuteros-callback-post-text-input-"
            + std::to_string(previous.generation), true, {{1,
                {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
    }
    result.checkpoint.generation = previous.generation;
    result.checkpoint.input_word = word;
    result.checkpoint.stop_before_address = (word & 1U) ? 0x222ccU : (word & 2U) ? 0x223bcU : 0x223f0U;
    result.checkpoint.eon_applied = true; result.accepted = true;
    return result;
}

} // namespace eon
