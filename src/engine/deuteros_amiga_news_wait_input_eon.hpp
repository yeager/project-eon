#pragma once

#include "engine/deuteros_amiga_news_wait_return_eon.hpp"
#include "engine/deuteros_amiga_callback_action_return_eon.hpp"

namespace eon {

struct DeuterosAmigaNewsWaitModeEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0;
    std::uint32_t stop_before_address = 0, stream_target = 0, value = 0, detail = 0;
    bool cache_updated = false, original_execution_observed = false;
};

// $22398 calls the same mode dispatcher as $223de. A changed cache
// tail-dispatches the selected stream; an unchanged cache reaches $2239e.
// Rejected stream diagnostics identify the missing ownership group.
[[nodiscard]] inline DeuterosAmigaNewsWaitModeEonResult
advance_deuteros_amiga_news_wait_mode(const DeuterosAmigaNewsWaitReturnEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitModeEonResult result;
    if (!previous.accepted || !previous.eon_returned || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || previous.return_address != 0x22390
        || (previous.stop_before_address != 0x22398 && previous.stop_before_address != 0x223aa)
        || !matches(memory, 0x22390, 0x20, "479838769621748ec45bd2a000947350f2d0bae0fcb21128649a7d48b238f58d")) {
        result.error = "Deuteros News wait mode lacks its owned return";
        return result;
    }
    const auto flag = read(memory, 0x222be, 1);
    if (!flag || (*flag ? 0x223aaU : 0x22398U) != previous.stop_before_address) {
        result.error = "Deuteros News wait mode flag changed";
        return result;
    }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    if (*flag) {
        result.stop_before_address = 0x223aa;
        result.accepted = true;
        return result;
    }
    if (read(memory, 0x1be86, 1) != 9 || read(memory, 0x1f97c, 4) != 0x1c482
        || !matches(memory, 0x22398, 6, "c90036995246304f35f298ebf7eca76064ec8fd129dd55ac91ab30680f744e52")
        || !matches(memory, 0x20aa6, 0x16, "7dfe679963892a22157014066b100aadc35510794cca6b00e09136a42164d4af")
        || !matches(memory, 0x20abc, 0x64, "5c666e06f882d040fba79c0826b87292765d1bdfa00843e5a00e58b98ea948bf")
        || !matches(memory, 0x20b20, 0x40, "ce37adf4365e9e70ee31e3b23a56ffac125ba5671ac803aeca64b5e571b7a87e")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")) {
        result.error = "Deuteros News wait mode lacks its owned dispatcher";
        return result;
    }
    const auto value = read(memory, 0x19d48, 1), detail = read(memory, 0x19d1a, 1);
    const auto cached_value = read(memory, 0x1be88, 4), cached_detail = read(memory, 0x1be8c, 4);
    const auto offset = read(memory, 0x1c5da, 2);
    if (!value || !detail || !cached_value || !cached_detail || !offset
        || (*offset != 0x0d22 && *offset != 0x0c33)) {
        result.error = "Deuteros News wait mode operands or language are unowned";
        return result;
    }
    const auto next_value = 0x80000000U | *value;
    const auto next_detail = 0xf0U + (*detail == 0 ? 1U + (*value != 0 ? 1U : 0U) : 0U);
    result.value = next_value;
    result.detail = next_detail;
    result.stop_before_address = 0x2239e;
    if (*cached_value != next_value || *cached_detail != next_detail) {
        const auto applied = memory.apply({"deuteros-news-wait-mode-"
            + std::to_string(previous.generation) + "-" + std::to_string(previous.selection_sequence)
            + "-" + std::to_string(memory.revision()), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be88},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_value},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1be8c},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, next_detail}}});
        if (!applied.accepted) { result.error = applied.error; return result; }
        result.cache_updated = true;
        result.stream_target = static_cast<std::uint32_t>(0x1c482 + static_cast<std::int16_t>(*offset));
        result.stop_before_address = 0x1fb9a;
    }
    result.accepted = true;
    return result;
}

// The changed cache tail-dispatches the same source stream as the action
// return. Apply only its bounded cursor/blank prefix before $1ff08.
[[nodiscard]] inline DeuterosAmigaActionReturnEonResult
advance_deuteros_amiga_news_wait_stream(const DeuterosAmigaNewsWaitModeEonResult& previous,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, const std::uint64_t host_event_count,
    NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaActionReturnEonResult result;
    const auto offset = read(memory, 0x1c5da, 2);
    const auto stream = offset == 0x0c33 ? 0x1d0b5U : offset == 0x0d22 ? 0x1d1a4U : 0U;
    if (!previous.accepted || !previous.cache_updated || previous.original_execution_observed
        || !previous.generation || previous.generation != graphics.generation || !previous.selection_sequence
        || !host_event_count || previous.stop_before_address != 0x1fb9a || !stream
        || previous.stream_target != stream || !(previous.value & 0x80000000U)
        || read(memory, 0x1be88, 4) != previous.value || read(memory, 0x1be8c, 4) != previous.detail
        || read(memory, 0x1f97c, 4) != 0x1c482 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f168, 4) != graphics.display_base || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || !matches(memory, stream, 14, "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f")
        || !matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
        || !matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
        || !matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
        || !matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
        || !matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
        || !matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
        || !matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
        || !matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc")) {
        result.error = "Deuteros News wait stream lacks its owned caller or source";
        const auto mark = [&result](bool valid, const char* name) {
            if (!valid) result.error += std::string(" ") + name;
        };
        mark(previous.accepted && previous.cache_updated && !previous.original_execution_observed
            && previous.generation && previous.generation == graphics.generation && previous.selection_sequence
            && host_event_count && previous.stop_before_address == 0x1fb9a, "caller");
        mark(stream && previous.stream_target == stream && (previous.value & 0x80000000U), "target");
        mark(read(memory, 0x1be88, 4) == previous.value && read(memory, 0x1be8c, 4) == previous.detail, "cache");
        mark(read(memory, 0x1f97c, 4) == 0x1c482 && read(memory, 0x1f98e, 1) == 0
            && read(memory, 0x1f99c, 4) == 0x1f46e && read(memory, 0x1f9a0, 4) == 1, "renderer");
        mark(read(memory, 0x1f168, 4) == graphics.display_base && graphics.display_byte_count == 0x7d00
            && static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U <= 0x1000000U, "display");
        mark(stream && matches(memory, stream, 14,
            "0759c155d502195c74bef8b0ab33f630d38fbcd5b94fb9e5e6a63e36068d007f"), "stream");
        mark(matches(memory, 0x1fb9a, 0x18, "173ecec3e880b6b6d9022567622548e25629dd23d671f6f8f9e46fe700edcbbb")
            && matches(memory, 0x1fa00, 0x40, "d059ef11b33642b1552eea10313a2d80200339498892d9d90cfdaf0822cf998e")
            && matches(memory, 0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660")
            && matches(memory, 0x1f9b8, 0x1a, "d15a4fe158160fd3aee3a439755fa108a403d09bd0d92c72ce0fea3505c1f3e5")
            && matches(memory, 0x1f9d2, 0x1a, "f488d16abd19300d49deeb62d7d4227c0bdbb1b0d40b7bc305383414f1d195d3")
            && matches(memory, 0x1fe3c, 0x18, "59c2d528a565a523205ce7506fa7e1c7ba8c26a2e6a7246c28ee5b7607f8837e")
            && matches(memory, 0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548")
            && matches(memory, 0x1f46e, 8, "af5570f5a1810b7af78caf4bc70a660f0df51e42baf91d4de5b2328de0e83dfc"), "code");
        return result;
    }
    const auto row = read(memory, stream + 2U, 1), column = read(memory, stream + 1U, 1);
    const auto bg = memory.read_linear_range(0x1f8ec, 8);
    const auto foreground = read(memory, 0x1f96c, 4);
    if (!row || !column || !bg || !foreground || !memory.read_linear_range(*foreground, 8)
        || *row >= 0x31U || *column + 18U > 0x28U) {
        result.error = "Deuteros News wait stream cursor or colour is unowned";
        return result;
    }
    const auto offset_bytes = *row * 0xa0U + *column;
    const auto cursor = (graphics.display_base & 0xffff0000U)
        | ((graphics.display_base + offset_bytes) & 0xffffU);
    if (cursor != graphics.display_base + offset_bytes || offset_bytes + 7U * 0x28U + 18U > 0x1f40U) {
        result.error = "Deuteros News wait stream exceeds its owned display";
        return result;
    }
    auto next = memory;
    const auto id = "deuteros-news-wait-stream-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence) + "-" + std::to_string(host_event_count);
    using Width = MemoryTransferElementWidth;
    NativeRuntimeEffectBatch effects{id, true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f98c}, Width::byte, NativeRuntimeByteOrder::big_endian, 0},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword, NativeRuntimeByteOrder::big_endian, cursor},
        {3, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f970}, Width::longword, NativeRuntimeByteOrder::big_endian, 0x1f8ec}}};
    for (std::uint32_t x = 0; x < 18; ++x)
        for (std::uint32_t y = 0; y < 8; ++y)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = cursor + x + y * 0x28U + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) {
                    result.error = "Deuteros News wait stream pixels are unowned"; return result;
                }
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    Width::byte, NativeRuntimeByteOrder::big_endian, (*bg)[plane * 2U + 1U]});
            }
    const auto drawn = next.apply(effects);
    if (!drawn.accepted) { result.error = drawn.error; return result; }
    const auto advanced = next.apply({id + "-advance", true, {{1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974},
        Width::longword, NativeRuntimeByteOrder::big_endian, cursor + 18U}}});
    if (!advanced.accepted) { result.error = advanced.error; return result; }
    const auto restored = next.apply({id + "-return", true, {
        {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f974}, Width::longword,
            NativeRuntimeByteOrder::big_endian, cursor},
        {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1f96c}, Width::longword,
            NativeRuntimeByteOrder::big_endian, 0x1f964}}});
    if (!restored.accepted) { result.error = restored.error; return result; }
    memory = std::move(next);
    result.checkpoint = {previous.generation, host_event_count, stream, cursor, 0x1ff08, 18, true, false};
    result.accepted = true;
    return result;
}

struct DeuterosAmigaNewsWaitInputEonResult {
    bool accepted = false;
    std::string error;
    std::uint64_t generation = 0, selection_sequence = 0, host_event_count = 0;
    std::uint32_t stop_before_address = 0;
    std::uint16_t input_word = 0;
    bool waiting_for_release = false, selector_resumed = false, original_execution_observed = false;
};

// Only an unchanged mode or the direct flag branch can reach the input
// gate. A held button requires a later host event before the local return.
namespace deuteros_news_wait_input_detail {
[[nodiscard]] inline DeuterosAmigaNewsWaitInputEonResult
advance(const DeuterosAmigaNewsWaitModeEonResult& previous,
    const std::optional<DeuterosAmigaNewsWaitInputEonResult>& waiting,
    const std::uint64_t host_event_count, NativeRuntimeMemory& memory, bool text_returned) {
    using namespace deuteros_action_button_detail;
    DeuterosAmigaNewsWaitInputEonResult result;
    const bool direct = previous.stop_before_address == 0x223aa;
    if (!previous.accepted || previous.original_execution_observed || !previous.generation
        || !previous.selection_sequence || !host_event_count
        || (!direct && (text_returned
            ? (!previous.cache_updated || previous.stop_before_address != 0x1fb9a)
            : (previous.stop_before_address != 0x2239e || previous.cache_updated)))
        || (direct && text_returned)
        || !matches(memory, 0x223aa, 6, "e3aa7a4d401639d9a17c8eac660d2c74622a8ca289e964d67d175bc05dcd2808")
        || !matches(memory, 0x223b2, 0xa, "cd789178acb73646c629ca80732152d9a27e917d5159e37c3aa84a7d1967dd5e")
        || (!direct && (!matches(memory, 0x2239e, 6, "bd92e66d8ab61d098ff131eafe765873d3c423b57e6245e6700345620473c8ae")
            || !matches(memory, 0x1f3e0, 0x18, "9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
            || !matches(memory, 0x2022a, 0xe, "d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379")
            || !matches(memory, 0x20238, 0xe, "6de2c5ae891568f3f3dbb28e97e5a06370b0ab8751a1efa2417bcf78b37032d4")))) {
        result.error = "Deuteros News wait input lacks its owned caller or code";
        return result;
    }
    const auto flag = read(memory, 0x222be, 1), input = read(memory, 0x1ffd4, 2);
    if (!flag || (direct ? !*flag : *flag != 0) || !input
        || (waiting && (!waiting->accepted || !waiting->waiting_for_release
            || waiting->generation != previous.generation || waiting->selection_sequence != previous.selection_sequence
            || host_event_count <= waiting->host_event_count))) {
        result.error = "Deuteros News wait input state or host event is unowned";
        return result;
    }
    const auto inhibit = read(memory, 0x1ee16, 1);
    if (!direct && !inhibit) { result.error = "Deuteros News input inhibit is unowned"; return result; }
    result.generation = previous.generation;
    result.selection_sequence = previous.selection_sequence;
    result.host_event_count = host_event_count;
    result.input_word = static_cast<std::uint16_t>(*input);
    result.accepted = true;
    if (!direct && !*inhibit && (*input & 3U)) {
        result.waiting_for_release = true;
        result.stop_before_address = 0x1f3ea;
        return result;
    }
    if (!direct) {
        const auto sprite = read(memory, 0x1ffd8, 1);
        if (!sprite || *sprite > 1) {
            result.accepted = false;
            result.error = "Deuteros News input graphics state is unowned";
            return result;
        }
        if (!*sprite) {
            // $20238 must activate the sprite before $2022e can clear
            // the transition and $223aa can dispatch the input.
            result.stop_before_address = 0x20238;
            return result;
        }
    }
    auto next = memory;
    NativeRuntimeEffectBatch effects{"deuteros-news-wait-input-" + std::to_string(previous.generation)
        + "-" + std::to_string(previous.selection_sequence) + "-" + std::to_string(host_event_count), true, {}};
    effects.effects.push_back({1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x222be},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    if (!direct) effects.effects.push_back({2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0});
    const auto applied = next.apply(effects);
    if (!applied.accepted) { result.accepted = false; result.error = applied.error; return result; }
    // LSR.B #2 puts the original bit 1 in carry for BCC at $223ba.
    result.selector_resumed = !(*input & 2U);
    result.stop_before_address = result.selector_resumed ? 0x223f0U : 0x223bcU;
    memory = std::move(next);
    return result;
}
} // namespace deuteros_news_wait_input_detail

[[nodiscard]] inline DeuterosAmigaNewsWaitInputEonResult
advance_deuteros_amiga_news_wait_input(const DeuterosAmigaNewsWaitModeEonResult& previous,
    const std::optional<DeuterosAmigaNewsWaitInputEonResult>& waiting,
    const std::uint64_t host_event_count, NativeRuntimeMemory& memory) {
    return deuteros_news_wait_input_detail::advance(previous, waiting, host_event_count, memory, false);
}

} // namespace eon
