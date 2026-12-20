#include "engine/millennium_dos_title_mcga_dispatch_eon.hpp"
#include "data/sha256.hpp"

#include <stdexcept>

namespace eon {
MillenniumDosTitleMcgaDispatch execute_millennium_dos_title_mcga_dispatch(
    const std::span<const std::uint8_t> titles, const std::span<const std::uint8_t> driver,
    const MillenniumDosTitleMcgaDrawPrefix& prefix, const std::uint16_t cs,
    const std::uint16_t ds, const NativeRuntimeMemory& memory) {
    if (!prefix.generation || !cs || !ds || titles.size() != 7022
        || to_hex(sha256(titles)) != "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6"
        || driver.size() != 4366 || to_hex(sha256(driver))
            != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228")
        throw std::runtime_error("MCGA title dispatch lacks admitted media");
    const auto byte = [&](std::uint16_t seg, std::uint16_t off) {
        const auto value = memory.read_dos_owned_byte(seg, off);
        if (!value) throw std::runtime_error("MCGA title dispatch byte is not owned");
        return *value;
    };
    const auto word = [&](std::uint16_t seg, std::uint16_t off) {
        if (off == 0xffffU) throw std::runtime_error("MCGA title dispatch word wraps");
        return static_cast<std::uint16_t>(byte(seg, off) | (unsigned(byte(seg, off + 1U)) << 8U));
    };
    for (unsigned i = 0; i < 13; ++i)
        if (byte(cs, static_cast<std::uint16_t>(0x0122U + i)) != titles[0x22U + i])
            throw std::runtime_error("MCGA title wrapper differs");
    for (unsigned i = 0; i < 7; ++i)
        if (byte(cs, static_cast<std::uint16_t>(0x1761U + i)) != titles[0x1661U + i])
            throw std::runtime_error("MCGA title call differs");
    for (unsigned i = 0; i < 0x22; ++i)
        if (byte(ds, static_cast<std::uint16_t>(i)) != driver[i])
            throw std::runtime_error("MCGA driver dispatcher differs");
    if (word(0, 0x244) != 0 || word(0, 0x246) != ds || word(ds, 0x3e) != 0x0705
        || word(cs, 0x133d) != prefix.width || word(cs, 0x133f) != prefix.height
        || word(cs, 0x1341) != prefix.buffer_offset)
        throw std::runtime_error("MCGA title dispatch is detached from owned state");
    // Eon COM stack policy matches the verified first outer title CALL.
    // CALL, five wrapper saves, INT frame, and dispatcher CALL consume 22 bytes.
    const auto call_sp = static_cast<std::uint16_t>(prefix.loading_glyph || prefix.outer_pass >= 5 ? 0xd9f6 : 0xd9f8);
    const auto handler_sp = static_cast<std::uint16_t>(call_sp - 2U - 10U - 6U - 2U);
    constexpr std::uint16_t bx = 0x1349;
    MillenniumDosTitleMcgaDispatch result;
    result.generation = prefix.generation;
    result.handler = 0x0705;
    result.return_ip = 0x1767;
    result.handler_sp = handler_sp;
    result.effects = {"millennium-title-mcga-dispatch-" + std::to_string(prefix.generation)
        + "-" + std::to_string(prefix.sequence), true, {}};
    const auto available = static_cast<std::uint16_t>(0x0140U - word(cs, bx + 8U));
    const auto width = word(cs, bx + 0x10U);
    if (available < width) {
        result.effects.effects.push_back({1, {NativeRuntimeAddressSpace::dos_segmented, cs, 0x1359},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, available});
    }
    if (available == 0 || available >= 0x8000U || width == 0 || width >= 0x8000U)
        throw std::runtime_error("MCGA title dispatch is outside the positive clipping route");
    // $071d..$072a selects a driver-local mode byte before register setup.
    const auto selector = byte(cs, bx + 0x12U);
    const auto mode = byte(ds, static_cast<std::uint16_t>(0x00b0U + selector));
    result.effects.effects.push_back({result.effects.effects.size() + 1U,
        {NativeRuntimeAddressSpace::dos_segmented, ds, 0x07b9},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, mode});
    // The setup routine reads only the descriptor fields at BX+4..+17.
    // Snapshot that bounded range with the preceding clipping write applied.
    NativeRuntimeMemory descriptor_memory;
    NativeRuntimeEffectBatch descriptor{"millennium-title-mcga-descriptor-"
        + std::to_string(prefix.generation) + "-" + std::to_string(prefix.sequence), true, {}};
    for (std::uint16_t offset = bx + 4U; offset <= bx + 0x11U; ++offset) {
        auto value = byte(cs, offset);
        if (available < width && offset == 0x1359U) value = static_cast<std::uint8_t>(available);
        if (available < width && offset == 0x135aU) value = static_cast<std::uint8_t>(available >> 8U);
        descriptor.effects.push_back({descriptor.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, cs, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    }
    const auto snapshot = descriptor_memory.apply(descriptor);
    if (!snapshot.accepted) throw std::runtime_error(snapshot.error);
    // LDS SI,ES:[BX]; MOV AX,[SI+2]; MOV DI,AX; LDS SI,[SI+4].
    const auto pointer_offset = word(cs, bx);
    const auto pointer_segment = word(cs, bx + 2U);
    const auto ax = word(pointer_segment, static_cast<std::uint16_t>(pointer_offset + 2U));
    const auto si = word(pointer_segment, static_cast<std::uint16_t>(pointer_offset + 4U));
    const auto nested_segment = word(pointer_segment, static_cast<std::uint16_t>(pointer_offset + 6U));
    result.setup = execute_millennium_dos_post_gx_mcga_setup(driver,
        {ax, bx, ds, 0x03da, si, ax, nested_segment, cs, cs, handler_sp}, descriptor_memory);
    return result;
}
}
