#pragma once

#include "engine/deuteros_amiga_title_planar_loop_eon.hpp"
#include "engine/deuteros_amiga_post_title_numeric_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityPlanarEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCompressedTitleTextEonCheckpoint text;
    std::optional<DeuterosAmigaPostTitleNumericEonCheckpoint> numeric;
    DeuterosAmigaPostTitleTextEonCheckpoint caller;
    DeuterosAmigaTitlePlanarHelperEonCheckpoint first;
    DeuterosAmigaTitlePlanarLoopEonCheckpoint loop;
};

// The return after the initializer text enters the same eight-copy planar
// loop as the title caller. Keep the entire sequence private until all
// source, display and counter checks have succeeded.
[[nodiscard]] inline DeuterosAmigaEarthCityPlanarEonResult
advance_deuteros_amiga_earth_city_planar(
    const DeuterosAmigaCompressedTitleTextEonCheckpoint& text,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityPlanarEonResult result;
    if (!text.eon_rendered || text.original_execution_observed || !text.generation
        || text.generation != graphics.generation || text.stop_before_address != 0x20e80
        || (text.source != 0x1ecb6 && text.source != 0x1ecb9 && text.source != 0x1ecb5)
        || text.text_key != "deuteros.amiga.title.the-sun" || text.original_text != "THE SUN") {
        result.error = "Deuteros Earth City planar path lacks its owned title text";
        return result;
    }
    auto next = memory;
    constexpr auto invocation = DeuterosAmigaInvocation::earth_city;
    const auto flag = next.read_linear_range(0x137f6, 1);
    if (!flag) { result.error = "Deuteros Earth City callback flag is unowned"; return result; }
    DeuterosAmigaPostTitleTextEonResult caller;
    if ((*flag)[0] != 0) {
        const auto numeric = advance_deuteros_amiga_post_title_numeric(text, graphics, next, invocation);
        if (!numeric.accepted) { result.error = numeric.error; return result; }
        caller = advance_deuteros_amiga_post_title_numeric_return(numeric.checkpoint, next);
        if (!caller.accepted) { result.error = caller.error; return result; }
        result.numeric = numeric.checkpoint;
    } else {
        caller = advance_deuteros_amiga_post_title_text(text, next, invocation);
    }
    if (!caller.accepted) { result.error = caller.error; return result; }
    const auto first = advance_deuteros_amiga_title_planar_helper(caller.checkpoint, graphics, next, invocation);
    if (!first.accepted) { result.error = first.error; return result; }
    const auto loop = advance_deuteros_amiga_title_planar_loop(caller.checkpoint, first.checkpoint,
        graphics, next, invocation);
    if (!loop.accepted) { result.error = loop.error; return result; }
    result.caller = caller.checkpoint;
    result.text = text;
    result.first = first.checkpoint;
    result.loop = loop.checkpoint;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
