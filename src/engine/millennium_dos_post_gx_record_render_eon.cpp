#include "engine/millennium_dos_post_gx_record_render_eon.hpp"
#include "engine/millennium_dos_gx_mode4_planar.hpp"
#include "engine/millennium_dos_gx_type_two_decode.hpp"
#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"
#include "data/sha256.hpp"

#include <algorithm>
#include <exception>
#include <vector>

namespace eon {

MillenniumDosPostGxRecordRenderResult MillenniumDosPostGxRecordRenderEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> gx,
    const MillenniumDosPostGxRecordLoadCheckpoint& loaded,
    const std::uint16_t decoded_segment, const std::uint16_t decoded_paragraphs,
    const std::uint16_t planar_segment, const std::uint16_t planar_paragraphs,
    const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxRecordRenderResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!loaded.generation || !loaded.game_segment || !loaded.eon_owned
        || loaded.original_dos_observed || loaded.index >= 180 || loaded.source_offset < 6
        || (loaded.index == 0 && (loaded.source_offset != 6 || loaded.payload_bytes != 3433))
        || !loaded.payload_bytes || loaded.next_address != 0x44a9
        || !loaded.buffer_segment || !decoded_segment || !planar_segment
        || decoded_segment == planar_segment || decoded_segment == loaded.buffer_segment
        || planar_segment == loaded.buffer_segment || decoded_segment == loaded.game_segment
        || planar_segment == loaded.game_segment || decoded_paragraphs != 0x1000
        || planar_paragraphs != 0x0fa1 || game.size() != 54391 || gx.size() != 312748
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || to_hex(sha256(gx)) != "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f")
        return reject("Post-GX rendering is detached from the admitted record or buffers");
    if (loaded.base_direct && (loaded.energy_direct || loaded.index >= 180))
        return reject("Base occupied GX is detached");
    const auto research = loaded.research_status
        ? millennium_dos_research_status_sprite_geometry(loaded.index) : std::nullopt;
    if (loaded.research_status && (!research || loaded.energy_direct || loaded.base_direct))
        return reject("Research status GX is detached");
    if (loaded.energy_direct && !admit_millennium_dos_energy_gx(game, gx, memory, loaded.game_segment, loaded.index))
        return reject("Energy direct GX rendering is detached from its source");

    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto word = [&](const std::uint16_t offset) -> std::optional<std::uint16_t> {
        const auto lo = read(loaded.game_segment, offset);
        const auto hi = read(loaded.game_segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    const auto matches = [&](const std::uint16_t address, const std::size_t length) {
        for (std::size_t i = 0; i < length; ++i) {
            const auto value = read(loaded.game_segment, static_cast<std::uint16_t>(address + i));
            if (!value || *value != game[static_cast<std::size_t>(address) - 0x100U + i])
                return false;
        }
        return true;
    };
    const auto decoded_offset = word(0x010a), decoded_owner = word(0x010c);
    const auto planar_offset = word(0x010e), planar_owner = word(0x0110);
    const auto record_offset = word(0x1058), record_owner = word(0x105a);
    const auto mode = read(loaded.game_segment, 0xda05);
    if (!decoded_offset || *decoded_offset || !decoded_owner || *decoded_owner != decoded_segment
        || !planar_offset || *planar_offset || !planar_owner || *planar_owner != planar_segment
        || !record_offset || *record_offset || !record_owner || *record_owner != loaded.buffer_segment
        || !mode || (*mode != 1 && *mode != 4)
        || ((loaded.energy_direct || loaded.base_direct) && *mode != 4) || !matches(0x44a6, 0xe3)
        || !matches(0x4589, 0x3e) || !matches(0x45ce, 0x14c))
        return reject("Post-GX rendering code or buffer pointers are not owned");

    std::vector<std::uint8_t> record(loaded.payload_bytes + 28U);
    for (std::size_t i = 0; i < record.size(); ++i) {
        const auto value = read(loaded.buffer_segment, static_cast<std::uint16_t>(i));
        if (!value || *value != gx[loaded.source_offset + i])
            return reject("Post-GX rendering record differs from its owned source");
        record[i] = *value;
    }
    const auto field = [&](const std::size_t at) {
        return static_cast<unsigned>(record[at]) | (static_cast<unsigned>(record[at + 1U]) << 8U);
    };
    const auto width = field(0x16), height = field(0x18), compressed = field(0x1a);
    const auto unwritten_tail = field(0x14);
    // GX11's $44c7 subtraction leaves two decoded bytes untouched. Its
    // planar conversion subsequently reads them from the existing buffer.
    const bool gx11_tail = loaded.index == 11 && loaded.source_offset == 0x7d69
        && width == 167 && height == 320 && unwritten_tail == 2;
    const auto energy_geometry = loaded.energy_direct ? millennium_dos_energy_gx_geometry(loaded.index) : std::nullopt;
    if (record[4] != 2 || !width || !height || width * height > 0xffffU || (unwritten_tail && !gx11_tail)
        || (research && (width != research->rows || height != research->columns || unwritten_tail))
        || (loaded.energy_direct && (!energy_geometry || width != energy_geometry->rows || height != energy_geometry->columns))
        || (loaded.index == 0 && (width != 33 || height != 240))
        || compressed > record.size() - 28U)
        return reject("Post-GX rendering descriptor is outside the admitted first record");
    const auto table_offset = 28U + compressed + ((record[0] & 1U) ? 0x300U : 0U)
        + static_cast<unsigned>(record[1]) + 1U;
    if (table_offset >= record.size()) return reject("Post-GX translation table is unavailable");
    try {
        // The source's LODSW can read one look-ahead byte at the end of
        // the packed stream. It remains within the admitted record.
        auto image = decode_millennium_dos_gx_type_two(record);
        if (gx11_tail && *mode == 4) {
            if (image.indices.size() != width * height - unwritten_tail)
                return reject("Post-GX decoded tail differs from the admitted descriptor");
            for (std::size_t i = image.indices.size(); i < width * height; ++i) {
                const auto existing = read(decoded_segment, static_cast<std::uint16_t>(i));
                if (!existing) return reject("Post-GX decoded tail is not owned");
                image.indices.push_back(*existing);
            }
        }
        if (image.indices.size() != width * height || (loaded.index == 0
            && (image.next_source_byte != 2549 || image.next_source_high_nibble || to_hex(sha256(image.indices))
                != "c0ffac56689363df6c0ac5b63a4efe4cbd16ceb9997a2efdf9b5b9288c358f08")))
            return reject("Post-GX decoded image differs from the admitted first record");
        const auto table = std::span<const std::uint8_t>(record).subspan(table_offset,
            std::min<std::size_t>(256U, record.size() - table_offset));
        // Mode 1 executes CS:XLAT followed by STOSB back into the decoded
        // buffer ($45ba..$45c0). Mode 4 converts into the separate planar buffer.
        std::optional<MillenniumDosGxMode4PlanarImage> planar;
        if (*mode == 4)
            planar = millennium_dos_gx_mode4_planar(image.indices,
                static_cast<std::uint16_t>(width), static_cast<std::uint16_t>(height), table);
        const bool valid_mcga = *mode == 1 && std::all_of(image.indices.begin(), image.indices.end(),
            [&](const std::uint8_t index) { return index < table.size(); });
        if ((!planar && !valid_mcga) || image.indices.size() > static_cast<unsigned>(decoded_paragraphs) * 16U
            || (planar && planar->bytes.size() > static_cast<unsigned>(planar_paragraphs) * 16U))
            return reject("Post-GX planar output exceeds its owned buffers or table");

        auto& out = result.checkpoint;
        out.generation = loaded.generation;
        out.game_segment = loaded.game_segment;
        out.index = loaded.index;
        out.energy_direct = loaded.energy_direct;
        out.base_direct = loaded.base_direct;
        out.research_status = loaded.research_status;
        if (loaded.energy_direct || loaded.base_direct || loaded.research_status) out.next_address = 0x5b08;
        out.decoded_segment = decoded_segment;
        out.planar_segment = planar_segment;
        out.width = static_cast<std::uint16_t>(width);
        out.height = static_cast<std::uint16_t>(height);
        out.mcga = *mode == 1;
        out.plane_stride = planar ? planar->plane_stride : 0;
        result.effects = {"millennium-dos-post-gx-render-" + std::to_string(out.generation)
            + "-" + std::to_string(out.index), true, {}};
        const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
            const MemoryTransferElementWidth size, const std::uint16_t value) {
            result.effects.effects.push_back({result.effects.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, segment, offset}, size,
                NativeRuntimeByteOrder::little_endian, value});
        };
        const auto byte = [&](const std::uint16_t offset, const std::uint8_t value) {
            put(out.game_segment, offset, MemoryTransferElementWidth::byte, value);
        };
        const auto store_word = [&](const std::uint16_t offset, const std::uint16_t value) {
            put(out.game_segment, offset, MemoryTransferElementWidth::word, value);
        };
        store_word(0x4362, out.width);
        store_word(0x4364, out.height);
        store_word(0x4346, static_cast<std::uint16_t>(width * height));
        store_word(0x44a4, static_cast<std::uint16_t>(width * height - field(0x14)));
        byte(0x44a3, static_cast<std::uint8_t>(record[1] + 1U));
        byte(0x4369, record[3]);
        byte(0x44a2, record[4]);
        if (planar) store_word(0x45c8, out.plane_stride);
        // The source copies 256 translation bytes, but only the bytes read
        // by the file operation are owned. Every used lookup was checked.
        for (std::size_t i = 0; i < table.size(); ++i)
            byte(static_cast<std::uint16_t>(0x436aU + i), table[i]);
        // MCGA translates the decoded indices in place before returning.
        // Publish the resulting bytes once in the atomic Eon batch.
        if (planar)
            for (std::size_t i = 0; i < image.indices.size(); ++i)
                put(decoded_segment, static_cast<std::uint16_t>(i), MemoryTransferElementWidth::byte,
                    image.indices[i]);
        if (planar) {
            for (std::size_t i = 0; i < planar->bytes.size(); ++i)
                put(planar_segment, static_cast<std::uint16_t>(i), MemoryTransferElementWidth::byte,
                    planar->bytes[i]);
        } else {
            for (std::size_t i = 0; i < image.indices.size(); ++i)
                put(decoded_segment, static_cast<std::uint16_t>(i), MemoryTransferElementWidth::byte,
                    table[image.indices[i]]);
        }
        result.accepted = true;
        return result;
    } catch (const std::exception&) {
        return reject("Post-GX type-2 decode rejected the admitted record");
    }
}

} // namespace eon
