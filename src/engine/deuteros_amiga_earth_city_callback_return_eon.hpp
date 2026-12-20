#pragma once

#include "engine/deuteros_amiga_earth_city_callback_selector_eon.hpp"
#include "engine/deuteros_amiga_callback_third_field_eon.hpp"

namespace eon {

struct DeuterosAmigaEarthCityCallbackReturnEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaCallbackCopyPassEonCheckpoint copy;
    DeuterosAmigaCallbackCursorEonCheckpoint cursor;
    DeuterosAmigaCallbackNumericEonCheckpoint numeric;
    DeuterosAmigaCallbackNumericRenderEonCheckpoint first;
    DeuterosAmigaCallbackSeparatorEonCheckpoint separator;
    DeuterosAmigaCallbackSecondFieldEonCheckpoint second;
    DeuterosAmigaCallbackSecondRenderEonCheckpoint second_render;
    DeuterosAmigaCallbackThirdFieldEonCheckpoint third;
    struct OuterReturn {
        std::uint64_t generation = 0;
        std::uint32_t return_address = 0x22390;
        bool eon_returned = false, original_execution_observed = false;
    } returned;
    std::uint32_t next_address = 0;
    std::uint8_t input_gate = 0;
};

// The Earth City callback reaches the same checked descriptor and numeric
// formatters as the title callback. Keep this invocation separate and
// publish no effects if any source or live state check fails.
[[nodiscard]] inline DeuterosAmigaEarthCityCallbackReturnEonResult
advance_deuteros_amiga_earth_city_callback_return(
    const DeuterosAmigaEarthCityCallbackSelectorEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaEarthCityCallbackReturnEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    if (!previous.accepted || !previous.callback.eon_completed || previous.callback.original_execution_observed
        || !previous.selector.eon_selected || previous.selector.original_execution_observed
        || !previous.callback.generation || previous.callback.generation != previous.selector.generation
        || previous.selector.generation != graphics.generation
        || previous.selector.return_address != 0x20e02)
        return reject("Deuteros Earth City callback return lacks its owned selector");
    constexpr std::string_view scope = "-earth-city-callback-20dfe";
    auto next = memory;
    const auto copy = advance_deuteros_amiga_callback_copy_pass(previous.selector, graphics, next,
        DeuterosAmigaInvocation::earth_city_callback);
    if (!copy.accepted) return reject(copy.error);
    const auto cursor = advance_deuteros_amiga_callback_cursor(copy.checkpoint, graphics, next, scope);
    if (!cursor.accepted) return reject(cursor.error);
    const auto numeric = advance_deuteros_amiga_callback_numeric(cursor.checkpoint, next, scope);
    if (!numeric.accepted) return reject(numeric.error);
    const auto first = advance_deuteros_amiga_callback_numeric_render(numeric.checkpoint, graphics, next, scope);
    if (!first.accepted) return reject(first.error);
    const auto separator = advance_deuteros_amiga_callback_separator(first.checkpoint, graphics, next, scope);
    if (!separator.accepted) return reject(separator.error);
    const auto second = advance_deuteros_amiga_callback_second_field(
        separator.checkpoint, numeric.checkpoint, graphics, next, scope);
    if (!second.accepted) return reject(second.error);
    const auto second_render = advance_deuteros_amiga_callback_second_render(second.checkpoint, graphics, next, scope);
    if (!second_render.accepted) return reject(second_render.error);
    const auto third = advance_deuteros_amiga_callback_third_field(
        second_render.checkpoint, numeric.checkpoint, graphics, next, scope);
    if (!third.accepted) return reject(third.error);
    // This invocation entered through $2238e, not the title's $40536
    // indirect call. $20e02 tail-jumps into the formatter, whose RTS
    // consumes the Earth City caller's frame.
    const auto matches = [&next](std::uint32_t address, std::size_t count, std::string_view hash) {
        const auto bytes = next.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    };
    if (!third.checkpoint.eon_rendered || third.checkpoint.return_address != 0x22c5c
        || !matches(0x22354, 60, "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c")
        || !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
        || !matches(0x22c5c, 2, "1ceeabf0c6a5a30bad12cdac0e3ab015a7188a42e6aebb556aad00bb9cd693ad")
        || !matches(0x20e02, 6, "0d79f433a8d430ac0940fa10ec344b529cb317360144bd458f478a9fedaf3f12")
        || !matches(0x20dfe, 4, "818eac5cc1991303354a5a2afdea3826ffcee7e444cc743950e3f883eee35a87"))
        return reject("Deuteros Earth City callback return lacks its owned outer frame");
    const auto gate = next.read_linear_range(0x222be, 1);
    if (!matches(0x22390, 8, "cb233ea5cca9a3c4a902e9250e276df1c607e17eb69c872bcc45fe894da85fe6")
        || !gate || (*gate)[0] > 1)
        return reject("Deuteros Earth City input gate lacks its owned caller or state");
    result.copy = copy.checkpoint;
    result.cursor = cursor.checkpoint;
    result.numeric = numeric.checkpoint;
    result.first = first.checkpoint;
    result.separator = separator.checkpoint;
    result.second = second.checkpoint;
    result.second_render = second_render.checkpoint;
    result.third = third.checkpoint;
    result.returned.generation = third.checkpoint.generation;
    result.returned.eon_returned = true;
    result.input_gate = (*gate)[0];
    result.next_address = result.input_gate ? 0x223aa : 0x22398;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
