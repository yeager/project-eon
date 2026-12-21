#pragma once

#include "engine/deuteros_amiga_research_disk_prompt_eon.hpp"

namespace eon {

struct DeuterosResearchDiskLoadEon {
    bool accepted = false, eon_read_completed = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, selector = 0, disk_offset = 0, destination = 0;
    std::uint32_t byte_count = 0, request_count = 0, stop_before_address = 0;
    std::uint32_t next_call_target = 0, next_call_return = 0;
};

// $37d74 draws panel 5, reads two $1600-byte blocks from the selected
// language's data-disk range, and returns to $37e1c. Stop at its text call.
// The disk remains borrowed and immutable. No original DoIO is observed.
[[nodiscard]] inline DeuterosResearchDiskLoadEon
advance_deuteros_research_disk_load(const DeuterosResearchSpecialResumeEon& previous,
    const DeuterosResearchDiskIdentityEon& identity, const DeuterosResearchMountedDiskEon& disk,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchDiskLoadEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto selector = read(memory, 0x12fd8, 2);
    if (!previous.accepted || previous.original_execution_observed || previous.stop_before_address != 0x37e18
        || (previous.project != 13 && previous.project != 25) || !identity.accepted || !identity.matched
        || !identity.eon_read_completed || identity.original_doio_observed || identity.original_input_observed
        || identity.signature != 0x8b632804 || identity.stop_before_address != 0x37d74 || !disk.data_disk()
        || read(memory, 0x206a8, 4) != identity.signature || !selector || *selector < 1 || *selector > 3
        || !graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base
        || read(memory, 0x206a0, 4) != 0x205e4 || read(memory, 0x206a4, 4) != 0x256c0
        || !matches(memory, 0x37e18, 4, "787e212bae1a8ab60449c9628402a89cb4516d419502e9028a37b7eff788df20")
        || !matches(memory, 0x37d74, 0x3a, "2ef89406641d7f66e44f4fb7bd75831bf586fa2519ca09a07b2231ccba92228b")
        || !matches(memory, 0x37e1c, 0x0c, "f7c71ae3118caebfa9e0981c809241db879560a6f403cc723b7599762d3754fe")
        || !matches(memory, 0x2daa4, 0x9c, "fad698a1b7931315d7b0adefd35c7c3884860fe4746a80fc4166b0d50791a1ed")
        || !matches(memory, 0x2d688, 12, "b3d50eaf8bd12ed6fecf5b03a57afeeca55eec1f63cfe53076a32f6c327ee68f")
        || !matches(memory, 0x2dbd4, 4, "df3f619804a92fdb4057192dc43dd748ea778adc52bc498ce80524c014b81119")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x208c0, 0x42, "6bc0de31806f123a36a080c68dae72f50f064f8e52094ddc3f481126f1a0730d")
        || !matches(memory, 0x208a4, 0x1c, "4567a7d0e0aa7885550613818ce3035b4d9260334d686a25f8982f00610af83c")
        || !matches(memory, 0x20902, 0x64, "0e1972c887f8c8f010c37f16ca77926e92a839d36f0b7fc741e43832158262a3")
        || !matches(memory, 0x207f0, 0x22, "f67b8ebc511a6b2916688759c5baccb008288a27c4d45d04b59c0789f7f4e687"))
        return reject("Deuteros Research disk load lacks its owned caller, disk or source");
    const auto offset = *selector == 1 ? 0x26800U : *selector == 2 ? 0x10800U : 0x13400U;
    constexpr std::array<std::string_view, 3> hashes{
        "05a4dea942cdf42673e117c4e65bdef1f07082213bfeabc3117e8841c55aec7e",
        "e2fbc0e9f610cea3ad0c01caf00d1bae8cf7131caf1769885ce32649eeb5f7f5",
        "c809a2f8f91085f11fe08443c470349acdb206fd3eb624a6684fd3bbdc570533"};
    const auto bytes = disk.range(offset, 0x2c00);
    const auto planes = memory.read_linear_range(0x2dbd4, 4);
    if (!bytes || to_hex(sha256(*bytes)) != hashes[*selector - 1U])
        return reject("Deuteros Research disk load source differs for selector " + std::to_string(*selector)
            + " sha256=" + (bytes ? to_hex(sha256(*bytes)) : "unowned"));
    // Both destinations are written in full. They need no prior byte values.
    if (!planes) return reject("Deuteros Research disk panel source is unowned");
    NativeRuntimeEffectBatch effects{"deuteros-research-disk-load-" + std::to_string(graphics.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width,
            NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1f970, Width::longword, 0x1f8ec);
    constexpr std::uint32_t panel_offset = 16U * 0x28U + 6U;
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t y = 0; y < 0xa8; ++y)
            for (std::uint32_t x = 0; x < 0x22; ++x) {
                const auto at = graphics.display_base + panel_offset + y * 0x28U + x + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return reject("Deuteros Research disk panel is unowned");
                add(at, Width::byte, (*planes)[plane]);
            }
    // Both reads use the same scratch buffer. Only the final block survives.
    for (std::uint32_t i = 0; i < 0x1600; ++i) add(0x256c0U + i, Width::byte, (*bytes)[0x1600U + i]);
    for (std::uint32_t i = 0; i < 0x2c00; ++i) add(0x29540U + i, Width::byte, (*bytes)[i]);
    add(0x20600, Width::word, 9); add(0x20602, Width::byte, 0); add(0x20603, Width::byte, 0);
    add(0x20608, Width::longword, 0); add(0x2060c, Width::longword, 0x256c0);
    add(0x20610, Width::longword, offset + 0x1600U);
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.project = previous.project; result.selector = *selector; result.disk_offset = offset;
    result.destination = 0x29540; result.byte_count = 0x2c00; result.request_count = 2;
    result.stop_before_address = 0x37e20; result.next_call_target = 0x1fbb2; result.next_call_return = 0x37e26;
    result.eon_read_completed = result.accepted = true;
    return result;
}

} // namespace eon
