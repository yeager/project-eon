#pragma once

#include "engine/deuteros_amiga_callback_action_input_return_eon.hpp"
#include "engine/deuteros_amiga_callback_post_text_input_eon.hpp"

namespace eon {

struct DeuterosAmigaHoverHighlightEonCheckpoint {
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t descriptor_row = 0, stream = 0, cursor = 0, stop_before_address = 0;
    std::uint16_t flags_before = 0, flags_after = 0, blank_count = 0;
    bool eon_applied = false, original_execution_observed = false;
};

struct DeuterosAmigaHoverHighlightEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaHoverHighlightEonCheckpoint checkpoint;
};

// Changed, nonzero hit-map selections call $3fbf8 with D0=$42,D1=4,
// then dispatch stream 1. This particular stream contains only spaces.
namespace deuteros_hover_highlight_detail {
struct Boundary {
    std::uint64_t generation;
    std::uint32_t stop_before_address;
    bool admitted;
};

[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance(
    const Boundary previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaHoverHighlightEonResult result;
    const auto flags = read(memory, 0x3f7be, 2);
    const bool upper = selection.branch == DeuterosAmigaTitleHitMapBranch::upper;
    const bool earth_secondary = !upper && selection.selector_index == 0x56
        && selection.selector_identity == 0xf4 && selection.dispatch_target == 0x332f4
        && selection.selector_identity_write_instruction_address == 0x2265e;
    const auto caller = upper ? 0x22468U : 0x22568U;
    if (!previous.admitted || previous.stop_before_address != 0x223f0 || !previous.generation
        || previous.generation != graphics.generation || !selection.sequence
        || !selection.selector_changed || !selection.selector_identity
        || selection.stop_before_address != (earth_secondary ? 0x22484U : upper ? 0x2247eU : 0x2257aU)
        || read(memory, 0x22292, 4) != selection.selector_identity
        || read(memory, 0x3f752, 1) != 0 || !flags
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || (earth_secondary && (!matches(memory, 0x2265e, 10,
                "51cb005403061d9cba834a4b948fb18acf04010c8a2d8a77d04b55fd1fc1b5b1")
            || !matches(memory, 0x22484, 8,
                "596e3b08acbe94bbe512d87ca7aeb9e8eb686af82c891c5a0e4dd1c4fcdbe3c3")))
        || (!earth_secondary && !matches(memory, caller, upper ? 0x24 : 0x1c, upper
            ? "3bb22c9bc92401cd96f0028953a5cf60ef97e110672f17b4e943688a82776035"
            : "1dfb44ccb602541e2bb7d04a2901895af48119a4c8f517cd62ec777b1c6250ee"))
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3fb96, 14, "4db9ad64c4a64f6be4e169c230e18da896004a17910a7a2ae69c921607e9cf91")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(memory, 0x1fbe6, 8, "bf29f469ea5c1961f937bbf8e9004a581799f25a6ee64742304bf3f499de263e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")) {
        result.error = "Deuteros hover highlight lacks owned selection, code or display";
        return result;
    }
    const auto entry = read(memory, 0x1c484, 2);
    const auto row = memory.read_linear_range(0x3fb96, 14);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!entry || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*entry) != 0x1c7c3
        || !row || ((*row)[0] & 0x80U) || !bg) {
        result.error = "Deuteros hover highlight table or descriptor is unowned";
        return result;
    }
    const auto column = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    if (!column || !line || *line >= 0x31U || *column + 30U > 0x28U) {
        result.error = "Deuteros hover highlight cursor is unsupported";
        return result;
    }
    const auto offset = *line * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset + 7U * 0x28U + 30U > 0x1f40U) {
        result.error = "Deuteros hover highlight exceeds the owned display";
        return result;
    }
    NativeRuntimeEffectBatch effects{"deuteros-hover-highlight-" + std::to_string(previous.generation)
        + "-" + std::to_string(selection.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x3f7be, MemoryTransferElementWidth::word, *flags | 4U);
    for (std::uint32_t i = 0; i < row->size(); ++i)
        add(0x3f7deU + i, MemoryTransferElementWidth::byte, (*row)[i]);
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    for (std::uint32_t x = 0; x < 30; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros hover highlight pixels are unowned"; return result;
                }
                add(address, MemoryTransferElementWidth::byte, (*bg)[plane * 2U + 1U]);
            }
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    const auto advanced = next.apply({effects.id + "-advance", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor + 30U}}});
    if (!advanced.accepted) { result.error = advanced.error; return result; }
    const auto final = next.apply({effects.id + "-final", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, cursor}}});
    if (!final.accepted) { result.error = final.error; return result; }
    memory = std::move(next);
    result.checkpoint = {previous.generation, selection.sequence, 0x3fb96, 0x1c7c3,
        cursor, 0x2248c, static_cast<std::uint16_t>(*flags), static_cast<std::uint16_t>(*flags | 4U),
        30, true, false};
    result.accepted = true;
    return result;
}
} // namespace deuteros_hover_highlight_detail

// A changed zero identity skips $3fc06 and enters $22492 directly.
// Stream one clears the label rectangle. The following index-zero
// stream terminates immediately and no descriptor row is copied.
[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_hover_clear(const DeuterosAmigaActionInputReturnEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaHoverHighlightEonResult result;
    const bool upper = selection.branch == DeuterosAmigaTitleHitMapBranch::upper;
    result.error = "Deuteros hover clear lacks its owned zero selector";
    if (!previous.eon_applied || !previous.selector_resumed || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation
        || previous.stop_before_address != 0x223f0 || !selection.sequence
        || !selection.selector_changed || selection.selector_identity != 0
        || selection.stop_before_address != 0x22486 || read(memory, 0x22292, 4) != 0
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || !(matches(memory, upper ? 0x22476U : 0x22576U, 0x1cU, upper
                ? "c0fc45736423d79aa0b9ad29965c9bc5327d12a77e3a193ff0f0c2b0101efe4e"
                : "4f71610e0b1c8ea8d03ab42fdb9aa5a4c130c3a89e8249cbbfe8549886da60e8")
            || matches(memory, upper ? 0x22476U : 0x22576U, 0x1cU, upper
                ? "20b4b7b5d4731a447e6b7b2d88bbf30b715d2a0943af479af15079309a462879"
                : "a15ea130de0350aaa8dc47a1250dc573105bc8ec405e2d994307e8b5a417d7b2"))
        || !(matches(memory, 0x22492, 0x1c, "a1295502b1cfe8b0b12e666804b0503b9d0f6e828a4c6e10b8b57903f7addb21")
            || matches(memory, 0x22492, 0x1c, "7bcb555228f90768dacbe9cc23e67a1e8a4f6480f941e91945e41b12fa228a1b"))
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3"))
        return result;
    const auto one = read(memory, 0x1c484, 2), zero = read(memory, 0x1c482, 2);
    if (!one || !zero || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*one) != 0x1c7c3
        || static_cast<std::int64_t>(0x1c482) + static_cast<std::int16_t>(*zero) != 0x1c7c2
        || read(memory, 0x1c7c2, 1) != 0) return result;
    // Reuse the same bounded rectangle renderer without a descriptor copy.
    const auto col = read(memory, 0x1c7c4, 1), line = read(memory, 0x1c7c5, 1);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    if (!col || !line || !bg || *line >= 0x31 || *col + 30U > 0x28) return result;
    const auto offset = *line * 0xa0U + *col;
    const auto cursor = (graphics.display_base & 0xffff0000U) | ((graphics.display_base + offset) & 0xffffU);
    if (cursor != graphics.display_base + offset || offset + 7U * 0x28U + 30U > 0x1f40U) return result;
    NativeRuntimeEffectBatch effects{"deuteros-hover-clear-" + std::to_string(previous.generation)
        + "-" + std::to_string(selection.sequence), true, {}};
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f974, MemoryTransferElementWidth::longword, cursor);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    for (std::uint32_t x = 0; x < 30; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto at = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return result;
                add(at, MemoryTransferElementWidth::byte, (*bg)[plane * 2U + 1U]);
            }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.checkpoint = {previous.generation, selection.sequence, 0, 0x1c7c2, cursor, 0x2249a,
        0, 0, 30, true, false};
    result.accepted = true; result.error.clear();
    return result;
}

[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_hover_highlight(
    const DeuterosAmigaActionInputReturnEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance(
        {previous.generation, previous.stop_before_address,
            previous.eon_applied && previous.selector_resumed && !previous.original_execution_observed},
        selection, graphics, memory);
}

[[nodiscard]] inline DeuterosAmigaHoverHighlightEonResult
advance_deuteros_amiga_hover_highlight(
    const DeuterosAmigaCallbackPostTextInputEonCheckpoint& previous,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    return deuteros_hover_highlight_detail::advance(
        {previous.generation, previous.stop_before_address,
            previous.eon_applied && !previous.original_execution_observed && !(previous.input_word & 3U)},
        selection, graphics, memory);
}
} // namespace eon
