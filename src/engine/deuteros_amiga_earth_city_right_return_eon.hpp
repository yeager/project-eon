#pragma once

#include "engine/deuteros_amiga_earth_city_dispatch_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_response_queue_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosAmigaEarthCityRightReturn {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    bool eon_graphics_completed = false, original_execution_observed = false;
};

// $223dc's zero action pointer selects $36a8c. Apply the same bounded
// graphics subset used by the title fallback, then inspect the live word
// at the pointer in $1301a. A set bit reaches $36aa2, not an exit.
namespace deuteros_right_fallback_detail {
template<class Dispatch>
[[nodiscard]] inline DeuterosAmigaEarthCityRightReturn
advance(const Dispatch& dispatch,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityRightReturn result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const auto read = [&memory](std::uint32_t address, std::size_t count)
        -> std::optional<std::uint32_t> {
        const auto bytes = memory.read_linear_range(address, count);
        if (!bytes) return std::nullopt;
        std::uint32_t value = 0;
        for (const auto byte : *bytes) value = (value << 8U) | byte;
        return value;
    };
    const auto matches = [&memory](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    const auto& g = graphics.checkpoint();
    if (!dispatch.accepted || !dispatch.action_pending || dispatch.original_execution_observed
        || !dispatch.generation || !dispatch.host_event_count || dispatch.generation != g.generation
        || dispatch.action_target != 0x36a8c || dispatch.action_return != 0x223de
        || dispatch.stop_before_address != 0x223dc || !(read(0x1ffd4, 2).value_or(0) & 2U)
        || read(0x222a2, 4) != 0 || !g.title_sprite_allocated
        || g.title_sprite_descriptor != 0x1ffda || !g.library_token
        || read(0x12fec, 4) != g.library_token || read(0x2008e, 4) != 0x1ffe6
        || !matches(0x223bc, 0x24, "7d3189081e6e09cfa0e61fb44a615dd7bab2a46425bcf26431d6e1fc827686d9")
        || !matches(0x36a8c, 0x16, "7664edfb827d2eef6b6b094ce0be56f47b9fe946bd7b273bb99302a07ef5f2c0")
        || !matches(0x201c4, 8, "ec215e085b86cbb9de3b4aa89a226ce7bf107d9f4af0153d3dfadddb6da12757")
        || !matches(0x201cc, 0x54, "b7dcb016d473eb9fd529c4a249d5e2d735e7beec6b550f3e9cf3dd898f9c1c7f")
        || !matches(0x200fa, 0x1c, "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
        || !matches(0x20118, 0xa8, "9b16e7cdc97495a1b52656d49c7a3612e7e1617ce88996e2c5e7138e3f183ec3")
        || !matches(0x200dc, 0x1e, "6e36c860c280c651947ad0ea6ef868759fbc7bfac67d89af219135e4751e6e6f")
        || !matches(0x2021a, 4, "7abfb904cbd3af3d8cdf7685cf314e5f92cfb9cd1a9e72899967c7856d866b8f"))
        return reject("Earth City fallback lacks its owned caller or graphics state");
    const auto source = memory.read_linear_range(0x201c4, 8);
    if (!source) return reject("Earth City fallback position is unowned");
    auto next = memory;
    auto next_graphics = graphics;
    const auto apply_words = [&](std::string suffix,
        const std::vector<std::pair<std::uint32_t, std::uint16_t>>& words) {
        NativeRuntimeEffectBatch batch{"deuteros-earth-city-right-" + std::to_string(dispatch.generation)
            + "-" + std::to_string(dispatch.host_event_count) + "-" + suffix, true, {}};
        for (const auto& [address, value] : words)
            batch.effects.push_back({batch.effects.size() + 1U,
                {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, value});
        return next.apply(batch).accepted;
    };
    try {
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6, g.library_token, next))
            return reject("Earth City fallback ChangeSprite is unsupported");
        std::vector<std::pair<std::uint32_t, std::uint16_t>> words;
        constexpr std::array<std::uint32_t, 4> addresses{0x1ffca, 0x1ffcc, 0x1ffd0, 0x1ffd2};
        const auto bounds = deuteros_amiga_sprite_bound_words(*source);
        if (!bounds) return reject("Earth City fallback bounds are unavailable");
        for (std::size_t i = 0; i < bounds->size(); ++i)
            words.emplace_back(addresses[i], (*bounds)[i]);
        words.emplace_back(0x1ee12, 0xffff);
        words.emplace_back(0x1ee10, 0xffff);
        if (!apply_words("bounds", words)) return reject("Earth City fallback bounds are unavailable");
        for (unsigned pass = 0; pass < 2; ++pass) {
            if (pass && !apply_words("positive", {{0x1ee12, 1}, {0x1ee10, 1}}))
                return reject("Earth City fallback delta is unavailable");
            const auto select = [](std::uint16_t current, std::uint16_t delta,
                std::uint16_t lower, std::uint16_t upper) {
                const auto sum = static_cast<std::uint16_t>(current + delta);
                if (static_cast<std::int16_t>(delta) < 0)
                    return static_cast<std::int16_t>(sum) < 0 || sum < lower ? lower : sum;
                return sum < upper ? sum : upper;
            };
            const auto word = [&next](std::uint32_t address) -> std::optional<std::uint16_t> {
                const auto bytes = next.read_linear_range(address, 2);
                if (!bytes) return std::nullopt;
                return static_cast<std::uint16_t>((std::uint16_t{(*bytes)[0]} << 8U) | (*bytes)[1]);
            };
            const auto x = word(0x1ffc8), y = word(0x1ffce), dx = word(0x1ee10), dy = word(0x1ee12);
            const auto xl = word(0x1ffca), xu = word(0x1ffcc), yl = word(0x1ffd0), yu = word(0x1ffd2);
            if (!x || !y || !dx || !dy || !xl || !xu || !yl || !yu)
                return reject("Earth City fallback position is unavailable");
            const auto sx = select(*x, *dx, *xl, *xu), sy = select(*y, *dy, *yl, *yu);
            if (!apply_words("position-" + std::to_string(pass), {{0x1ffc8, sx}, {0x1ffce, sy}})
                || !next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda,
                    static_cast<std::uint16_t>(sx - 0x10U) >> 1U,
                    static_cast<std::uint16_t>(sy - 6U), g.library_token, next))
                return reject("Earth City fallback MoveSprite is unsupported");
            next_graphics.advance_title_sprite_control_eon(next);
            if (!next_graphics.advance_title_sprite_list_eon(next))
                return reject("Earth City fallback sprite list is unsupported");
        }
        const auto& moved = next_graphics.checkpoint();
        if (!next_graphics.reenter_title_change_sprite(0x1ffda, 0x1ffe6, g.library_token, next)
            || !next_graphics.reenter_title_move_sprite(0x12e12, 0x1ffda,
                moved.title_sprite_x, moved.title_sprite_y, g.library_token, next))
            return reject("Earth City fallback final sprite is unsupported");
        next_graphics.advance_title_sprite_control_eon(next);
        if (!next_graphics.advance_title_sprite_list_eon(next))
            return reject("Earth City fallback final list is unsupported");
    } catch (const std::exception& error) {
        result.error = error.what();
        return result;
    }
    const auto pointer = read(0x1301a, 4);
    if (!pointer || (*pointer & 1U)) return reject("Earth City fallback input pointer is unowned");
    const auto input = next.read_linear_range(*pointer, 2);
    if (!input) return reject("Earth City fallback input word is unowned");
    const auto word = static_cast<std::uint16_t>((std::uint16_t{(*input)[0]} << 8U) | (*input)[1]);
    result.generation = dispatch.generation;
    result.host_event_count = dispatch.host_event_count;
    result.stop_before_address = (word & 2U) ? 0x36aa2 : 0x223de;
    result.eon_graphics_completed = true;
    result.accepted = true;
    memory = std::move(next);
    graphics = std::move(next_graphics);
    return result;
}
} // namespace deuteros_right_fallback_detail

[[nodiscard]] inline DeuterosAmigaEarthCityRightReturn
advance_deuteros_amiga_earth_city_right_return(
    const DeuterosAmigaEarthCityDispatchEonResult& dispatch,
    DeuterosAmigaGraphicsEonCompatibilityService& graphics, NativeRuntimeMemory& memory) {
    return deuteros_right_fallback_detail::advance(dispatch, graphics, memory);
}

} // namespace eon
