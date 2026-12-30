#include "engine/millennium_dos_post_gx_record_load_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxRecordLoadResult MillenniumDosPostGxRecordLoadEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxIndexSetupCheckpoint& previous,
    const MillenniumDosPostGxDirectoryEonCheckpoint& directory,
    const std::uint16_t buffer_segment, const std::uint16_t buffer_paragraphs,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxRecordLoadResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || previous.index >= 180 || previous.count != 180
        || previous.scaled_offset != previous.index * 6U || previous.next_target != 0x44a6
        || (previous.research_status ? (previous.base_direct || previous.energy_direct || previous.index < 0x7d
                || previous.index > 0x89 || previous.next_call != 0x5b05)
            : previous.base_direct ? (previous.energy_direct || previous.next_call != 0x5b05)
            : previous.energy_direct ? (previous.next_call != 0x5b05
                || (previous.index != 0x89 && previous.index != 0x8a)) : previous.next_call != 0x5b37)
        || previous.next_target != 0x44a6 || directory.generation != previous.generation
        || directory.game_segment != previous.game_segment || !directory.eon_owned
        || directory.original_dos_observed || !directory.buffer_segment
        || directory.entry_count != 180 || directory.directory_offset != 0x4bd3c
        || directory.directory_bytes != 2160 || !buffer_segment || buffer_paragraphs != 0x1000
        || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("Post-GX record load is detached from the admitted caller or media");

    const auto read = [&](const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(offset), hi = read(static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | static_cast<unsigned>(*hi) << 8U);
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto directory_offset = word(0x1046), directory_segment = word(0x1048);
    const auto buffer_offset = word(0x1058), actual_buffer = word(0x105a);
    if (!directory_offset || *directory_offset != 0 || !directory_segment
        || *directory_segment != directory.buffer_segment || !buffer_offset || *buffer_offset != 0
        || !actual_buffer || *actual_buffer != buffer_segment || !matches(0x5b1f, 27)
        || !matches(0x44a6, 3) || !matches(0x48f5, 140) || !matches(0x053a, 32)
        || (previous.energy_direct && (!matches(0x5ae9, 0x36) || !matches(0x5b3a, 0x4b)))
        || (previous.base_direct && (!matches(previous.index == 0x7c || previous.index == 0x7d ? 0x5a7b : 0x5a44,
                previous.index == 0x7c || previous.index == 0x7d ? 0x21 : 0x37) || !matches(0x5b04, 0x0b)
            || read(0x55ae) != (previous.index == 0x7c || previous.index == 0x7d ? 0 : 1) || read(0xda05) != 4))
        || (previous.research_status && (!matches(0x5a9c, 0x21) || !matches(0x5b04, 0x0b)
            || read(0x55ae) != 0 || (read(0xda05) != 1 && read(0xda05) != 4)))
        || !matches(0x0574, 34) || !matches(0x0596, 20))
        return reject("Post-GX record loader or destination pointers are not owned");

    const auto position = static_cast<std::uint16_t>(previous.index * 12U);
    const std::size_t entry = directory.directory_offset + position;
    for (std::uint16_t i = 0; i < 12; ++i) {
        const auto value = memory.read_byte({NativeRuntimeAddressSpace::dos_segmented,
            directory.buffer_segment, static_cast<std::uint16_t>(position + i)});
        if (!value || *value != gx[entry + i])
            return reject("Post-GX record directory differs from the admitted library");
    }
    const auto offset_at = [&](const std::size_t at) {
        return static_cast<std::uint32_t>(gx[at]) | static_cast<std::uint32_t>(gx[at + 1]) << 8U
            | static_cast<std::uint32_t>(gx[at + 2]) << 16U
            | static_cast<std::uint32_t>(gx[at + 3]) << 24U;
    };
    const auto offset = offset_at(entry);
    const auto end = previous.index + 1U < directory.entry_count
        ? offset_at(entry + 12U) : directory.directory_offset;
    if ((previous.index == 0 && offset != 6) || offset < 6 || end <= offset
        || end > directory.directory_offset || end - offset < 28)
        return reject("Post-GX record source range is invalid");
    const auto field = [&](const std::size_t at) {
        return static_cast<unsigned>(gx[offset + at]) | static_cast<unsigned>(gx[offset + at + 1]) << 8U;
    };
    const auto flags = gx[offset];
    const auto palette_count = static_cast<unsigned>(gx[offset + 1]) + 1U;
    const auto payload = field(0x14) + field(0x1a) + ((flags & 1U) ? 0x300U : 0U)
        + ((flags & 2U) ? palette_count : 0U) + ((flags & 4U) ? palette_count : 0U)
        + ((flags & 8U) ? palette_count : 0U);
    // $4932..$497a reads the header followed by the calculated byte count
    // from the file. The next directory offset is not a read limit. In the
    // admitted GX11 entry that read extends two bytes into the next header.
    if ((flags & 0xf0U) || payload > directory.directory_offset - offset - 28U
        || payload + 28U > static_cast<unsigned>(buffer_paragraphs) * 16U)
        return reject("Post-GX record payload exceeds its source or owned buffer");

    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.index = previous.index; out.buffer_segment = buffer_segment;
    out.energy_direct = previous.energy_direct;
    out.base_direct = previous.base_direct;
    out.research_status = previous.research_status;
    out.source_offset = offset; out.payload_bytes = payload;
    result.effects = {"millennium-dos-post-gx-record-" + std::to_string(out.generation)
        + "-" + std::to_string(out.index) + "-" + std::to_string(memory.revision()), true, {}};
    for (std::uint32_t i = 0; i < payload + 28U; ++i) {
        result.effects.effects.push_back({i + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, buffer_segment, i},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, gx[offset + i]});
    }
    result.accepted = true;
    return result;
}

} // namespace eon
