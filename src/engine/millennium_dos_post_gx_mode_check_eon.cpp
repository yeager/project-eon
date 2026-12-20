#include "engine/millennium_dos_post_gx_mode_check_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::return_mcga_caller(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxModeResult result;
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || mode.mcga_eon_loader_return != 0x10e1 || mode.mcga_eon_caller_return
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "MCGA caller is detached from the admitted loader return";
        return result;
    }
    for (unsigned i = 0; i < 18; ++i)
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, mode.game_segment, 0xd385U + i})
            != game[0xd285U + i]) {
            result.error = "MCGA caller code differs";
            return result;
        }
    result.checkpoint = mode;
    // The loader returns to the CALL at $d385. The mode-1 branch at
    // $d394 calls $d1a1; its private interrupt remains a new boundary.
    result.checkpoint.mcga_eon_caller_return = 0xd394;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::return_mcga_loader(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxModeResult result;
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || !mode.mcga_eon_bios_returned || mode.mcga_eon_dac_writes.size() != 255
        || mode.mcga_eon_loader_return || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57") {
        result.error = "MCGA loader return lacks the admitted BIOS continuation";
        return result;
    }
    for (unsigned i = 0; i < 5; ++i)
        if (memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, mode.game_segment, 0x112cU + i})
            != game[0x102cU + i]) {
            result.error = "MCGA loader return code differs";
            return result;
        }
    result.checkpoint = mode;
    // POP DS / POP ES sequences restore CS before the local RET at $1130.
    result.checkpoint.mcga_eon_loader_return = 0x10e1;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::apply_mcga_palette(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || mode.original_private_interrupt_observed || mode.next_call != 0x10de
        || mode.next_target != 0x48f5 || !mode.mcga_eon_file_closed
        || !mode.mcga_eon_palette_prepared || mode.mcga_eon_bios_returned
        || !mode.mcga_eon_dac_writes.empty() || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("MCGA BIOS palette request is detached from the prepared record");
    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, mode.game_segment, offset});
    };
    // MOV AX,1012h / ES=CS / DX=014Eh / BX=0 / CX=00FFh precede INT 10h.
    for (unsigned i = 0; i < 16; ++i)
        if (read(static_cast<std::uint16_t>(0x111cU + i)) != game[0x101cU + i])
            return reject("MCGA BIOS palette request code differs");
    result.checkpoint = mode;
    auto& out = result.checkpoint;
    out.mcga_eon_dac_writes.reserve(255);
    for (unsigned i = 0; i < 255; ++i) {
        const auto offset = static_cast<std::uint16_t>(0x14eU + 3U * i);
        const auto r = read(offset), g = read(static_cast<std::uint16_t>(offset + 1U));
        const auto b = read(static_cast<std::uint16_t>(offset + 2U));
        if (!r || !g || !b || *r > 63 || *g > 63 || *b > 63)
            return reject("MCGA BIOS palette source is not owned RGB6");
        out.mcga_eon_dac_writes.push_back({static_cast<std::uint8_t>(i), offset, {*r, *g, *b}});
    }
    // Eon's virtual VGA applies the requested DAC entries and returns to $112c.
    for (unsigned i = 0; i < 5; ++i)
        if (read(static_cast<std::uint16_t>(0x112cU + i)) != game[0x102cU + i])
            return reject("MCGA BIOS palette return code differs");
    out.mcga_eon_bios_returned = true;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::prepare_mcga_palette(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxModeCheckpoint& mode, const NativeRuntimeMemory& memory,
    NativeRuntimeEffectBatch& effects) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || mode.original_private_interrupt_observed || mode.next_call != 0x10de
        || mode.next_target != 0x48f5 || mode.mcga_eon_file_handle != 1
        || !mode.mcga_eon_file_closed || mode.mcga_eon_seek_offset != 3467
        || !mode.mcga_eon_record_segment || mode.mcga_eon_payload_bytes != 3433
        || mode.mcga_eon_palette_prepared || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("MCGA palette preparation is detached from the admitted record");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    for (unsigned i = 0; i < 0x50; ++i)
        if (read(mode.game_segment, static_cast<std::uint16_t>(0x10e1U + i))
            != game[0xfe1U + i]) return reject("MCGA palette preparation code differs");
    for (unsigned i = 0; i < 3461; ++i)
        if (read(*mode.mcga_eon_record_segment, static_cast<std::uint16_t>(i)) != gx[6U + i])
            return reject("MCGA record differs from admitted media");
    constexpr unsigned header = 6, palette = header + 28 + 2521;
    if (gx[header] != 15 || gx[header + 1] != 47 || gx[header + 2] != 255
        || gx[header + 0x14] != 0 || gx[header + 0x15] != 0
        || gx[header + 0x1a] != (2521 & 255) || gx[header + 0x1b] != (2521 >> 8))
        return reject("MCGA palette layout differs from the admitted record");
    effects = {"millennium-dos-mcga-palette-" + std::to_string(mode.generation), true, {}};
    for (unsigned i = 0; i < 768; i += 2)
        effects.effects.push_back({i / 2U + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, mode.game_segment, 0x14eU + i},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian,
            static_cast<std::uint16_t>(gx[palette + i] | static_cast<unsigned>(gx[palette + i + 1]) << 8U)});
    result.checkpoint = mode;
    result.checkpoint.mcga_eon_palette_prepared = true;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::finish_mcga_loader(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxModeCheckpoint& mode,
    const std::uint16_t buffer_segment, const std::uint16_t buffer_paragraphs,
    const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || mode.original_private_interrupt_observed || mode.next_call != 0x10de
        || mode.next_target != 0x48f5 || mode.mcga_first_source_offset != 6U
        || mode.mcga_filename_offset != 0x104a || mode.mcga_eon_file_handle != 1
        || mode.mcga_eon_seek_offset != 34U || mode.mcga_eon_file_closed
        || mode.mcga_eon_record_segment != buffer_segment || mode.mcga_eon_payload_bytes != 3433U
        || !buffer_segment || buffer_paragraphs != 0x1000 || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("MCGA payload read is detached from the admitted header");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto matches = [&](const std::uint16_t offset, const unsigned length) {
        for (unsigned i = 0; i < length; ++i)
            if (read(mode.game_segment, static_cast<std::uint16_t>(offset + i))
                != game[static_cast<std::size_t>(offset) - 0x100U + i]) return false;
        return true;
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(mode.game_segment, offset);
        const auto hi = read(mode.game_segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    if (word(0x1058) != 0 || word(0x105a) != buffer_segment
        || !matches(0x4944, 61) || !matches(0x0574, 34) || !matches(0x0596, 20))
        return reject("MCGA payload loader code or destination is not owned");
    constexpr unsigned source = 6, header_size = 28, payload = 3433;
    if (source + header_size + payload != 3467 || source + header_size + payload > gx.size()
        || header_size + payload > buffer_paragraphs * 16U)
        return reject("MCGA payload exceeds its source or destination");
    for (unsigned i = 0; i < header_size; ++i)
        if (read(buffer_segment, static_cast<std::uint16_t>(i)) != gx[source + i])
            return reject("MCGA payload header differs from the admitted library");
    effects = {"millennium-dos-mcga-payload-" + std::to_string(mode.generation), true, {}};
    effects.effects.reserve(payload);
    for (unsigned i = 0; i < payload; ++i)
        effects.effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, buffer_segment, header_size + i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
            gx[source + header_size + i]});
    result.checkpoint = mode;
    result.checkpoint.mcga_eon_seek_offset = 3467;
    result.checkpoint.mcga_eon_file_closed = true;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::read_mcga_header(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxModeCheckpoint& mode,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
    const std::uint16_t buffer_segment, const std::uint16_t buffer_paragraphs,
    const NativeRuntimeMemory& memory, NativeRuntimeEffectBatch& effects) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (mode.mode != 1 || !mode.eon_owned || mode.original_bios_observed
        || mode.original_private_interrupt_observed || mode.next_call != 0x10de
        || mode.next_target != 0x48f5 || mode.mcga_first_source_offset != 6U
        || mode.mcga_filename_offset != 0x104a || mode.mcga_eon_file_handle != 1
        || mode.mcga_eon_seek_offset != 6U || mode.mcga_eon_file_closed
        || mode.mcga_eon_record_segment || mode.mcga_eon_payload_bytes
        || directory.generation != mode.generation || directory.game_segment != mode.game_segment
        || !directory.eon_owned || directory.original_dos_observed || !directory.buffer_segment
        || directory.entry_count != 180 || directory.directory_offset != 0x4bd3c
        || directory.directory_bytes != 2160 || !buffer_segment || buffer_paragraphs != 0x1000
        || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("MCGA header read is detached from the admitted loader");
    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(mode.game_segment, offset);
        const auto hi = read(mode.game_segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    const auto matches = [&](const std::uint16_t offset, const unsigned length) {
        for (unsigned i = 0; i < length; ++i)
            if (read(mode.game_segment, static_cast<std::uint16_t>(offset + i))
                != game[static_cast<std::size_t>(offset) - 0x100U + i]) return false;
        return true;
    };
    if (word(0x1046) != 0 || word(0x1048) != directory.buffer_segment
        || word(0x1052) != 0x104a || word(0x1058) != 0 || word(0x105a) != buffer_segment
        || !matches(0x48f5, 140) || !matches(0x053a, 32) || !matches(0x0574, 34)
        || !matches(0x0596, 20))
        return reject("MCGA header loader code or destination is not owned");
    if (directory.directory_offset > gx.size()
        || directory.directory_bytes > gx.size() - directory.directory_offset)
        return reject("MCGA directory exceeds the admitted library");
    for (unsigned i = 0; i < directory.directory_bytes; ++i)
        if (read(directory.buffer_segment, static_cast<std::uint16_t>(i))
            != gx[directory.directory_offset + i])
            return reject("MCGA directory differs from the admitted library");
    constexpr std::uint32_t source = 6, header_size = 0x1c;
    if (source + header_size > directory.directory_offset || header_size > buffer_paragraphs * 16U)
        return reject("MCGA header exceeds its source or destination");
    const auto field = [&](const unsigned at) {
        return static_cast<unsigned>(gx[source + at]) | static_cast<unsigned>(gx[source + at + 1]) << 8U;
    };
    const auto flags = gx[source];
    const auto colors = static_cast<unsigned>(gx[source + 1]) + 1U;
    const auto payload = field(0x14) + field(0x1a) + ((flags & 1U) ? 0x300U : 0U)
        + ((flags & 2U) ? colors : 0U) + ((flags & 4U) ? colors : 0U) + ((flags & 8U) ? colors : 0U);
    if ((flags & 0xf0U) || payload > buffer_paragraphs * 16U - header_size
        || payload > directory.directory_offset - source - header_size)
        return reject("MCGA header payload exceeds its source or destination");
    effects = {"millennium-dos-mcga-header-" + std::to_string(mode.generation), true, {}};
    for (unsigned i = 0; i < header_size; ++i)
        effects.effects.push_back({i + 1U, {NativeRuntimeAddressSpace::dos_segmented, buffer_segment, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, gx[source + i]});
    result.checkpoint = mode;
    result.checkpoint.mcga_eon_record_segment = buffer_segment;
    result.checkpoint.mcga_eon_payload_bytes = payload;
    result.checkpoint.mcga_eon_seek_offset = source + header_size;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::open_mcga_loader(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxModeCheckpoint& mode,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory, const NativeRuntimeMemory& memory) {
    auto result = prepare_mcga_loader(game, mode, directory, memory);
    if (!result.accepted) return result;
    result.accepted = false;
    if (!mode.mcga_first_source_offset || !mode.mcga_filename_offset || mode.mcga_eon_file_handle
        || mode.mcga_eon_seek_offset || mode.mcga_eon_file_closed
        || directory.directory_offset > gx.size()
        || directory.directory_bytes > gx.size() - directory.directory_offset
        || gx.size() != 312748 || to_hex(sha256(gx))
            != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f") {
        result.error = "MCGA open is detached from the admitted GX library";
        return result;
    }
    for (unsigned i = 0; i < directory.directory_bytes; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            directory.buffer_segment, i});
        if (!value || *value != gx[directory.directory_offset + i]) {
            result.error = "MCGA directory differs from the admitted GX library";
            return result;
        }
    }
    // The Eon read-only backend owns the handle and seek position.
    result.checkpoint.mcga_eon_file_handle = 1;
    result.checkpoint.mcga_eon_seek_offset = *mode.mcga_first_source_offset;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::prepare_mcga_loader(
    const std::span<const std::uint8_t> game, const MillenniumDosPostGxModeCheckpoint& mode,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (mode.mode != 1 || mode.next_call != 0x10de || mode.next_target != 0x48f5
        || mode.ax != 0 || !mode.eon_owned || mode.generation != directory.generation
        || mode.game_segment != directory.game_segment || !directory.eon_owned
        || directory.entry_count != 180 || directory.directory_bytes != 2160
        || game.size() != 54391 || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("MCGA loader is detached from the admitted mode and directory");
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto word = [&](std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(mode.game_segment, offset);
        const auto hi = read(mode.game_segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](std::uint16_t address, std::size_t size) {
        for (std::size_t i = 0; i < size; ++i)
            if (read(mode.game_segment, static_cast<std::uint16_t>(address + i))
                != game[address - 0x100U + i]) return false;
        return true;
    };
    const auto offset = word(0x1046), segment = word(0x1048), name = word(0x1052);
    if (!matches(0x10db, 6) || !matches(0x48f5, 140) || !offset || *offset != 0
        || !segment || *segment != directory.buffer_segment || !name || *name != 0x104a)
        return reject("MCGA loader code or directory pointer is not owned");
    constexpr std::string_view filename = "GX.LIB";
    for (std::size_t i = 0; i <= filename.size(); ++i)
        if (read(mode.game_segment, static_cast<std::uint16_t>(*name + i))
            != (i == filename.size() ? 0 : static_cast<std::uint8_t>(filename[i])))
            return reject("MCGA loader filename is not owned");
    std::uint32_t source = 0;
    for (unsigned i = 0; i < 6; ++i) {
        const auto value = read(*segment, static_cast<std::uint16_t>(i));
        if (!value) return reject("MCGA loader directory entry is not owned");
        if (i < 4) source |= static_cast<std::uint32_t>(*value) << (8U * i);
    }
    if (source != 6) return reject("MCGA loader first source offset differs from the admitted directory");
    result.checkpoint = mode;
    result.checkpoint.mcga_first_source_offset = source;
    result.checkpoint.mcga_filename_offset = *name;
    result.accepted = true;
    return result;
}

MillenniumDosPostGxModeResult MillenniumDosPostGxModeCheckEon::execute(
    const std::span<const std::uint8_t> game,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxModeResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!directory.generation || !directory.game_segment || !directory.buffer_segment
        || !directory.eon_owned || directory.original_dos_observed
        || directory.next_address != 0x10d3 || directory.entry_count != 180
        || directory.directory_offset != 0x4bd3c || directory.directory_bytes != 2160
        || directory.eon_file_operations != 5 || game.size() != 54391
        || to_hex(sha256(game))
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return reject("Post-GX mode check is detached from the admitted directory");

    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            directory.game_segment, offset});
    };
    // The executable's DOS load image begins at file offset $100. These
    // spans contain only the mode branch and its immediate call setup.
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    if (!matches(0x10d3, 8) || !matches(0xd385, 18)
        || !matches(0x10db, 6) || !matches(0xd1a1, 11) || !matches(0xd1b5, 11))
        return reject("Post-GX mode check code is not owned or differs from the admitted image");

    const auto count_lo = read(0x105c), count_hi = read(0x105d);
    const auto ready_lo = read(0xda00), ready_hi = read(0xda01);
    const auto mode = read(0xda05);
    if (!count_lo || !count_hi || (*count_lo | (static_cast<unsigned>(*count_hi) << 8U)) != 180
        || !ready_lo || !ready_hi || *ready_lo != 1 || *ready_hi != 0 || !mode)
        return reject("Post-GX mode check requires the owned directory and mode byte");

    auto& out = result.checkpoint;
    out.generation = directory.generation;
    out.game_segment = directory.game_segment;
    out.mode = *mode;
    if (*mode == 1) {
        // The loader branches to $10db and prepares AX=0 for the driver.
        // Its return and the caller's subsequent branch remain pending.
        out.boundary = MillenniumDosPostGxModeBoundary::video_driver_call;
        out.next_call = 0x10de;
        out.next_target = 0x48f5;
        out.ax = 0;
    } else {
        // The loader returns immediately. The caller takes the $d1b5
        // branch and prepares the private video setup call at $d1bd.
        out.boundary = MillenniumDosPostGxModeBoundary::video_setup_private_call;
        out.next_call = 0xd1bd;
        out.next_target = 0x0124;
        out.ax = 4;
        out.es = directory.game_segment;
        out.bx = 0xd19f;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
