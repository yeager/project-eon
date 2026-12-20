#pragma once

#include "engine/deuteros_amiga_repeated_initializer_eon.hpp"

namespace eon {

struct DeuterosAmigaNestedInitializerPassEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint32_t helper_calls = 0, descriptor_bytes = 0, return_address = 0x20d04;
    std::uint32_t stop_before_address = 0x20d08;
    std::uint16_t d0_word = 0;
    bool eon_completed = false, original_execution_observed = false;
};

struct DeuterosAmigaNestedInitializerPassEonResult {
    bool accepted = false;
    std::string error;
    DeuterosAmigaNestedInitializerPassEonCheckpoint checkpoint;
};

// The second initializer follows the same local title route. The enclosing
// BSR at $20d00 supplies a different return frame and a distinct effect scope.
[[nodiscard]] inline DeuterosAmigaNestedInitializerPassEonResult
advance_deuteros_amiga_nested_initializer_pass(
    const DeuterosAmigaRepeatedInitializerEonCheckpoint& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    DeuterosAmigaNestedInitializerPassEonResult result;
    const auto reject = [&result](std::string error) { result.error = std::move(error); return result; };
    const auto matches = [&memory](std::uint32_t address, std::size_t count,
                                std::string_view expected) {
        const auto bytes = memory.read_linear_range(address, count);
        return bytes && to_hex(sha256(*bytes)) == expected;
    };
    if (!previous.eon_initialized || !previous.generation || previous.generation != graphics.generation
        || previous.return_address != 0x20d04 || previous.stop_before_address != 0x20e6a
        || !matches(0x20cfe, 6, "55cd6e6c47f0da951f9106ee407f016b66a2960ca6a7c5b32733f366cf25c49c")
        || !matches(0x20d04, 10, "9079f6e0254f50188085c9ed0b194cad3fbb82b4ce1fc5aba538c6e3b6dd501b"))
        return reject("Deuteros nested initializer lacks its owned call and return frame");
    constexpr auto invocation = DeuterosAmigaInvocation::nested_initializer;
    auto next = memory;
    DeuterosAmigaPostDescriptorsEonCheckpoint initialized;
    initialized.generation = previous.generation;
    initialized.eon_initialized = true;
    const auto command = advance_deuteros_amiga_post_initializer_command(initialized, graphics, next, invocation);
    if (!command.accepted) return reject(command.error);
    const auto text = advance_deuteros_amiga_compressed_title_text(command.checkpoint, graphics, next, invocation);
    if (!text.accepted) return reject(text.error);
    const auto title = advance_deuteros_amiga_post_title_text(text.checkpoint, next, invocation);
    if (!title.accepted) return reject(title.error);
    const auto helper = advance_deuteros_amiga_title_planar_helper(title.checkpoint, graphics, next, invocation);
    if (!helper.accepted) return reject(helper.error);
    const auto loop = advance_deuteros_amiga_title_planar_loop(title.checkpoint, helper.checkpoint, graphics, next, invocation);
    if (!loop.accepted) return reject(loop.error);
    const auto selector = advance_deuteros_amiga_post_planar_selector(loop.checkpoint, next, invocation);
    if (!selector.accepted) return reject(selector.error);
    const auto descriptor = decode_deuteros_amiga_post_planar_descriptor(selector.checkpoint, graphics, next, invocation);
    if (!descriptor.accepted) return reject(descriptor.error);
    const auto first = advance_deuteros_amiga_post_descriptor_first_copy(selector.checkpoint, descriptor.checkpoint,
        graphics, next, invocation);
    if (!first.accepted) return reject(first.error);
    const auto copies = advance_deuteros_amiga_post_descriptor_copy_loop(first.checkpoint, graphics, next, invocation);
    if (!copies.accepted) return reject(copies.error);
    const auto last = decode_deuteros_amiga_post_copy_descriptor(copies.checkpoint, graphics, next, invocation);
    if (!last.accepted) return reject(last.error);
    const auto returned = advance_deuteros_amiga_post_copy_return(last.checkpoint, next, invocation);
    if (!returned.accepted) return reject(returned.error);
    if (returned.checkpoint.return_address != previous.return_address)
        return reject("Deuteros nested initializer returned to a different caller");
    result.checkpoint.generation = previous.generation;
    result.checkpoint.helper_calls = 8U + 1U + copies.checkpoint.helper_calls;
    result.checkpoint.descriptor_bytes = descriptor.checkpoint.output_bytes + last.checkpoint.output_bytes;
    result.checkpoint.eon_completed = true;
    memory = std::move(next);
    result.accepted = true;
    return result;
}

} // namespace eon
