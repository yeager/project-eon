#pragma once

#include "engine/deuteros_amiga_research_disk_prompt_eon.hpp"
#include <cassert>

namespace eon::test {
inline void check_deuteros_research_disk_identity(
    const NativeRuntimeMemory& original, std::span<const std::uint8_t> system,
    std::span<const std::uint8_t> data) {
    using namespace deuteros_action_button_detail;
    using Width = MemoryTransferElementWidth;
    const auto first = DeuterosResearchMountedDiskEon::admit(system);
    const auto second = DeuterosResearchMountedDiskEon::admit(data);
    assert(first && !first->data_disk() && second && second->data_disk());
    assert(!DeuterosResearchMountedDiskEon::admit(system.first(100)));
    auto memory = original;
    const auto set = [&memory](std::string id, std::uint32_t at, std::uint32_t value) {
        assert(memory.apply({std::move(id), true, {{1, {NativeRuntimeAddressSpace::linear, std::nullopt, at},
            Width::longword, NativeRuntimeByteOrder::big_endian, value}}}).accepted);
    };
    set("research-disk-request", 0x206a0, 0x205e4);
    set("research-disk-buffer", 0x206a4, 0x256c0);
    DeuterosResearchSpecialResumeEon previous;
    previous.accepted = true; previous.project = 13; previous.stop_before_address = 0x37e18;
    auto corrupt = memory;
    assert(corrupt.apply({"research-disk-corrupt", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x38810}, Width::byte,
        NativeRuntimeByteOrder::big_endian, *read(corrupt, 0x38810, 1) ^ 1U}}}).accepted);
    const auto revision = corrupt.revision();
    assert(!advance_deuteros_research_disk_identity(previous, 1, *first, corrupt).accepted
        && corrupt.revision() == revision);
    for (const auto* disk : {&*first, &*second, &*second, &*first}) {
        const auto result = advance_deuteros_research_disk_identity(previous, 1, *disk, memory);
        if (!result.accepted) throw std::runtime_error(result.error);
        assert(result.eon_read_completed && !result.original_doio_observed && !result.original_input_observed
            && result.matched == disk->data_disk()
            && result.stop_before_address == (disk->data_disk() ? 0x37d74U : 0x3881aU)
            && read(memory, 0x206a8, 4) == result.signature && read(memory, 0x20610, 4) == 0);
        const auto bytes = memory.read_linear_range(0x256c0, 0x1600);
        const auto track = disk->first_track();
        assert(bytes && std::equal(bytes->begin(), bytes->end(), track.begin(), track.end()));
    }
    // The prompt uses the initialized gameplay text table.
    set("research-prompt-text-table", 0x1f97c, 0x1c482);
    const auto mismatch = advance_deuteros_research_disk_identity(previous, 1, *first, memory);
    const auto prompt = open_deuteros_research_disk_prompt(previous, mismatch, 1, memory);
    assert(prompt && prompt->awaiting_host_choice && !prompt->original_input_observed);
    const auto before = memory.revision();
    assert(!choose_deuteros_research_disk(previous, *prompt, 0, *second, memory).accepted
        && memory.revision() == before);
    const auto wrong = choose_deuteros_research_disk(previous, *prompt, 5, *first, memory);
    assert(wrong.accepted && wrong.prompt && wrong.prompt->last_choice_sequence == 5
        && !wrong.identity.matched && !wrong.identity.original_input_observed);
    const auto after_wrong = memory.revision();
    assert(!choose_deuteros_research_disk(previous, *prompt, 6, *second, memory).accepted
        && memory.revision() == after_wrong);
    assert(!choose_deuteros_research_disk(previous, *wrong.prompt, 5, *second, memory).accepted
        && memory.revision() == after_wrong);
    auto damaged = memory;
    assert(damaged.apply({"research-prompt-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1dc8b}, Width::byte,
        NativeRuntimeByteOrder::big_endian, 0}}}).accepted);
    const auto damaged_revision = damaged.revision();
    assert(!choose_deuteros_research_disk(previous, *wrong.prompt, 6, *second, damaged).accepted
        && damaged.revision() == damaged_revision);
    const auto right = choose_deuteros_research_disk(previous, *wrong.prompt, 6, *second, memory);
    assert(right.accepted && right.identity.matched && right.identity.stop_before_address == 0x37d74
        && !right.prompt && !right.identity.original_input_observed);
}
} // namespace eon::test
