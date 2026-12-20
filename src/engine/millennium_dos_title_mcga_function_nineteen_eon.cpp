#include "engine/millennium_dos_title_mcga_function_nineteen_eon.hpp"
#include "data/millennium_dos_video_driver.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {
MillenniumDosTitleMcgaFunctionNineteenResult
execute_millennium_dos_title_mcga_function_nineteen(
    const std::span<const std::uint8_t> driver_bytes,
    const std::span<const std::uint8_t> title_bytes,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const std::uint64_t generation,
    const std::uint16_t title_segment, const MillenniumDosParagraphAllocation& scratch,
    const NativeRuntimeMemory& memory) {
    if (!generation || !title_segment || !driver.load_segment
        || driver.driver_kind != MillenniumDosVideoDriverKind::mcga
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.vector_segment != driver.load_segment
        || scratch.generation != generation || !scratch.allocation_id
        || scratch.paragraph_count != 0x100 || !scratch.segment
        || scratch.provenance != MillenniumDosParagraphProvenance::native_compatibility_arena
        || driver_bytes.size() != 4366 || to_hex(sha256(driver_bytes))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"
        || title_bytes.size() != 7022 || to_hex(sha256(title_bytes))
            != "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6")
        throw std::runtime_error("MCGA title function-$19 lacks admitted media or scratch");
    const auto profile = parse_millennium_dos_video_driver(driver_bytes, MillenniumDosVideoDriverKind::mcga);
    if (profile.function_nineteen_address != 0x9ee || title_bytes[0xef3] != 0x8c
        || title_bytes[0xefd] != 0xb8 || title_bytes[0xefe] != 0x19
        || title_bytes[0xf00] != 0xe8)
        throw std::runtime_error("MCGA title function-$19 dispatch identity changed");
    const auto byte = [&](std::uint16_t segment, std::uint16_t offset) {
        const auto value = memory.read_dos_owned_byte(segment, offset);
        if (!value) throw std::runtime_error("MCGA title function-$19 input is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) {
        if (offset == 0xffff) throw std::runtime_error("MCGA title function-$19 word wraps");
        return static_cast<std::uint16_t>(byte(segment, offset)
            | (static_cast<unsigned>(byte(segment, offset + 1U)) << 8U));
    };
    // The title writes CS to $ff1 before calling the wrapper.
    const auto count = word(title_segment, 0xfeb);
    const auto source = word(title_segment, 0xfef);
    const auto source_segment = word(title_segment, 0xff1);
    const auto selector = byte(title_segment, 0xfed);
    const auto index = byte(title_segment, 0xfe9);
    if (count != 255 || source != 0x14c || source_segment != title_segment
        || selector != 0 || index != 0 || byte(driver.load_segment, 0x9c7) != 0
        || byte(driver.load_segment, 0x1e5) != 0)
        throw std::runtime_error("MCGA title function-$19 is outside the admitted black-DAC route");
    const auto scratch_base = static_cast<std::uint32_t>(scratch.segment) * 16U;
    const auto overlaps = [&](std::uint16_t segment, std::uint32_t size) {
        const auto base = static_cast<std::uint32_t>(segment) * 16U;
        return scratch_base < base + size && base < scratch_base + 4096U;
    };
    if (scratch_base < 0x500 || scratch_base + 4096U > 0x100000
        || overlaps(title_segment, 65536) || overlaps(driver.load_segment, 4366))
        throw std::runtime_error("MCGA title function-$19 scratch overlaps owned code");
    // Check every source byte read by REP MOVSW before publishing the
    // Eon-owned DAC result. The driver transforms scratch only on this route.
    for (unsigned i = 0; i < 766; ++i) (void)byte(source_segment, static_cast<std::uint16_t>(source + i));
    MillenniumDosTitleMcgaFunctionNineteenResult result;
    result.generation = generation;
    result.driver_segment = driver.load_segment;
    result.title_segment = title_segment;
    result.count = count;
    result.first_dac_index = index;
    result.eon_black_dac_prefix = true;
    result.effects = {"millennium-title-mcga-function-19-" + std::to_string(generation), true, {}};
    const auto put = [&](std::uint16_t offset, MemoryTransferElementWidth width, unsigned value) {
        result.effects.effects.push_back({result.effects.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, driver.load_segment, offset},
            width, NativeRuntimeByteOrder::little_endian, value});
    };
    put(0x9c6, MemoryTransferElementWidth::byte, 0);
    put(0x9bc, MemoryTransferElementWidth::word, 0xfec);
    put(0x1e4, MemoryTransferElementWidth::byte, 0);
    put(0xb5c, MemoryTransferElementWidth::word, count);
    for (unsigned i = 0; i < count; ++i)
        result.dac_writes.push_back({static_cast<std::uint8_t>(index + i), 0x14c, {0, 0, 0}});
    return result;
}
}
