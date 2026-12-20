#pragma once

#include "engine/deuteros_amiga_earth_city_command_eon.hpp"
#include "engine/deuteros_amiga_earth_city_text_eon.hpp"

#include <cassert>

inline void test_deuteros_amiga_earth_city_command(
    const eon::DeuterosAmigaTitleInitializerEonCheckpoint& prefix,
    const eon::DeuterosAmigaTrackdiskEonCheckpoint& disk,
    const eon::DeuterosAmigaGraphicsEonCheckpoint& graphics,
    const eon::NativeRuntimeMemory& active, const eon::NativeRuntimeMemory& branch) {
    using namespace eon;
    const bool english = disk.title_load_selector_value == 1;
    const std::uint32_t stream = english ? 0x1d6b7U : 0x1d807U;
    const std::uint32_t source = english ? 0x1ecb9U : 0x1ecb6U;
    auto next = branch;
    const auto active_checksum = active.checksum();
    const auto original_checksum = next.checksum();
    auto invalid = prefix;
    ++invalid.selected_selector_index;
    assert(!advance_deuteros_amiga_earth_city_command(invalid, disk, graphics, active, next).accepted);
    assert(next.checksum() == original_checksum);
    auto invalid_disk = disk;
    invalid_disk.title_load_media_sha256[0] ^= 1;
    assert(!advance_deuteros_amiga_earth_city_command(prefix, invalid_disk, graphics, active, next).accepted);
    assert(next.checksum() == original_checksum);
    const auto result = advance_deuteros_amiga_earth_city_command(prefix, disk, graphics, active, next);
    if (!result.accepted) throw std::runtime_error("Deuteros Earth City command fixture: " + result.error);
    assert(result.checkpoint.eon_first_repeat_applied && result.checkpoint.eon_second_position_applied
        && result.checkpoint.next_command_address == stream + 11U
        && result.checkpoint.stop_before_address == 0x1fa30
        && !result.checkpoint.title_action_call_executed
        && !result.checkpoint.original_command_bytes_observed);
    auto continuation = result.checkpoint;
    assert(DeuterosAmigaTitleInitializerEonCompatibilityService::advance_second_mask_selection(
        continuation, next));
    assert(continuation.second_mask_pointer == 0x1f94c);
    assert(DeuterosAmigaTitleInitializerEonCompatibilityService::advance_interpreter_return(
        continuation, next));
    assert(DeuterosAmigaTitleInitializerEonCompatibilityService::advance_initializer_dispatch(
        continuation, active, next));
    assert(continuation.stop_before_address == 0x1ff50);
    auto text_memory = next;
    const auto before_text = text_memory.checksum();
    auto wrong = continuation;
    ++wrong.selected_selector_identity;
    assert(!advance_deuteros_amiga_earth_city_text(wrong, graphics, text_memory).accepted);
    assert(text_memory.checksum() == before_text);
    wrong = continuation;
    wrong.pending_glyph_source = english ? 0x1ecb6U : 0x1ecb9U;
    assert(!advance_deuteros_amiga_earth_city_text(wrong, graphics, text_memory).accepted);
    assert(text_memory.checksum() == before_text);
    const auto text = advance_deuteros_amiga_earth_city_text(continuation, graphics, text_memory);
    if (!text.accepted) throw std::runtime_error("Deuteros Earth City text fixture: " + text.error);
    assert(text.checkpoint.source == source && text.checkpoint.original_text == "THE SUN"
        && text.checkpoint.text_key == "deuteros.amiga.title.the-sun"
        && text.checkpoint.cursor_after == continuation.pending_glyph_destination + 7U
        && text.checkpoint.eon_rendered && !text.checkpoint.original_execution_observed);
    assert(active.checksum() == active_checksum && branch.checksum() == original_checksum);
}
