#pragma once

#include "engine/deuteros_amiga_earth_city_input_gate_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include <tuple>

namespace eon {

struct DeuterosAmigaEarthCityGraphicsServiceEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaEarthCityInputGateEonResult resumed;
    bool eon_sprite_updated = false, original_graphics_return_observed = false;
};

// $20238 activates the title sprite when its flag is clear. The ROM
// ChangeSprite call is represented by the existing bounded Eon graphics
// capability. Only its virtual sprite update is admitted here.
namespace deuteros_title_graphics_service_detail {
[[nodiscard]] inline DeuterosAmigaEarthCityGraphicsServiceEonResult
advance(
    const DeuterosAmigaEarthCityInputGateEonResult& gate,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory,
    std::uint32_t expected_mode, bool clear_input_gate) {
    DeuterosAmigaEarthCityGraphicsServiceEonResult result;
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto read = [&memory](std::uint32_t address, std::size_t count) -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto& g = graphics.checkpoint();
    const auto input = read(0x1ffd4, 2), bypass = read(0x1ee16, 1);
    const auto mode = read(0x1be86, 1), value = read(0x19d48, 1), detail = read(0x19d1a, 1);
    const auto cached_value = read(0x1be88, 4), cached_detail = read(0x1be8c, 4);
    if (!gate.accepted || !gate.eon_applied || gate.original_execution_observed || !gate.generation
        || gate.generation != g.generation || gate.boundary != DeuterosAmigaEarthCityInputBoundary::graphics_service
        || gate.stop_before_address != 0x20238 || !input || *input != gate.input_word || (*input & 3U)
        || !bypass || read(0x222be, 1) != 0 || read(0x1ffd8, 1) != 0
        || mode != expected_mode || !value || !detail || !cached_value || !cached_detail
        || *cached_value != (0x80000000U | *value)
        || *cached_detail != 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U)
        || read(0x12fec, 4) != g.library_token || g.title_sprite_descriptor != 0x1ffda
        || g.title_sprite_image_address != 0x1ffe6
        || !matches(0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
        || !matches(0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd")
        || !matches(0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || !matches(0x200fa, 0x1c, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
        || !matches(0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")
        || !matches(0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24")) {
        const auto describe = [](const std::optional<std::uint32_t>& value) {
            return value ? std::to_string(*value) : std::string("unowned");
        };
        result.error = "Deuteros Earth City graphics service lacks its owned gate, cache or source"
            + std::string(" gate=") + std::to_string(static_cast<unsigned>(gate.boundary))
            + " stop=" + std::to_string(gate.stop_before_address)
            + " generation=" + std::to_string(gate.generation) + "/" + std::to_string(g.generation)
            + " input=" + describe(input) + "/" + std::to_string(gate.input_word)
            + " bypass=" + describe(bypass) + " gate_byte=" + describe(read(0x222be, 1))
            + " sprite_flag=" + describe(read(0x1ffd8, 1))
            + " mode=" + describe(mode) + " value=" + describe(value) + " detail=" + describe(detail)
            + " cache=" + describe(cached_value) + "/" + describe(cached_detail)
            + " library=" + describe(read(0x12fec, 4)) + "/" + std::to_string(g.library_token)
            + " descriptor=" + std::to_string(g.title_sprite_descriptor)
            + " image=" + std::to_string(g.title_sprite_image_address);
        for (const auto& [address, size, hash] : {
            std::tuple<std::uint32_t, std::size_t, std::string_view>{0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379"},
            {0x20238, 0x26, "197bd1cfa04de53069f1521f9cdcedab3f9d35ac9341efb2493f69ecfd84c2fd"},
            {0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f"},
            {0x200fa, 0x1c, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40"},
            {0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3"},
            {0x223aa, 0x10, "a8623ed11212fc61e33ea8c6e28db7849a24258843d428661906978441ce7a24"}}) {
            if (!matches(address, size, hash)) result.error += " source_mismatch=" + std::to_string(address);
        }
        return result;
    }
    const auto x = g.title_sprite_x, y = g.title_sprite_y;
    auto next = memory;
    auto next_graphics = graphics;
    const auto applied = next.apply({"deuteros-earth-city-graphics-"
        + std::to_string(gate.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x1ffe6},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    try {
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6, g.library_token, next)
            || !next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda, x, y, g.library_token, next)) {
            result.error = "Deuteros Earth City sprite is outside the owned graphics subset";
            return result;
        }
        next_graphics.advance_title_sprite_control_eon(next);
        if (!next_graphics.advance_title_sprite_list_eon(next)) {
            result.error = "Deuteros Earth City sprite list is outside the owned graphics subset";
            return result;
        }
    } catch (const std::exception& error) { result.error = error.what(); return result; }
    NativeRuntimeEffectBatch cleanup{"deuteros-title-graphics-return-"
        + std::to_string(gate.generation) + "-" + std::to_string(memory.revision()), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0}}};
    if (clear_input_gate) cleanup.effects.push_back({2,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    const auto cleared = next.apply(cleanup);
    if (!cleared.accepted) { result.error = cleared.error; return result; }
    result.resumed = gate;
    result.resumed.boundary = (*input & 2U) ? DeuterosAmigaEarthCityInputBoundary::action
                                          : DeuterosAmigaEarthCityInputBoundary::selector;
    result.resumed.stop_before_address = (*input & 2U) ? 0x223bcU : 0x223f0U;
    result.eon_sprite_updated = true;
    memory = std::move(next);
    graphics = std::move(next_graphics);
    result.accepted = true;
    return result;
}
} // namespace deuteros_title_graphics_service_detail

[[nodiscard]] inline DeuterosAmigaEarthCityGraphicsServiceEonResult
advance_deuteros_amiga_earth_city_graphics_service(
    const DeuterosAmigaEarthCityInputGateEonResult& gate,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    return deuteros_title_graphics_service_detail::advance(gate, graphics, memory, 1, true);
}

} // namespace eon
