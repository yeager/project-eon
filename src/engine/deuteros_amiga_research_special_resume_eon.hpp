#pragma once

#include "engine/deuteros_amiga_research_special_return_eon.hpp"

namespace eon {

struct DeuterosResearchSpecialResumeEon {
    bool accepted = false, original_execution_observed = false;
    std::string error;
    std::uint32_t project = 0, source = 0, destination = 0, copied_bytes = 0, stop_before_address = 0;
};

// The $36498 tail jump returns through $41a68 to $37de8. The
// $3f7a8 tail call restores the four record slots, then resumes $37e18.
[[nodiscard]] inline DeuterosResearchSpecialResumeEon
advance_deuteros_research_special_resume(
    const DeuterosResearchSpecialSelectorEon& selector, const DeuterosResearchSpecialReturnEon& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    DeuterosResearchSpecialResumeEon result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto mask = read(memory, 0x3f7be, 2);
    if (!selector.accepted || !selector.selector.eon_selected || !previous.accepted || previous.original_execution_observed
        || previous.stop_before_address != 0x23ef8 || previous.project != selector.project
        || (previous.project != 13 && previous.project != 25) || !graphics.generation
        || selector.selector.generation != graphics.generation || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x1f168, 4) != graphics.display_base || read(memory, 0x410d8, 4) != graphics.display_base
        || read(memory, 0x42086, 4) != 0x22748 || !mask || *mask > 0x0f
        || read(memory, 0x20a28, 2) != 0x35 || read(memory, 0x20a2a, 2) != 0x330
        || !matches(memory, 0x37de2, 0x0e, "18feac789fe14f60a8906884981556b6e9e914b207e2a41d6a02d899202a5b90")
        || !matches(memory, 0x23ef8, 0x28, "0fbed19957b7c07a8e5c4cdfd76861aaaa20aab93de41c97d26c35c52398eea2")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec")
        || !matches(memory, 0x3f7a8, 20, "2ed49faf9d9a87986b075890b247f699e89a8e9e1b2970eca7d9830bd952a9ed")
        || !matches(memory, 0x3fbf8, 0xb8, "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2")
        || !matches(memory, 0x3f7fa, 14, "3919d3c458799ed969fde892733ff1dc59c0007571d0202b5f5e69b5af91c54a")
        || !matches(memory, 0x37dee, 0x38, "d62bd774e27d32bd683f9f307ab3649b70a1e65b372674b1e1dda84edf57f597")
        || !matches(memory, 0x37e04, 0x14, "f810adfe99d68c7d1609143e9eca8c5fc6d9ff76d4ecefbfb0178cc9488eae1d")
        || !matches(memory, 0x37e16, 6, "68d9e7a86b91282bb5e6c782c07d8a4c08243db3293d0d29b0019c7c9af17ac2"))
        return reject("Deuteros special Research resume lacks its owned draw, record or caller");
    const auto record = memory.read_linear_range(0x3f7fa, 14);
    if (!record || (*record)[0] != 0 || (*record)[1] != 3 || !memory.read_linear_range(0x3f7c2, 56))
        return reject("Deuteros special Research record is unsupported");
    const auto source = 0x422faU + 0x22748U + 4U + (0x35U / 9U) * 0x700U + (0x35U % 9U) * 12U;
    const auto destination = graphics.display_base + 3U + 0x30U * 0x28U;
    std::vector<std::uint8_t> pixels;
    for (unsigned row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return reject("Deuteros special Research draw source is unowned");
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != "7789d8047de2a8aa36d670c81460e25ad0ff50ba2adb0f7cc003235abf5a216a")
        return reject("Deuteros special Research draw source differs");
    NativeRuntimeEffectBatch effects{"deuteros-special-resume-" + std::to_string(graphics.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto add = [&effects](std::uint32_t at, Width width, std::uint32_t value) {
        effects.effects.push_back({effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::linear, std::nullopt, at}, width, NativeRuntimeByteOrder::big_endian, value});
    };
    add(0x1c396, Width::byte, 0);
    for (unsigned row = 0; row < 16; ++row)
        for (unsigned column = 0; column < 3; ++column)
            for (unsigned plane = 0; plane < 4; ++plane) {
                const auto at = destination + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(at, 1)) return reject("Deuteros special Research draw destination is unowned");
                add(at, Width::byte, pixels[row * 12U + column * 4U + plane]);
            }
    add(0x3f77e, Width::word, 0); add(0x3f752, Width::byte, 0); add(0x3f7be, Width::word, *mask | 0x0fU);
    for (unsigned slot = 0; slot < 4; ++slot)
        for (unsigned byte = 0; byte < 14; ++byte) add(0x3f7c2U + slot * 14U + byte, Width::byte, (*record)[byte]);
    auto next = memory;
    const auto applied = next.apply(effects);
    if (!applied.accepted) return reject(applied.error);
    result.project = previous.project; result.source = source; result.destination = destination; result.copied_bytes = 192;
    result.stop_before_address = 0x37e18; result.accepted = true;
    memory = std::move(next);
    return result;
}

} // namespace eon
