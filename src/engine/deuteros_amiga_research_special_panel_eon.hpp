#pragma once

#include "engine/deuteros_amiga_research_special_service_prefix_eon.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"

namespace eon {

struct DeuterosResearchSpecialPanelEon {
    bool accepted = false, original_execution_observed = false, display_pending = false;
    std::string error;
    std::uint32_t project = 0, message = 0, destination = 0;
    std::uint32_t byte_count = 0, stop_before_address = 0;
};

// $37dae calls $2daa4 with the same index-five rectangle used by the
// News Bulletins panel. Its record has no optional drawing calls. The
// $37dcc continuation starts a separate library/service sequence.
[[nodiscard]] inline DeuterosResearchSpecialPanelEon
advance_deuteros_research_special_panel(
    const DeuterosResearchSpecialServicePrefixEon& prefix,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialPanelEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!prefix.accepted || prefix.original_execution_observed || prefix.stop_before_address != 0x37dc6
        || (prefix.project != 13 && prefix.project != 25)
        || prefix.message != (prefix.project == 13 ? 7U : 3U)
        || prefix.display_pending != (prefix.project == 25)
        || read(memory, 0x1c168, 2) != prefix.message || read(memory, 0x1be86, 1) != 9
        || read(memory, 0x22d34, 2) != 0x13 || !graphics.generation
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || !matches(memory, 0x37dc6, 6, "dd935d9e6aa3586db51c73fb4bafc73cd40917eef9b82f937af38b3a100e9154")
        || !matches(memory, 0x2daa4, 0x9c, "fad698a1b7931315d7b0adefd35c7c3884860fe4746a80fc4166b0d50791a1ed")
        || !matches(memory, 0x2d688, 12, "b3d50eaf8bd12ed6fecf5b03a57afeeca55eec1f63cfe53076a32f6c327ee68f")
        || !matches(memory, 0x2dbd4, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3"))
        return reject("Deuteros special Research panel lacks its owned caller, source or display");
    const auto planes = memory.read_linear_range(0x2dbd4, 4);
    if (!planes) return reject("Deuteros special Research panel planes are unowned");
    constexpr std::uint32_t offset = 16U * 0x28U + 6U, width = 0x22, height = 0xa8;
    if (offset + (height - 1U) * 0x28U + width > 0x1f40U)
        return reject("Deuteros special Research panel exceeds the display");
    NativeRuntimeEffectBatch batch{"deuteros-research-special-panel-" + std::to_string(graphics.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    batch.effects.reserve(width * height * 4U + 1U);
    const auto add = [&batch](std::uint32_t address, Width width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f970, Width::longword, 0x1f8ec);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t y = 0; y < height; ++y)
            for (std::uint32_t x = 0; x < width; ++x) {
                const auto address = graphics.display_base + offset + y * 0x28U + x + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1))
                    return reject("Deuteros special Research panel destination is unowned");
                add(address, Width::byte, (*planes)[plane]);
            }
    const auto applied = memory.apply(batch);
    if (!applied.accepted) return reject(applied.error);
    result.project = prefix.project; result.message = prefix.message;
    result.display_pending = prefix.display_pending;
    result.destination = graphics.display_base + offset;
    result.byte_count = width * height * 4U;
    result.stop_before_address = 0x37dcc; result.accepted = true;
    return result;
}

} // namespace eon
