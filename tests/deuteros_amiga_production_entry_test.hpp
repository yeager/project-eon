#pragma once

#include "engine/deuteros_amiga_production_entry_eon.hpp"

#include <cassert>

namespace eon::test {

// Inspect the admitted stage directly. No extracted bytes are retained.
inline void check_deuteros_amiga_production_source(std::span<const std::uint8_t> stage) {
    assert(stage.size() == 0x6ca00);
    const auto source = [stage](std::uint32_t address, std::size_t size) {
        assert(address >= 0x13000 && address - 0x13000U + size <= stage.size());
        return stage.subspan(address - 0x13000U, size);
    };
    assert(to_hex(sha256(source(0x214fe, 28))) ==
        "4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562");
    const auto slot = source(0x214fe, 2);
    assert(((static_cast<unsigned>(slot[0]) << 8U) | slot[1]) == 13U);
    const auto target = source(0x212d4, 4);
    assert(target[0] == 0 && target[1] == 2 && target[2] == 0x51 && target[3] == 0x28);
    assert(to_hex(sha256(source(0x25128, 0x40))) ==
        "8c4645db7b58ba93f69062563dfdcc0169c000e8ca7bdc5499eb0a2f1be0d2ac");
    assert(to_hex(sha256(source(0x24c60, 0x50))) ==
        "e65fe84cf0cf636b5f2b8f0b11f0ef46a6a9fdcc91a0a90a9a04b028544fd29d");
}

// Call only with an actual owned click/dispatch checkpoint.
inline void check_deuteros_amiga_production_entry(
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaCallbackButtonPrefixEonCheckpoint& button,
    const DeuterosAmigaTitlePreDispatchOutcome& dispatch, const NativeRuntimeMemory& memory) {
    auto next = memory;
    auto stale = button;
    stale.eon_applied = false;
    const auto before = next.checksum();
    assert(!advance_deuteros_amiga_production_entry_prefix(selection, stale, dispatch, next).accepted);
    assert(next.checksum() == before);
    const auto entry = advance_deuteros_amiga_production_entry_prefix(selection, button, dispatch, next);
    assert(entry.accepted && entry.eon_applied && !entry.original_execution_observed
        && entry.generation == button.generation && entry.selection_sequence == selection.sequence
        && entry.host_event_count == button.host_event_count && entry.stop_before_address == 0x25130);
    assert(deuteros_action_button_detail::read(next, 0x250ca, 2) == 0);
    const auto after = next.checksum();
    assert(!advance_deuteros_amiga_production_entry_prefix(selection, button, dispatch, next).accepted);
    assert(next.checksum() == after);
}

} // namespace eon::test
