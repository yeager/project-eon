#pragma once

#include "engine/millennium_dos_post_gx_table_call_eon.hpp"
#include "data/sha256.hpp"

namespace eon {

struct MillenniumDosResourcePanelPlan {
    struct Row {
        std::uint16_t index = 0, offset = 0, size = 0, label_position = 0, number_position = 0;
        std::uint16_t value = 0, label_value = 0, extra_position = 0;
        std::string_view key;
    };
    bool accepted = false;
    std::string error;
    std::array<std::uint16_t, 2> graphics{0x0d, 0x70};
    bool second_graphic = false;
    std::array<std::uint16_t, 15> values{};
    std::array<Row, 15> rows{};
    std::uint16_t record = 0;
};

// $8180 hides the cursor, selects the resource hit table and draws GX $0d.
// $819f tests record+$2b before the optional $70 graphic. The subsequent
// $7c2c loop uses bank indices $e1..$ef and record words at +$5e.
// This plans the source operations, without changing game state or simulating
// resource production. Rendering must execute each call in source order.
[[nodiscard]] inline MillenniumDosResourcePanelPlan plan_millennium_dos_resource_panel(
    std::span<const std::uint8_t> game, std::span<const std::uint8_t> bank,
    std::span<const std::uint8_t> gx, const NativeRuntimeMemory& memory,
    const MillenniumDosPostGxSequenceCheckpoint& prior) {
    MillenniumDosResourcePanelPlan out;
    out.error = "Resource panel requires the owned base dispatch and original sources";
    if (!prior.generation || !prior.game_segment || !prior.eon_owned
        || prior.original_execution_observed || prior.cx != 0x8180
        || !((!prior.map_navigation && prior.next_instruction == 0x76e8 && prior.next_target == 0x8180)
            || (prior.map_navigation && prior.map_resource_panel))
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || bank.size() != 12494 || to_hex(sha256(bank))
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || gx.size() != 312748 || to_hex(sha256(gx))
            != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f") return out;
    out.error = "Resource code ownership differs";
    const auto byte = [&](unsigned at) -> std::optional<std::uint8_t> {
        if (at > 0xffffU) return std::nullopt;
        return memory.read_dos_owned_byte(prior.game_segment, static_cast<std::uint16_t>(at));
    };
    const auto word = [&](unsigned at) -> std::optional<std::uint16_t> {
        const auto lo = byte(at), hi = byte(at + 1U);
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    for (const auto& [start, count] : {std::pair{0x76e8U, 2U}, {0x8180U, 0xb3U},
             {0x7c2cU, 0x38U}, {0x5b1fU, 0x1bU}, {0x30e7U, 0x10U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(start + i) != game[start - 0x100U + i]) return out;
    out.error = "Resource record state differs";
    const auto record = word(0xda20), bank_segment = word(0x0116);
    if (!record || !*record || !bank_segment || !*bank_segment || byte(0xda05) != 4
        || byte(0x07d8) != 0 || (word(0x75aa) != 0x8180 && word(0x75aa) != 0x8233
            && word(0x75aa) != 0x833c) || (prior.map_resource_panel && word(0x75a6) != 0x30e7)
        || word(0x105c) != 180
        || *record > 0xff80U) return out;
    out.error = "Resource row ownership differs";
    const auto optional = byte(*record + 0x2bU);
    if (!optional) return out;
    constexpr std::array<std::string_view, 15> keys{
        "hydrogen", "oxygen", "water", "nitrogen", "methane", "sulphur", "titanium",
        "aluminium", "copper", "silica", "iron", "silver", "chromium", "platinum", "uranium"};
    for (unsigned i = 0; i < 15; ++i) {
        const auto value = byte(*record + 0x5eU + i * 2U);
        const auto high = byte(*record + 0x5fU + i * 2U);
        const auto label_value = word(*record + 0x3eU + i * 2U);
        const unsigned id = 0xe1U + i, ptr = id * 2U;
        const auto lo = memory.read_dos_owned_byte(*bank_segment, static_cast<std::uint16_t>(ptr));
        const auto hi = memory.read_dos_owned_byte(*bank_segment, static_cast<std::uint16_t>(ptr + 1U));
        if (!value || !high || !label_value || !lo || !hi || *lo != bank[ptr] || *hi != bank[ptr + 1U]) return out;
        const unsigned offset = bank[ptr] | (static_cast<unsigned>(bank[ptr + 1U]) << 8U);
        if (offset >= bank.size()) return out;
        unsigned end = offset;
        while (end < bank.size() && end - offset < 32U && bank[end]) {
            if (bank[end] < 32 || bank[end] > 126) return out;
            ++end;
        }
        if (end >= bank.size() || end - offset >= 32U) return out;
        for (unsigned at = offset; at <= end; ++at)
            if (memory.read_dos_owned_byte(*bank_segment, static_cast<std::uint16_t>(at)) != bank[at])
                return out;
        out.values[i] = static_cast<std::uint16_t>(*value | (static_cast<unsigned>(*high) << 8U));
        const auto position = static_cast<std::uint16_t>(((6U + i) << 8U) | 0x14U);
        out.rows[i] = {static_cast<std::uint16_t>(id), static_cast<std::uint16_t>(offset),
            static_cast<std::uint16_t>(end - offset), position,
            static_cast<std::uint16_t>(position + 0x0aU), out.values[i], *label_value,
            static_cast<std::uint16_t>(((6U + i) << 8U) | 0x23U), keys[i]};
    }
    // Both graphics use the $55b0 six-byte descriptor table.
    for (const auto index : {0x0dU, 0x70U}) {
        const unsigned desc = 0x55b0U + index * 6U, entry = 0x4bd3cU + index * 12U;
        for (unsigned i = 0; i < 6; ++i)
            if (byte(desc + i) != game[desc - 0x100U + i]) return out;
        const std::uint32_t at = gx[entry] | (static_cast<std::uint32_t>(gx[entry + 1U]) << 8U)
            | (static_cast<std::uint32_t>(gx[entry + 2U]) << 16U)
            | (static_cast<std::uint32_t>(gx[entry + 3U]) << 24U);
        if (at > gx.size() - 28U || gx[at + 4U] != 2) return out;
    }
    out.record = *record;
    out.second_graphic = *optional != 0;
    out.accepted = true;
    out.error.clear();
    return out;
}

} // namespace eon
