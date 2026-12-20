#pragma once

#include "engine/deuteros_amiga_news_bulletins_return_eon.hpp"
#include "deuteros_amiga_news_bulletins_panel_update_test.hpp"

#include <cassert>

inline void test_deuteros_amiga_news_bulletins_return(
    const eon::DeuterosAmigaNewsBulletinsSelectorEonResult& selector,
    const eon::DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint& copies,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& memory,
    const eon::DeuterosAmigaNewsReportCopyEonEvidence& copy) {
    using namespace eon;
    using namespace deuteros_action_button_detail;
    const auto checksum = memory.checksum();
    auto private_memory = memory;
    auto detached = copies;
    detached.saved_word = 1;
    assert(!decode_deuteros_amiga_news_bulletins_post_copy(selector, detached, graphics, private_memory).accepted
        && private_memory.checksum() == checksum);
    const auto descriptor = decode_deuteros_amiga_news_bulletins_post_copy(selector, copies, graphics, private_memory);
    if (!descriptor.accepted) throw std::runtime_error("Deuteros News Bulletins post-copy: " + descriptor.error);
    assert(descriptor.checkpoint.eon_decoded && descriptor.checkpoint.saved_word == 0
        && descriptor.checkpoint.destination == graphics.display_base + 0x1540
        && read(private_memory, 0x416b4, 2) == 0xbd);
    for (std::uint32_t plane = 0; plane < 4; ++plane)
        for (std::uint32_t row = 0; row < 16; ++row)
            for (std::uint32_t column = 0; column < 6; ++column)
                assert(read(private_memory, graphics.display_base + 0x1540U + plane * 0x1f40U
                    + row * 0x28U + column, 1) == 0);
    const auto flag = read(private_memory, 0x137f6, 1);
    assert(flag);
    // Both flag values are written by source-backed title paths. Change only
    // this byte in private copies to exercise the two formatter branches.
    for (const std::uint32_t branch_flag : {0U, 1U}) {
        auto branch = private_memory;
        assert(branch.apply({"test-news-return-flag", true, {{1,
            {NativeRuntimeAddressSpace::linear, std::nullopt, 0x137f6}, MemoryTransferElementWidth::byte,
            NativeRuntimeByteOrder::big_endian, branch_flag}}}).accepted);
        const auto branch_result = advance_deuteros_amiga_news_bulletins_return(
            selector, descriptor.checkpoint, graphics, branch);
        if (!branch_result.accepted)
            throw std::runtime_error("Deuteros News Bulletins return branch: " + branch_result.error);
        assert(branch_result.numeric_rendered == (branch_flag != 0)
            && branch_result.stop_before_address == 0x3965c);
    }
    const auto before_return = private_memory.checksum();
    auto invalid = descriptor.checkpoint;
    invalid.source = 0;
    assert(!advance_deuteros_amiga_news_bulletins_return(selector, invalid, graphics, private_memory).accepted
        && private_memory.checksum() == before_return);
    const auto returned = advance_deuteros_amiga_news_bulletins_return(selector, descriptor.checkpoint,
        graphics, private_memory);
    if (!returned.accepted) throw std::runtime_error("Deuteros News Bulletins return: " + returned.error);
    assert(returned.stop_before_address == 0x3965c && returned.numeric_rendered == (*flag != 0)
        && !returned.original_execution_observed && memory.checksum() == checksum);
    test_deuteros_amiga_news_bulletins_panel_update(returned, graphics, private_memory, copy);
}
