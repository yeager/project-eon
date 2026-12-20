#pragma once

#include "engine/deuteros_amiga_training_highlight_reuse_eon.hpp"

#include <cassert>

namespace eon::test {
// Invoke immediately after an admitted highlight, before other drawing.
inline void check_deuteros_amiga_training_highlight_reuse(
    const DeuterosAmigaTrainingControlSelectionEonResult& selection,
    const DeuterosAmigaTrainingControlHighlightEonResult& highlight,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const NativeRuntimeMemory& memory) {
    assert(deuteros_amiga_training_highlight_reusable(selection, highlight, graphics, memory));
    auto invalid = highlight;
    ++invalid.generation;
    assert(!deuteros_amiga_training_highlight_reusable(selection, invalid, graphics, memory));
    auto next = memory;
    const auto pixel = deuteros_action_button_detail::read(next, highlight.position, 1);
    assert(pixel);
    const auto changed = next.apply({"test-training-highlight-damaged", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, highlight.position},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, *pixel ^ 1U}}});
    assert(changed.accepted);
    assert(!deuteros_amiga_training_highlight_reusable(selection, highlight, graphics, next));
}
} // namespace eon::test
