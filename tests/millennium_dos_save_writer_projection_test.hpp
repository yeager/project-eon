#pragma once

#include "engine/millennium_dos_save_writer_projection.hpp"
#include <cassert>

namespace eon::test {
inline void check_millennium_dos_save_writer_projection(std::span<const std::uint8_t> game) {
    // The new-game clear uses an exclusive end. The load and save
    // transfers have different bounds, so the load cannot justify
    // assigning the new-game padding bytes.
    const auto source = [&](unsigned start, unsigned size) {
        return to_hex(sha256(game.subspan(start - 0x100U, size)));
    };
    const auto immediate = [&](unsigned at) {
        return static_cast<unsigned>(game[at - 0x100U])
            | (static_cast<unsigned>(game[at - 0xffU]) << 8U);
    };
    assert(source(0xd152, 0x2a) == "b03cd652bde2aeb979a8cd3dda3deb407c34604901551bb3e27a1b471dda2832");
    assert(immediate(0xd15a) == 0xdb48 && immediate(0xd15d) == 0xda02);
    assert(source(0xc81a, 0x0f) == "427a8e4d5f13908d10635b44a570a8757b22b081d52062e1f1dd533964ad1992");
    assert(source(0xc6f5, 0x12) == "744868c3b62bc16134edbbf5073e684a49f3a722ae13cc9d7de63e407111491d");
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch seed{"save-writer-projection-fixture", true, {}};
    const auto value = [](unsigned at) { return static_cast<std::uint8_t>(at * 37U + 11U); };
    const auto put = [&](std::uint16_t segment, unsigned at, std::uint8_t b) {
        seed.effects.push_back({seed.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, at},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, b});
    };
    for (unsigned at = 0; at < 0x10000U; ++at) {
        auto b = value(at);
        if ((at >= 0xc675 && at < 0xc6d5) || (at >= 0xc6ea && at < 0xc7e5))
            b = game[at - 0x100U];
        if (at == 0x2fb0) b = 0x56;
        if (at == 0x2fb1 || at == 0x112 || at == 0x113 || at == 0x114) b = 0;
        if (at == 0x115) b = 0x40;
        put(0x3000, at, b);
    }
    for (unsigned i = 0; i < 0xa50; ++i) put(0x4000, i, value(i));
    assert(!project_millennium_dos_save_writer(game, memory, 0x3000));
    assert(memory.apply(seed).accepted);
    const auto bytes = project_millennium_dos_save_writer(game, memory, 0x3000);
    assert(bytes && bytes->size() == 0x2542 && (*bytes)[0] == 0x56 && (*bytes)[1] == 0);
    // Independent original-x86 execution of this fixture, with DOS writes intercepted.
    assert(to_hex(sha256(*bytes)) == "53e341bf8695641bc13fbde358f2807dec72a2f3990a6c257b7754ce89f3e0ea");
    assert((*bytes)[0x147] == 0x56 && (*bytes)[0x21ee] == 0x56);
    for (unsigned i = 0; i < 0xa50; ++i) assert((*bytes)[0x14cU + i] == value(i));
    for (unsigned i = 0; i < 0x14; ++i) assert((*bytes)[0x2097U + i] == value(0x27fcU + i));
    for (unsigned i = 0; i < 6; ++i) assert((*bytes)[0x2125U + i] == value(0xc56cU + 122U + i));
    for (unsigned i = 0; i < 38; ++i) {
        assert((*bytes)[0x20abU + i * 2U] == value(0x2aa6U + i * 0x1cU + 6U));
        assert((*bytes)[0x212bU + i * 4U] == value(0x5dd2U + i * 0x0cU));
        assert((*bytes)[0x212dU + i * 4U] == value(0x5dd8U + i * 0x0cU));
        assert((*bytes)[0x212eU + i * 4U] == value(0x5ddaU + i * 0x0cU));
        assert((*bytes)[0x245eU + i * 4U] == value(0x2aa6U + i * 0x1cU));
        assert((*bytes)[0x24f6U + i * 2U] == value(0x2aaeU + i * 0x1cU));
    }
    assert(parse_millennium_dos_save_layout(*bytes).version == 0x56);
    auto missing = memory;
    NativeRuntimeEffectBatch revoke{"save-writer-revoke-tail", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0x10},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, 0}},
        {{0x30000U + 0xdb48U, 12}}};
    assert(missing.apply(revoke).accepted);
    std::optional<MillenniumDosSaveWriterMissingByte> first_missing;
    const auto inspected = inspect_millennium_dos_save_writer(game, missing, 0x3000, &first_missing);
    assert(inspected && inspected->size() == 0x2542);
    assert(first_missing && first_missing->stream_offset == 0x21ef
        && first_missing->segment == 0x3000 && first_missing->offset == 0xdb48);
    for (unsigned i = 0x21ef; i < 0x21fb; ++i) assert(!(*inspected)[i]);
    assert(!project_millennium_dos_save_writer(game, missing, 0x3000));
    const auto helper_byte = memory.read_dos_owned_byte(0x3000, 0xc695);
    assert(helper_byte);
    NativeRuntimeEffectBatch damaged{"save-writer-damaged-helper", true, {{1,
        {NativeRuntimeAddressSpace::dos_segmented, 0x3000, 0xc695},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian,
        static_cast<std::uint8_t>(*helper_byte ^ 1U)}}};
    assert(memory.apply(damaged).accepted);
    assert(!project_millennium_dos_save_writer(game, memory, 0x3000));
    damaged.id = "save-writer-restored-helper";
    damaged.effects[0].value = *helper_byte;
    assert(memory.apply(damaged).accepted);
    // A different segment can still alias the live CS or video aperture.
    for (const auto& [segment, offset] : {std::pair{0x3100U, 0x0020U},
             {0xa000U, 0x0020U}, {0xfff0U, 0x00f0U}}) {
        NativeRuntimeEffectBatch pointer{"save-writer-alias-" + std::to_string(segment), true, {}};
        const auto word = [&](unsigned at, unsigned v) {
            pointer.effects.push_back({pointer.effects.size() + 1U,
                {NativeRuntimeAddressSpace::dos_segmented, 0x3000, at},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, v});
        };
        word(0x112, offset); word(0x114, segment);
        assert(memory.apply(pointer).accepted);
        assert(!project_millennium_dos_save_writer(game, memory, 0x3000));
    }
}
} // namespace eon::test
