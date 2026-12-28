#pragma once

#include "engine/deuteros_amiga_research_descriptor_action_eon.hpp"

namespace eon {
// The selected dispatcher words distinguish the three title streams.
[[nodiscard]] inline std::uint32_t deuteros_research_descriptor_stream(NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto word = read(memory, 0x1c56c, 2);
    if (word == 0x9ab && read(memory, 0x1c5da, 2) == 0x0d0c) return 0x1ce2d;
    if (word == 0x9b1 && read(memory, 0x1c5da, 2) == 0x0d22) return 0x1ce33;
    if (word == 0x906 && read(memory, 0x1c5da, 2) == 0x0c33) return 0x1cd88;
    return 0;
}

[[nodiscard]] inline bool matches_deuteros_research_descriptor_stream(NativeRuntimeMemory& memory,
    std::uint32_t stream, bool full) {
    using namespace deuteros_action_button_detail;
    if (stream == 0x1ce2d) return matches(memory, stream, full ? 0x2d : 8, full
        ? "7f05c522282345c7154a47f82a89be3b1a5d3179e9e26e50057ef591c7493d29"
        : "6a0af2bd56aa9348dacae4877b4b7d24ed4dd7ccc3dc53fca1d07ed158e5547a");
    if (stream == 0x1ce33) return matches(memory, stream, 0x2d,
        "dccc418d2f8831e9a1fd1db168c4c0487f8aaf1fb2eb6aef269219acb8839567");
    if (stream == 0x1cd88) return matches(memory, stream, full ? 0x16 : 8, full
        ? "592af7b58b104a99ff339a2d86bae7b99b97e1ae0e7d3830c9029ccc3bafb80f"
        : "b7b6e7fc67f5178407501b432ae7f77c77f3adcddf584bb9bcb186e173339976");
    return false;
}
struct DeuterosAmigaResearchDescriptorDetailEon {
    bool accepted = false, original_execution_observed = false;
    bool status_call = false;
    std::string error;
    std::uint64_t generation = 0, host_event_count = 0;
    std::uint32_t record = 0, stream = 0, next_glyph = 0, cursor = 0, foreground = 0, stop_before_address = 0;
};

// $25564 calls $253ae, which calls $254f8. The first indexed
// stream supplies position and colour controls. Stop before its glyph.
[[nodiscard]] inline DeuterosAmigaResearchDescriptorDetailEon
advance_deuteros_amiga_research_descriptor_detail(
    const DeuterosAmigaResearchDescriptorActionEon& action,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaResearchDescriptorDetailEon result;
    const auto stream = deuteros_research_descriptor_stream(memory);
    const auto number = [](const auto& value) {
        return value ? std::to_string(*value) : std::string("missing");
    };
    result.error = "Deuteros Research descriptor detail lacks its owned caller or controls";
    if (!action.accepted || !action.eon_copied || action.original_execution_observed
        || !action.generation || action.generation != graphics.generation || !action.host_event_count
        || action.stop_before_address != 0x25564 || action.copied_bytes != 0x3640
        || action.record < 0x19e54 || action.record > 0x19e54 + 31U * 0x28U
        || (action.record - 0x19e54) % 0x28U || !read(memory, action.record + 2U, 1)
        || read(memory, action.record + 2U, 1) == 0
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || read(memory, 0x1f98e, 1) != 0 || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c56c, 2) != stream - 0x1c482U
        || !matches(memory, 0x25564, 4, "77bc7c8f7bd806c40f5df32e9350957adcd21e2a1f9df5eb526cdbdbb4bdb917")
        || !matches(memory, 0x253ae, 0x10, "fef623842326050bdc2180f2d9c22592f78160e62323fa95ddd907fba478f105")
        || !matches(memory, 0x254f8, 0x46, "a28d3cd37e712af82d0bac74d9f7e081489b14484c192af449fdb095458ed1ff")
        || !matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9")
        || !matches(memory, 0x1f9f6, 0x0a, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches_deuteros_research_descriptor_stream(memory, stream, false)) {
        result.error += " action=" + std::to_string(action.accepted) + "/" + std::to_string(action.eon_copied)
            + " generation=" + std::to_string(action.generation) + "/" + std::to_string(graphics.generation)
            + " stop=" + std::to_string(action.stop_before_address) + " record=" + std::to_string(action.record)
            + " progress=" + number(read(memory, action.record + 2U, 1))
            + " display=" + number(read(memory, 0x1f168, 4)) + "/" + std::to_string(graphics.display_base)
            + " mode2=" + number(read(memory, 0x1f98e, 1))
            + " table=" + number(read(memory, 0x1f97c, 4))
            + " stream_word=" + number(read(memory, 0x1c56c, 2))
            + " code=" + std::to_string(matches(memory, 0x25564, 4, "77bc7c8f7bd806c40f5df32e9350957adcd21e2a1f9df5eb526cdbdbb4bdb917"))
            + "/" + std::to_string(matches(memory, 0x253ae, 0x10, "fef623842326050bdc2180f2d9c22592f78160e62323fa95ddd907fba478f105"))
            + "/" + std::to_string(matches(memory, 0x254f8, 0x46, "a28d3cd37e712af82d0bac74d9f7e081489b14484c192af449fdb095458ed1ff"))
            + "/" + std::to_string(matches(memory, 0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9"))
            + "/" + std::to_string(matches(memory, 0x1f9f6, 0x0a, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948"))
            + "/" + std::to_string(matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"))
            + "/" + std::to_string(matches(memory, 0x1cd88, 8, "b7b6e7fc67f5178407501b432ae7f77c77f3adcddf584bb9bcb186e173339976"));
        return result;
    }
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + 5U * 0xa0U + 7U) & 0xffffU);
    if (cursor != graphics.display_base + 5U * 0xa0U + 7U
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U)
        return result;
    const auto applied = memory.apply({"deuteros-research-descriptor-detail-"
        + std::to_string(action.generation) + "-" + std::to_string(action.host_event_count), true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, 1},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f954},
        {4, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, MemoryTransferElementWidth::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f8ec}}});
    if (!applied.accepted) { result.error = applied.error; return result; }
    result.generation = action.generation; result.host_event_count = action.host_event_count;
    result.record = action.record; result.stream = stream; result.next_glyph = stream + 7U;
    result.cursor = cursor; result.foreground = 0x1f954; result.stop_before_address = 0x1fa08;
    result.accepted = true; result.error.clear();
    return result;
}
} // namespace eon
