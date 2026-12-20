#pragma once

#include "engine/deuteros_amiga_callback_copy_return_eon.hpp"

namespace eon {

struct DeuterosAmigaCallbackCopyPassEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaPostCopyDescriptorEonCheckpoint descriptor;
    DeuterosAmigaCallbackCopyReturnEonCheckpoint returned;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaCallbackCopyPassEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackCopyPassEonCheckpoint checkpoint;
};

// The same bounded copy routines are reached from a distinct callback frame.
// The caller must supply a distinct invocation identity for effect replay.
[[nodiscard]] inline DeuterosAmigaCallbackCopyPassEonResult
advance_deuteros_amiga_callback_copy_pass(
    const DeuterosAmigaCallbackSelectorEonCheckpoint& selector,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory,
    DeuterosAmigaInvocation invocation) {
    DeuterosAmigaCallbackCopyPassEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!selector.eon_selected || !selector.generation || selector.generation != graphics.generation
        || invocation == DeuterosAmigaInvocation::initial
        || invocation == DeuterosAmigaInvocation::nested_initializer)
        return reject("Deuteros callback copy requires its own invocation and selected descriptor");
    auto next = memory;
    const auto decoded = decode_deuteros_amiga_post_planar_descriptor(selector.selector, graphics, next, invocation);
    if (!decoded.accepted) return reject(decoded.error);
    const auto first = advance_deuteros_amiga_post_descriptor_first_copy(
        selector.selector, decoded.checkpoint, graphics, next, invocation);
    if (!first.accepted) return reject(first.error);
    const auto loop = advance_deuteros_amiga_post_descriptor_copy_loop(first.checkpoint, graphics, next, invocation);
    if (!loop.accepted) return reject(loop.error);
    const auto last = decode_deuteros_amiga_post_copy_descriptor(loop.checkpoint, graphics, next, invocation);
    if (!last.accepted) return reject(last.error);
    const auto returned = advance_deuteros_amiga_callback_copy_return(selector, last.checkpoint, next);
    if (!returned.accepted) return reject(returned.error);
    result.checkpoint.generation = selector.generation;
    result.checkpoint.descriptor = last.checkpoint;
    result.checkpoint.returned = returned.checkpoint;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
