#pragma once

#include "data/sha256.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaPostLanguageDispatchEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t caller = 0x404f6;
    std::uint32_t dispatch_target = 0x1c7c3;
    std::uint32_t display_position = 0;
    std::uint32_t glyph_count = 0;
    std::uint32_t stop_before_address = 0x404fe;
    bool eon_completed = false;
    bool original_execution_observed = false;
};

struct DeuterosAmigaPostLanguageDispatchEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostLanguageDispatchEonCheckpoint checkpoint;
};

// $404f6 loads command 1, which resolves to $1c7c3 after a selected
// language copy or the selector-1 exit without a copy.
[[nodiscard]] inline DeuterosAmigaPostLanguageDispatchEonResult
advance_deuteros_amiga_post_language_dispatch(
    const DeuterosAmigaTrackdiskEonCheckpoint& disk,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaPostLanguageDispatchEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    const auto word = [&memory](std::uint32_t address) -> std::optional<std::uint16_t> {
        const auto bytes = memory.read_linear_range(address, 2);
        if (!bytes) return std::nullopt;
        return static_cast<std::uint16_t>((std::uint16_t{(*bytes)[0]} << 8U) | (*bytes)[1]);
    };
    const auto longword = [&memory](std::uint32_t address) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, 4);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto mode = memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98e});
    const auto copy_hash = disk.title_load_copy_source_address == 0x26cc0
        ? "8a52f3c9e825611e2e62d7c441942c9834eafb756521a35972b30e56f680df93"
        : "b6885b91b1d9b55a7ad3484afc1ab655b9efe49a74a72d55f2edb86be9065626";
    // Selector 1 executes RTS without the $2880-byte transfer. The
    // pre-existing English workspace must still match its original extent.
    const bool original_english = disk.title_load_selector_value == 1
        && (disk.title_load_selector_eon_read || disk.title_load_selector_observed)
        && disk.title_load_media_staged_by_eon
        && !disk.title_load_original_doio_payload_observed
        && !disk.title_load_copy_staged_by_eon && !disk.title_load_original_copy_observed
        && disk.title_load_copy_source_address == 0 && disk.title_load_copy_destination_address == 0
        && disk.title_load_copy_bytes == 0 && disk.title_load_copy_sha256.empty()
        && matches(0x1c482, 0x2880,
            "d4e326ca31eb31ddeebbae80aa3e4c8e42cc1b2419f68846760daa796d048d2b");
    const bool selected_copy = (disk.title_load_selector_value == 2 || disk.title_load_selector_value == 3)
        && disk.title_load_copy_staged_by_eon && !disk.title_load_original_copy_observed
        && disk.title_load_copy_source_address == (disk.title_load_selector_value == 2 ? 0x26cc0U : 0x29540U)
        && disk.title_load_copy_destination_address == 0x1c482
        && disk.title_load_copy_bytes == 0x2880 && disk.title_load_copy_sha256 == copy_hash
        && matches(0x1c482, 0x2880, copy_hash)
        && matches(disk.title_load_copy_source_address, 0x2880, copy_hash);
    if (!disk.generation || disk.generation != graphics.generation
        || (!original_english && !selected_copy)
        || !matches(0x404f6, 8, "596e3b08acbe94bbe512d87ca7aeb9e8eb686af82c891c5a0e4dd1c4fcdbe3c3")
        || !matches(0x1fb9a, 24, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(0x1fa00, 236, "9f3ee558ee309d4f8b5f73ee11ac085fa9d11510c7536180ee515f40b01546ef")
        || !matches(0x1fb00, 58, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(0x1f9b8, 26, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(0x1f9d2, 26, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(0x1fe3c, 24, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(0x1fc22, 122, "14bad66df34c5d4200afe7ba9cef8ac114afaf31d9be133d428c1af727c0fe89")
        || !matches(0x1c7c3, 14, "86e5524f861b09c722b4e7e84b942d3a6841674b636b730a75fefc2d66f2afa3")
        || longword(0x1f97c) != std::optional<std::uint32_t>{0x1c482}
        || word(0x1c484) != std::optional<std::uint16_t>{0x0341}
        || longword(0x1f168) != std::optional{graphics.display_base}
        || graphics.display_byte_count != 0x7d00 || !mode || *mode
        || !matches(0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(0x1f8ec, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")
        || !matches(0x1f964, 8, "12a3ae445661ce5dee78d0650d33362dec29c4f82af05e7e57fb595bbbacf0ca"))
        return reject("Deuteros post-language dispatch lacks its owned language state, code or display");

    // $16 selects row 1, column 0. $11/$10 select background/foreground
    // masks. $12 $1e $20 writes thirty spaces. The second $16 resets the
    // cursor to the same position, then the zero terminator returns.
    const auto position = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 0xa0U) & 0xffffU);
    if (position < graphics.display_base
        || static_cast<std::uint64_t>(position) + 7U * 0x28U + 3U * 0x1f40U + 30U
            > static_cast<std::uint64_t>(graphics.display_base) + graphics.display_byte_count
        || !memory.read_linear_range(position, 30))
        return reject("Deuteros post-language display position is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-post-language-dispatch-"
        + std::to_string(disk.generation), true, {}};
    for (std::uint32_t column = 0; column < 30; ++column)
        for (std::uint32_t row = 0; row < 8; ++row)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = position + column + row * 0x28U + plane * 0x1f40U;
                if (!memory.read_byte({NativeRuntimeAddressSpace::linear, std::nullopt, address}))
                    return reject("Deuteros post-language display byte is unowned");
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
            }
    const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f98c, MemoryTransferElementWidth::byte, 0);
    add(0x1f96c, MemoryTransferElementWidth::longword, 0x1f964);
    add(0x1f970, MemoryTransferElementWidth::longword, 0x1f8ec);
    add(0x1f974, MemoryTransferElementWidth::longword, position);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject("Deuteros post-language effects were rejected");
    result.checkpoint.generation = disk.generation;
    result.checkpoint.display_position = position;
    result.checkpoint.glyph_count = 30;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
