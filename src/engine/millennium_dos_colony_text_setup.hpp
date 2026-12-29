#pragma once

#include "engine/millennium_dos_colony_list_service.hpp"
#include "engine/millennium_dos_int93_text_session.hpp"
#include "engine/millennium_dos_mcga_analysis_text.hpp"

namespace eon {

// Service only the F2 list's colour or position call. Indexed text
// rendering remains pending at $72f3/$0666.
[[nodiscard]] inline std::optional<NativeRuntimeEffectBatch>
plan_millennium_dos_colony_text_setup(std::span<const std::uint8_t> game,
    std::span<const std::uint8_t> driver, const NativeRuntimeMemory& memory,
    const MillenniumDosColonyListCursor& cursor, std::uint16_t driver_segment,
    const MillenniumDosVirtualVgaEonCheckpoint* vga = nullptr) {
    using Phase = MillenniumDosColonyListPhase;
    const bool mcga = driver.size() == 1024 && vga;
    if (!cursor.generation || cursor.index >= cursor.count || !driver_segment
        || !detail::colony_list_source(game, memory, cursor.cs, cursor.count)
        || (!mcga && driver.size() != 2040) || to_hex(sha256(driver))
            != (mcga ? "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"
                     : "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20"))
        return std::nullopt;
    const bool color = cursor.phase == Phase::color && cursor.instruction == 0x72e1
        && cursor.target == 0x06c3 && cursor.ax == detail::colony_list_color(cursor.index);
    const bool position = cursor.phase == Phase::position && cursor.instruction == 0x72e5
        && cursor.target == 0x073c && cursor.ax == detail::colony_list_position(cursor.index);
    if (!color && !position) return std::nullopt;
    const auto byte = [&](std::uint16_t seg, unsigned at) {
        return memory.read_dos_owned_byte(seg, static_cast<std::uint16_t>(at));
    };
    if (byte(0, 0x024c) != 0 || byte(0, 0x024d) != 0
        || byte(0, 0x024e) != (driver_segment & 0xffU)
        || byte(0, 0x024f) != (driver_segment >> 8U) || byte(cursor.cs, 0xda05) != (mcga ? 1 : 4))
        return std::nullopt;
    if (mcga) {
        const auto step = step_millennium_dos_mcga_analysis_text(game, driver, memory, *vga,
            cursor.cs, driver_segment, color ? 4 : 3, cursor.ax);
        if (!step.accepted) return std::nullopt;
        return step.effects;
    }
    for (const auto& [start, count] : {std::pair{0x06c3U, 0x0cU}, {0x073cU, 0x42U},
             {0x04efU, 0x2aU}, {0x0131U, 13U}})
        for (unsigned i = 0; i < count; ++i)
            if (byte(cursor.cs, start + i) != game[start + i - 0x100U]) return std::nullopt;
    for (unsigned i = 0; i < 31; ++i) if (byte(driver_segment, i) != driver[i]) return std::nullopt;
    for (unsigned i = 0x27; i < 0x3b; ++i) if (byte(driver_segment, i) != driver[i]) return std::nullopt;
    try {
        MillenniumDosInt93TextSession session(driver, MillenniumDosTextDriverKind::ega6,
            {to_hex(sha256(driver)), driver_segment, driver_segment, 0});
        const unsigned handler = session.profile().handler_offsets[color ? 4 : 3];
        if (handler + 17U > driver.size()) return std::nullopt;
        for (unsigned i = 0; i < 17; ++i)
            if (byte(driver_segment, handler + i) != driver[handler + i]) return std::nullopt;
        const auto packed = detail::colony_list_position(cursor.index);
        const auto offset = static_cast<std::uint16_t>((packed >> 8U) * 640U + (packed & 0xffU) * 2U);
        const auto call = session.observe_call({1, driver_segment, static_cast<std::uint16_t>(handler),
            static_cast<std::uint8_t>(color ? 4 : 3), static_cast<std::uint8_t>(color ? cursor.ax : 0),
            static_cast<std::uint16_t>(position ? offset : 0)});
        NativeRuntimeEffectBatch effects{"colony-text-setup-" + std::to_string(memory.revision()), true, {}};
        const auto put = [&](std::uint16_t seg, std::uint16_t at, MemoryTransferElementWidth width,
                             std::uint16_t value) {
            effects.effects.push_back({effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
                NativeRuntimeByteOrder::little_endian, value});
        };
        if (color) put(cursor.cs, 0x011e, MemoryTransferElementWidth::byte, cursor.ax);
        for (const auto& write : call.writes)
            put(write.segment, write.offset, write.width_bytes == 1
                ? MemoryTransferElementWidth::byte : MemoryTransferElementWidth::word, write.value);
        return effects;
    } catch (const std::exception&) { return std::nullopt; }
}

} // namespace eon
