#pragma once

#include "engine/deuteros_amiga_earth_city_planar_eon.hpp"
#include "engine/deuteros_amiga_post_copy_descriptor_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityPostPlanarEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaPostPlanarSelectorEonCheckpoint selector;
    DeuterosAmigaPostPlanarDescriptorEonCheckpoint descriptor;
    DeuterosAmigaPostDescriptorFirstCopyEonCheckpoint first_copy;
    DeuterosAmigaPostDescriptorCopyLoopEonCheckpoint copy_loop;
    DeuterosAmigaPostCopyDescriptorEonCheckpoint copy_descriptor;
};

// $20bf4 selects the foreground mask, then $20bfa follows the local
// pointer chain. Continue the bounded descriptor and planar copies, stopping
// before $20c80 reads the next live pointer.
[[nodiscard]] inline DeuterosAmigaEarthCityPostPlanarEonResult
advance_deuteros_amiga_earth_city_post_planar(
    const DeuterosAmigaTitlePlanarLoopEonCheckpoint& loop,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityPostPlanarEonResult result;
    if (!loop.eon_completed || loop.original_execution_observed || !loop.generation
        || loop.generation != graphics.generation || loop.stop_before_address != 0x20bf4) {
        result.error = "Deuteros Earth City post-planar path lacks its owned loop";
        return result;
    }
    auto next = memory;
    constexpr auto invocation = DeuterosAmigaInvocation::earth_city;
    const auto selector = advance_deuteros_amiga_post_planar_selector(loop, next, invocation);
    if (!selector.accepted) { result.error = selector.error; return result; }
    const auto descriptor = decode_deuteros_amiga_post_planar_descriptor(
        selector.checkpoint, graphics, next, invocation);
    if (!descriptor.accepted) { result.error = descriptor.error; return result; }
    const auto first = advance_deuteros_amiga_post_descriptor_first_copy(
        selector.checkpoint, descriptor.checkpoint, graphics, next, invocation);
    if (!first.accepted) { result.error = first.error; return result; }
    const auto copies = advance_deuteros_amiga_post_descriptor_copy_loop(
        first.checkpoint, graphics, next, invocation);
    if (!copies.accepted) { result.error = copies.error; return result; }
    const auto tail = decode_deuteros_amiga_post_copy_descriptor(copies.checkpoint, graphics, next, invocation);
    if (!tail.accepted) { result.error = tail.error; return result; }
    result.selector = selector.checkpoint;
    result.descriptor = descriptor.checkpoint;
    result.first_copy = first.checkpoint;
    result.copy_loop = copies.checkpoint;
    result.copy_descriptor = tail.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
