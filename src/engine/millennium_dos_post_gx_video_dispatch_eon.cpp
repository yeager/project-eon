#include "engine/millennium_dos_post_gx_video_dispatch_eon.hpp"

#include "data/millennium_dos_game_flow.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosPostGxVideoDispatchEonResult MillenniumDosPostGxVideoDispatchEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const std::uint64_t generation,
    const std::uint16_t game_segment, const std::uint8_t record_byte) {
    MillenniumDosPostGxVideoDispatchEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    try {
        const auto caller = parse_millennium_dos_startup_post_gx_loader_boundary(game);
        const auto wrapper = parse_millennium_dos_private_int91_wrapper(game);
        const auto profile = parse_millennium_dos_video_driver(driver_bytes, driver.driver_kind);
        const bool ega = driver.driver_kind == MillenniumDosVideoDriverKind::ega640;
        const auto handler = static_cast<std::uint16_t>(ega ? 0x1199 : 0x10b9);
        const auto slot = static_cast<std::size_t>(profile.dispatch_table_address) + 0x44U;
        if (generation == 0 || game_segment == 0 || !driver.load_segment
            || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
            || !driver.eon_owned_vector_installed || driver.vector_segment != driver.load_segment
            || driver.vector_offset != 0 || driver.interrupt_number != 0x91
            || caller.ax_literal != 0x22 || caller.bx_literal != 0xd1a0
            || caller.private_call_address != 0xd340
            || caller.private_call_target != wrapper.entry_address
            || slot + 2U > driver_bytes.size()
            || (static_cast<unsigned>(driver_bytes[slot])
                | static_cast<unsigned>(driver_bytes[slot + 1U]) << 8U) != handler)
            return reject("Post-GX video dispatch is detached from the admitted caller or driver");
        const auto expected = ega
            ? "7f1626420ec5b947674138975d8e33a9404fbbdad212acba925353378dc1c392"
            : "6a16e1df16a0f5605bb5d67b11093bfd51234766dd37a99a2ddc358be4939e21";
        const std::size_t size = ega ? 27U : 20U;
        if (handler + size > driver_bytes.size()
            || to_hex(sha256(driver_bytes.subspan(handler, size))) != expected)
            return reject("Post-GX video handler differs from its admitted span");
        auto& out = result.checkpoint;
        out.generation = generation;
        out.game_segment = game_segment;
        out.driver_segment = driver.load_segment;
        out.handler_address = handler;
        out.helper_call_address = static_cast<std::uint16_t>(handler + 3U);
        out.helper_address = static_cast<std::uint16_t>(ega ? 0x678 : 0x666);
        out.record_byte = record_byte;
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return reject("Post-GX video dispatch source is not admitted");
    }
}

MillenniumDosPostGxVideoHelperEonResult MillenniumDosPostGxVideoDispatchEon::resolve_helper(
    const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxVideoHelperEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    const bool ega = dispatch.handler_address == 0x1199;
    if (!dispatch.generation || !dispatch.driver_segment || !dispatch.eon_owned_dispatch
        || dispatch.original_interrupt_observed
        || (!ega && dispatch.handler_address != 0x10b9)
        || dispatch.helper_call_address != dispatch.handler_address + 3U
        || dispatch.helper_address != (ega ? 0x678 : 0x666))
        return reject("Post-GX helper is detached from its video dispatch");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            dispatch.driver_segment, offset});
    };
    std::vector<std::uint8_t> code;
    const std::size_t size = ega ? 31U : 27U;
    for (std::size_t i = 0; i < size; ++i) {
        const auto value = read(static_cast<std::uint16_t>(dispatch.helper_address + i));
        if (!value) return reject("Post-GX video helper code is not initialized");
        code.push_back(*value);
    }
    const auto expected = ega
        ? "15544c1ae33a631e03b85114ae99df98acbca27cf43e8bcb0c72d1031da07a04"
        : "31abe7cebe0a9fca4b7efca96e5d76636b878c28e59999e3b473df21e0dcf182";
    if (to_hex(sha256(code)) != expected)
        return reject("Post-GX video helper code differs from its admitted span");
    const auto limit = read(ega ? 0x8a : 0xac);
    if (!limit || *limit > (ega ? 4 : 8))
        return reject("Post-GX video helper limit is unavailable or outside its table");
    auto& out = result.checkpoint;
    out.generation = dispatch.generation;
    out.driver_segment = dispatch.driver_segment;
    out.limit = *limit;
    out.next_address = static_cast<std::uint16_t>(dispatch.helper_call_address + 3U);
    out.carry = dispatch.record_byte >= *limit;
    if (!out.carry) {
        unsigned index = dispatch.record_byte;
        if (ega) {
            const auto translated = read(static_cast<std::uint16_t>(0x8eU + index));
            if (!translated || *translated > 0x7f)
                return reject("Post-GX EGA video table index is unavailable");
            index = *translated;
        }
        const auto base = (ega ? 0x6eU : 0x80U) + index * 4U;
        const auto low = read(static_cast<std::uint16_t>(base));
        const auto high = read(static_cast<std::uint16_t>(base + 1U));
        const auto dx_low = read(static_cast<std::uint16_t>(base + 2U));
        const auto dx_high = read(static_cast<std::uint16_t>(base + 3U));
        if (!low || !high || !dx_low || !dx_high)
            return reject("Post-GX video address table is not initialized");
        out.returned_ax = static_cast<std::uint16_t>(*low | static_cast<unsigned>(*high) << 8U);
        out.returned_dx = static_cast<std::uint16_t>(*dx_low | static_cast<unsigned>(*dx_high) << 8U);
    }
    result.accepted = true;
    return result;
}

MillenniumDosPostGxDisplayClearEonResult MillenniumDosPostGxVideoDispatchEon::clear_display(
    const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
    const MillenniumDosPostGxVideoHelperEonCheckpoint& helper) {
    MillenniumDosPostGxDisplayClearEonResult result;
    const bool ega = dispatch.handler_address == 0x1199;
    if (!dispatch.generation || helper.generation != dispatch.generation
        || helper.driver_segment != dispatch.driver_segment || !helper.eon_owned
        || helper.carry || !helper.returned_ax || !helper.returned_dx
        || *helper.returned_ax != 0 || *helper.returned_dx != 0xa000
        || (!ega && dispatch.handler_address != 0x10b9)
        || !dispatch.eon_owned_dispatch || dispatch.original_interrupt_observed) {
        result.error = "Post-GX display clear requires the admitted full-screen address";
        return result;
    }
    auto& out = result.checkpoint;
    out.generation = dispatch.generation; out.driver_segment = dispatch.driver_segment;
    out.target_segment = *helper.returned_dx; out.target_offset = *helper.returned_ax;
    out.ega = ega; out.byte_count = 64000U;
    result.effects = {"millennium-dos-post-gx-display-clear-" + std::to_string(out.generation), true, {}};
    result.effects.effects.reserve(out.byte_count);
    if (ega) {
        for (std::uint8_t plane = 0; plane < 4; ++plane)
            for (std::uint32_t offset = 0; offset < 16000; ++offset)
                result.effects.effects.push_back({result.effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::ega_planar, plane, offset},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    } else {
        for (std::uint32_t offset = 0; offset < 64000; ++offset)
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, std::uint16_t{0xa000}, offset},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0});
    }
    result.accepted = true;
    return result;
}

MillenniumDosPostGxSelectorEonResult MillenniumDosPostGxVideoDispatchEon::complete_video_return(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxVideoDispatchEonCheckpoint& dispatch,
    const MillenniumDosPostGxVideoHelperEonCheckpoint& helper,
    const NativeRuntimeMemory& memory, const MillenniumDosPostGxDisplayClearEonCheckpoint* clear) {
    MillenniumDosPostGxSelectorEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!dispatch.generation || helper.generation != dispatch.generation
        || helper.driver_segment != dispatch.driver_segment || !helper.eon_owned
        || (helper.carry && (helper.returned_ax || helper.returned_dx || clear))
        || (!helper.carry && (!clear || !clear->eon_owned || clear->generation != dispatch.generation
            || clear->driver_segment != dispatch.driver_segment || clear->byte_count != 64000))
        || helper.display_effects_applied || !dispatch.eon_owned_dispatch
        || dispatch.original_interrupt_observed)
        return reject("Post-GX carry return is detached from the video helper");
    try {
        const auto selector = parse_millennium_dos_post_int91_caller_selector(game);
        const auto mode = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            dispatch.game_segment, selector.source_byte_address});
        if (!mode || selector.first_call_address != 0xd373 || selector.first_call_target != 0x6c52)
            return reject("Post-GX selector lacks its owned mode byte");
        auto& out = result.checkpoint;
        out.generation = dispatch.generation;
        out.game_segment = dispatch.game_segment;
        // The rejected helper preserves the initial AL read. The successful
        // clear explicitly zeros AX before returning to the dispatcher.
        out.private_return_ax = helper.carry ? dispatch.record_byte : 0;
        out.mode = *mode;
        if (*mode == selector.first_compare_value) {
            out.selected_ax = 0x12; out.selected_dx = 0x50;
        } else if (*mode == selector.second_compare_value) {
            out.selected_ax = 0x14; out.selected_dx = 0xa0;
        } else if (*mode == selector.third_compare_value) {
            out.selected_ax = 0x0f; out.selected_dx = 0x140;
        } else {
            out.selected_ax = 0x0e; out.selected_dx = 0x28;
        }
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return reject("Post-GX selector source is not admitted");
    }
}

MillenniumDosPostGxGameInitEonResult MillenniumDosPostGxVideoDispatchEon::initialize_game_vectors(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxOverlayEonCheckpoint& overlay,
    const std::uint16_t game_segment, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxGameInitEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!overlay.generation || !overlay.eon_owned || overlay.original_adapter_return_observed
        || overlay.next_call != 0xd376 || overlay.next_target != 0xd152 || !game_segment
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX game initialization is detached from its admitted caller");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(game_segment, static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd152, 45, "3f527dfe0c99f5f7597c5b6fe1e040ece450b74f118c69ee5d3146fce154fe7d")
        || !matches(0x4048, 56, "f4959ad52fbffbbadce78cede6f67b7709d12a5e82fbbd99e5b529a18633f651")
        || !matches(0x4080, 8, "d224a2b11c7f7ab9a156c622b00ec0de019dc5b127ea9ab73b868e6ac341d67e"))
        return reject("Post-GX game initialization code differs from its admitted spans");
    const auto mode = read(game_segment, 0xda05);
    if (!mode) return reject("Post-GX game initialization mode is unavailable");
    std::array<std::uint8_t, 8> prior{};
    bool any = false, missing = false;
    for (std::size_t i = 0; i < prior.size(); ++i) {
        const auto value = read(0, static_cast<std::uint16_t>(i < 4 ? i : 0x10U + i - 4U));
        if (value) { prior[i] = *value; any = true; }
        else missing = true;
    }
    if (any && missing) return reject("Post-GX prior interrupt vectors are partially initialized");
    auto& out = result.checkpoint;
    const auto word = [&](const std::size_t i) {
        return static_cast<std::uint16_t>(prior[i] | static_cast<unsigned>(prior[i + 1U]) << 8U);
    };
    out.generation = overlay.generation;
    out.game_segment = game_segment;
    out.prior_zero_offset = word(0); out.prior_zero_segment = word(2);
    out.prior_four_offset = word(4); out.prior_four_segment = word(6);
    out.preserved_mode = *mode;
    result.effects = {"millennium-dos-post-gx-game-init-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
        const MemoryTransferElementWidth width, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    put(game_segment, 0x4040, MemoryTransferElementWidth::word, out.prior_zero_offset);
    put(game_segment, 0x4042, MemoryTransferElementWidth::word, out.prior_zero_segment);
    put(game_segment, 0x4044, MemoryTransferElementWidth::word, out.prior_four_offset);
    put(game_segment, 0x4046, MemoryTransferElementWidth::word, out.prior_four_segment);
    for (const auto offset : {std::uint16_t{0}, std::uint16_t{0x10}}) {
        put(0, offset, MemoryTransferElementWidth::word, 0x4080);
        put(0, static_cast<std::uint16_t>(offset + 2U), MemoryTransferElementWidth::word, game_segment);
    }
    // The source clears the range, restores the mode byte, then sets three
    // fields. Publish their final values without overlapping batch effects.
    for (std::uint16_t offset = 0xda02; offset < 0xdb48; ++offset) {
        const auto value = static_cast<std::uint8_t>(offset == 0xda05 ? *mode
            : offset == 0xda26 ? 1 : offset == 0xda42 ? 0x80 : offset == 0xdb12 ? 9 : 0);
        put(game_segment, offset, MemoryTransferElementWidth::byte, value);
    }
    result.accepted = true;
    return result;
}

MillenniumDosPostGxBufferEonResult MillenniumDosPostGxVideoDispatchEon::initialize_game_buffer(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxGameInitEonCheckpoint& previous,
    const std::uint16_t allocation_segment, const std::uint16_t allocation_paragraphs,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxBufferEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned_vectors
        || previous.original_dos_observed || previous.next_call != 0xd17c || previous.next_target != 0x942c
        || !allocation_segment || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX buffer is detached from its admitted caller");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    const auto offset = word(0x0112), segment = word(0x0114);
    if (!offset || !segment || *segment != allocation_segment
        || static_cast<unsigned>(*offset) + 0xa50U > static_cast<unsigned>(allocation_paragraphs) * 16U
        || static_cast<unsigned>(*offset) + 0xa50U > 0x10000U)
        return reject("Post-GX buffer pointer leaves its owned allocation");
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd17f, 22, "dcf95d98a9f77b4677258a86e02a7d392eafa44a77e3d9eb9356d39bd49ca4e7")
        || !matches(0x942c, 54, "bdb4baf57d1fe1bf987cc139279fff19f66ed214d435f52527a36fa21745e4ae")
        || !matches(0x93db, 80, "7a97e006ebce93d13930ecbb5698877c6b8e5b39719c56a4c55ef12f9a13081c")
        || !matches(0x939b, 32, "66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925"))
        return reject("Post-GX buffer source differs from its admitted spans");
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.buffer_segment = *segment; out.buffer_offset = *offset;
    out.cleared_bytes = 0xa00; out.copied_bytes = 112;
    result.effects = {"millennium-dos-post-gx-buffer-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t seg, const std::uint16_t at,
        const MemoryTransferElementWidth width, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at}, width,
            NativeRuntimeByteOrder::little_endian, value});
    };
    for (unsigned i = 0; i < 0xa00U; ++i)
        put(*segment, static_cast<std::uint16_t>(*offset + i), MemoryTransferElementWidth::byte, 0);
    for (unsigned i = 0; i < 80; ++i)
        put(*segment, static_cast<std::uint16_t>(*offset + 0xa00U + i),
            MemoryTransferElementWidth::byte, *read(static_cast<std::uint16_t>(0x93dbU + i)));
    for (unsigned i = 0; i < 32; ++i)
        put(previous.game_segment, static_cast<std::uint16_t>(0x93bbU + i),
            MemoryTransferElementWidth::byte, *read(static_cast<std::uint16_t>(0x939bU + i)));
    put(previous.game_segment, 0xda27, MemoryTransferElementWidth::word, 0);
    const auto flag = read(0xda05);
    if (!flag) return reject("Post-GX buffer lacks the preserved mode");
    // The following local caller store indexes $dad8 by ($11-$08).
    put(previous.game_segment, 0xdae1, MemoryTransferElementWidth::byte, 1);
    result.accepted = true;
    return result;
}

std::optional<MillenniumDosPostGxCassetteEonCheckpoint>
MillenniumDosPostGxVideoDispatchEon::complete_no_cassette(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxBufferEonCheckpoint& previous,
    const NativeRuntimeMemory& memory) {
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_bios_observed || previous.next_interrupt != 0xd193
        || previous.request_ax != 0x011b || previous.request_bx != 0xda46
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
                previous.game_segment, static_cast<std::uint16_t>(address + i)});
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd193, 11, "c3414dc1fa1b97ee1f4ab581df09eb96324bc0e6e042aa4f5375834f7a35c64a")
        || !matches(0xd379, 3, "8b329fdd820ab0d74f01874ea64dfe44160b0f0537b177c7880a604a78f5cd9d"))
        return std::nullopt;
    // Both requests have no local branch on the BIOS result. Eon's absent
    // cassette policy returns AH=$86 and CF=1; AL remains unknown.
    MillenniumDosPostGxCassetteEonCheckpoint out;
    out.generation = previous.generation;
    out.game_segment = previous.game_segment;
    return out;
}

MillenniumDosPostGxLocalStateEonResult MillenniumDosPostGxVideoDispatchEon::initialize_local_state(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxCassetteEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxLocalStateEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || previous.original_bios_observed
        || !previous.carry || previous.next_call != 0xd379 || previous.next_target != 0x4f08
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX local state is detached from the admitted caller");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd379, 3, "8b329fdd820ab0d74f01874ea64dfe44160b0f0537b177c7880a604a78f5cd9d")
        || !matches(0xd37c, 3, "fb9e5c3029b0cdcd8a29ff6d9611bccff9e4afb50e692decaef37e7d6f850eea")
        || !matches(0x4f08, 27, "57315cdf3e54915e3400bb9932327ac733145dd719e2cb3b2dd382803dcfcffa")
        || !matches(0x4f01, 6, "4e971c1f92fc38b776834fc099bb9e886361cf906cb7ebd24e5c1dbdeeedc1dc"))
        return reject("Post-GX local state differs from its admitted spans");
    result.checkpoint.generation = previous.generation;
    result.checkpoint.game_segment = previous.game_segment;
    result.effects = {"millennium-dos-post-gx-local-state-" + std::to_string(previous.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t offset, const std::uint8_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (std::uint16_t i = 0; i < 6; ++i) put(static_cast<std::uint16_t>(0xda14U + i),
        *read(static_cast<std::uint16_t>(0x4f01U + i)));
    put(0xda1b, 0);
    put(0xda1c, 0x1f);
    result.accepted = true;
    return result;
}

MillenniumDosPostGxLocalRecordEonResult MillenniumDosPostGxVideoDispatchEon::initialize_local_record(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxLocalStateEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxLocalRecordEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.next_call != 0xd37c || previous.next_target != 0x4111
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX local record is detached from the admitted caller");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd37c, 3, "fb9e5c3029b0cdcd8a29ff6d9611bccff9e4afb50e692decaef37e7d6f850eea")
        || !matches(0x4111, 19, "4c9e3d661990b3f0c4bd8ea3f93c4597c577368df5077c175bd030682a3d8c27")
        || !matches(0x4193, 23, "4ba0b942e1365802e494ffb4c6197b875c1f62a93a8da2dbe42f2e0c9c7dd5a3")
        || !matches(0x40d9, 4, "5c5a5d27deb931cfc5803a58ac9327996ed00e654ffc3bb7e6f08d19177a055a"))
        return reject("Post-GX local record differs from its admitted spans");
    const auto low = read(0x40f5), high = read(0x40f6);
    if (!low || !high) return reject("Post-GX local record has no initialized selector word");
    auto& out = result.checkpoint;
    out.generation = previous.generation;
    out.game_segment = previous.game_segment;
    out.selected_word = static_cast<std::uint16_t>(*low | static_cast<unsigned>(*high) << 8U);
    result.effects = {"millennium-dos-post-gx-local-record-" + std::to_string(previous.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t offset, const MemoryTransferElementWidth width,
        const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x4037, MemoryTransferElementWidth::byte, 0);
    put(0x40fb, MemoryTransferElementWidth::byte, 0);
    put(0x40ef, MemoryTransferElementWidth::word, out.selected_word);
    for (std::uint16_t i = 0; i < 4; ++i)
        put(static_cast<std::uint16_t>(0x40f1U + i), MemoryTransferElementWidth::byte,
            *read(static_cast<std::uint16_t>(0x40d9U + i)));
    result.accepted = true;
    return result;
}

MillenniumDosPostGxTimerHookEonResult MillenniumDosPostGxVideoDispatchEon::install_timer_hook(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxLocalRecordEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxTimerHookEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.next_call != 0xd37f || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX timer hook is detached from the admitted caller");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(previous.game_segment, static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd37f, 3, "d9c2750820208d2b22bc36f5d0babd6cc350d01876b7c84efb1d25b438b8c8da")
        || !matches(0xd382, 3, "99b13851203e5099eb4452e389d69ca863b8126e72e88f79e7ae19292871c793")
        || !matches(0x40af, 42, "e86a24091a0756276ed73ba6a1699a8ad1d17d2f9a6e1bd3abee70f179696781")
        || !matches(0x41ac, 8, "ce2057e105feb24e2ce07d9e1047059b18e325978360b33897aa4c9f0e9725c8"))
        return reject("Post-GX timer hook differs from its admitted spans");
    const auto pointer = read(previous.game_segment, 0x403c);
    const auto pointer_hi = read(previous.game_segment, 0x403d);
    const auto segment = read(previous.game_segment, 0x403e);
    const auto segment_hi = read(previous.game_segment, 0x403f);
    if (!pointer || !pointer_hi || !segment || !segment_hi
        || (*pointer | static_cast<unsigned>(*pointer_hi) << 8U) != 0x70
        || *segment || *segment_hi)
        return reject("Post-GX timer hook does not point to the admitted interrupt vector");
    std::array<std::uint8_t, 4> prior{};
    bool any = false, missing = false;
    for (std::uint16_t i = 0; i < 4; ++i) {
        const auto value = read(0, static_cast<std::uint16_t>(0x70U + i));
        if (value) { prior[i] = *value; any = true; } else missing = true;
    }
    if (any && missing) return reject("Post-GX prior timer vector is partially initialized");
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.prior_vector_initialized = any;
    out.prior_offset = static_cast<std::uint16_t>(prior[0] | static_cast<unsigned>(prior[1]) << 8U);
    out.prior_segment = static_cast<std::uint16_t>(prior[2] | static_cast<unsigned>(prior[3]) << 8U);
    result.effects = {"millennium-dos-post-gx-timer-hook-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t seg, const std::uint16_t offset,
        const MemoryTransferElementWidth width, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    // An absent prior vector is explicitly null under Eon's policy.
    put(out.game_segment, 0x4038, MemoryTransferElementWidth::word, out.prior_offset);
    put(out.game_segment, 0x403a, MemoryTransferElementWidth::word, out.prior_segment);
    put(0, 0x70, MemoryTransferElementWidth::word, 0x41ac);
    put(0, 0x72, MemoryTransferElementWidth::word, out.game_segment);
    put(out.game_segment, 0x4088, MemoryTransferElementWidth::byte, 1);
    result.accepted = true;
    return result;
}

MillenniumDosPostGxKeyboardHookEonResult MillenniumDosPostGxVideoDispatchEon::install_keyboard_hook(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxTimerHookEonCheckpoint& previous, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxKeyboardHookEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_bios_observed || previous.next_call != 0xd382
        || previous.next_target != 0x42b2 || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX keyboard hook is detached from the admitted caller");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(previous.game_segment, static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd382, 3, "99b13851203e5099eb4452e389d69ca863b8126e72e88f79e7ae19292871c793")
        || !matches(0xd385, 3, "22f4a823a33ab65839359cc63f3057f7121b780343a46e6a5b05bde8c59e8b2f")
        || !matches(0x42b2, 32, "799c1bce8ed39ed40af8fdcaf1bcf1359bf23556ab971465fe59f3d04cf15302")
        || !matches(0x427c, 54, "8b744c39b570802ee82811fcf923914d2411d0d7ed99afe8286b697b6ae3943f"))
        return reject("Post-GX keyboard hook differs from its admitted spans");
    std::array<std::uint8_t, 4> prior{};
    bool any = false, missing = false;
    for (std::uint16_t i = 0; i < 4; ++i) {
        const auto value = read(0, static_cast<std::uint16_t>(0x24U + i));
        if (value) { prior[i] = *value; any = true; } else missing = true;
    }
    if (any && missing) return reject("Post-GX prior keyboard vector is partially initialized");
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.prior_vector_initialized = any;
    out.prior_offset = static_cast<std::uint16_t>(prior[0] | static_cast<unsigned>(prior[1]) << 8U);
    out.prior_segment = static_cast<std::uint16_t>(prior[2] | static_cast<unsigned>(prior[3]) << 8U);
    result.effects = {"millennium-dos-post-gx-keyboard-hook-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t seg, const std::uint16_t offset, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, offset},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, value});
    };
    // Preserve the prior vector, using the same explicit null policy as the timer hook.
    put(out.game_segment, 0x4278, out.prior_offset);
    put(out.game_segment, 0x427a, out.prior_segment);
    put(0, 0x24, 0x427c);
    put(0, 0x26, out.game_segment);
    result.accepted = true;
    return result;
}

MillenniumDosPostGxDirectoryEonResult MillenniumDosPostGxVideoDispatchEon::load_directory(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxKeyboardHookEonCheckpoint& previous,
    const std::uint16_t allocation_segment, const std::uint16_t allocation_paragraphs,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxDirectoryEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_interrupt_observed || previous.next_call != 0xd385
        || previous.next_target != 0x107a || !allocation_segment || allocation_paragraphs != 0x0fa1
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || gx.size() != 312748 || to_hex(sha256(gx))
            != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("Post-GX directory is detached from the admitted game and library");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length,
        const std::string_view hash) {
        std::vector<std::uint8_t> bytes;
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value) return false;
            bytes.push_back(*value);
        }
        return to_hex(sha256(bytes)) == hash;
    };
    if (!matches(0xd385, 3, "22f4a823a33ab65839359cc63f3057f7121b780343a46e6a5b05bde8c59e8b2f")
        || !matches(0x107a, 35, "c401b451084ef9d7964fcf3c18023dbfe0a94cc8d533060b51d66f413a1f8104")
        || !matches(0x1098, 53, "54e46829f034a9cb321c1f6e3e9d25f62994f549ad983d462a58e7c3921309ee")
        || !matches(0x053a, 32, "f27141d712b6eb8026451907d83fad982c78e95100ab27bacb727f93b7870020")
        || !matches(0x0574, 34, "5e3f5c6232cff4603979868b8193ef2b17efa5182f029603e56c9966a74e3162")
        || !matches(0x0596, 20, "e9506cc5d9ed4acc58e536fb4857b2e07556905d7714e041e976282ccfe5ad71"))
        return reject("Post-GX directory loader differs from its admitted spans");
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    const auto offset = word(0x1042), segment = word(0x1044), name = word(0x1052);
    if (!offset || *offset != 0 || !segment || *segment != allocation_segment
        || !name || *name != 0x104a)
        return reject("Post-GX directory pointer is outside its owned allocation");
    constexpr std::string_view filename = "GX.LIB";
    for (std::size_t i = 0; i <= filename.size(); ++i) {
        const auto value = read(static_cast<std::uint16_t>(*name + i));
        if (!value || *value != (i == filename.size() ? 0 : static_cast<std::uint8_t>(filename[i])))
            return reject("Post-GX directory filename differs from the admitted library");
    }
    const auto count = static_cast<std::uint16_t>(gx[0] | static_cast<unsigned>(gx[1]) << 8U);
    const auto directory = static_cast<std::uint32_t>(gx[2] | static_cast<unsigned>(gx[3]) << 8U)
        | (static_cast<std::uint32_t>(gx[4]) << 16U);
    const auto length = static_cast<std::uint32_t>(count) * 12U;
    if (gx[5] || count != 180 || directory != 0x4bd3c || length != 2160
        || directory > gx.size() || length != gx.size() - directory
        || length > 0x8000 || length > static_cast<unsigned>(allocation_paragraphs) * 16U
        || to_hex(sha256(gx.subspan(directory, length)))
            != "35d6582d61ee8cf79fcd00c35235532192c37286bac7a628c027619ea13107df")
        return reject("Post-GX directory exceeds its admitted source or destination");
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.buffer_segment = allocation_segment; out.entry_count = count;
    out.directory_offset = directory; out.directory_bytes = length;
    result.effects = {"millennium-dos-post-gx-directory-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto put = [&](const std::uint16_t seg, const std::uint16_t at,
        const MemoryTransferElementWidth width, const std::uint16_t value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, seg, at},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    // The header read is overwritten by the subsequent directory read.
    for (std::uint32_t i = 0; i < length; ++i)
        put(allocation_segment, static_cast<std::uint16_t>(i),
            MemoryTransferElementWidth::byte, gx[directory + i]);
    put(previous.game_segment, 0x105c, MemoryTransferElementWidth::word, count);
    put(previous.game_segment, 0xda00, MemoryTransferElementWidth::word, 1);
    result.accepted = true;
    return result;
}

MillenniumDosGameKeyboardEonResult MillenniumDosPostGxVideoDispatchEon::apply_keyboard_event(
    const MillenniumDosPostGxKeyboardHookEonCheckpoint& hook, const std::uint8_t scan_code,
    const bool key_down, const NativeRuntimeMemory& memory) {
    MillenniumDosGameKeyboardEonResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!hook.generation || !hook.game_segment || !hook.eon_owned
        || hook.original_interrupt_observed || hook.next_call != 0xd385
        || hook.next_target != 0x107a || scan_code > 0x7f)
        return reject("Post-GX keyboard event is detached or outside the scan table");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto vector_offset = read(0, 0x24), vector_offset_hi = read(0, 0x25);
    const auto vector_segment = read(0, 0x26), vector_segment_hi = read(0, 0x27);
    if (!vector_offset || !vector_offset_hi || !vector_segment || !vector_segment_hi
        || (*vector_offset | (static_cast<unsigned>(*vector_offset_hi) << 8U)) != 0x427c
        || (*vector_segment | (static_cast<unsigned>(*vector_segment_hi) << 8U)) != hook.game_segment)
        return reject("Post-GX Eon keyboard vector is not installed");
    std::vector<std::uint8_t> handler;
    for (std::uint16_t i = 0; i < 54; ++i) {
        const auto value = read(hook.game_segment, static_cast<std::uint16_t>(0x427cU + i));
        if (!value) return reject("Post-GX Eon keyboard handler is not owned");
        handler.push_back(*value);
    }
    if (to_hex(sha256(handler)) != "8b744c39b570802ee82811fcf923914d2411d0d7ed99afe8286b697b6ae3943f")
        return reject("Post-GX Eon keyboard handler differs from its admitted span");
    const auto state = static_cast<std::uint16_t>(0x2eeaU + scan_code);
    if (!read(hook.game_segment, state) || !read(hook.game_segment, 0x4036))
        return reject("Post-GX Eon keyboard state is not owned");
    auto& out = result.checkpoint;
    out.generation = hook.generation; out.game_segment = hook.game_segment;
    out.state_address = state; out.scan_code = scan_code; out.key_down = key_down;
    result.effects = {"millennium-dos-post-gx-keyboard-event-" + std::to_string(hook.generation)
        + "-" + std::to_string(memory.revision()), true, {}};
    result.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, hook.game_segment, state},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, key_down ? 1U : 0U});
    result.effects.effects.push_back({2, {NativeRuntimeAddressSpace::dos_segmented, hook.game_segment, 0x4036},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, scan_code});
    result.accepted = true;
    return result;
}

} // namespace eon
