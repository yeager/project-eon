#include "engine/native_runtime_memory.hpp"
#include "engine/deuteros_amiga_title_planar_patch.hpp"
#include "engine/millennium_dos_external_transfer_admission.hpp"
#include "engine/release_runtime.hpp"

#include <array>
#include <cassert>
#include <cstdint>
#include <map>
#include <random>

int main() {
    {
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        using Location = eon::NativeRuntimeLocation;
        eon::NativeRuntimeMemory memory(0x100000);
        const auto location = [](std::uint64_t at) { return Location{Space::linear, std::nullopt, at}; };
        assert(memory.apply({"before-invalidation", true, {
            {1, location(0xffe), Width::longword, Order::big_endian, 0x12345678},
            {2, location(0x1002), Width::word, Order::big_endian, 0xabcd}
        }}).accepted);
        const auto previous = memory;
        eon::NativeRuntimeEffectBatch batch{"forget-unknown", true, {
            {1, location(0x1003), Width::byte, Order::big_endian, 0xee}
        }};
        batch.invalidate_linear_ranges = {{0xfff, 4}};
        assert(memory.apply(batch).accepted);
        assert(memory.read_byte(location(0xffe)) == 0x12);
        for (std::uint64_t at = 0xfff; at < 0x1003; ++at) assert(!memory.read_byte(location(at)));
        assert(memory.read_byte(location(0x1003)) == 0xee);
        assert(previous.read_byte(location(0x1000)) == 0x56);
        assert(!memory.apply(batch).accepted);
        const auto checksum = memory.checksum();
        batch.id = "invalid-overlap";
        batch.invalidate_linear_ranges = {{0x1002, 2}};
        assert(!memory.apply(batch).accepted);
        batch.id = "invalid-ranges";
        batch.invalidate_linear_ranges = {{0xfff, 2}, {0x1000, 2}};
        assert(!memory.apply(batch).accepted);
        batch.id = "invalid-display";
        batch.invalidate_linear_ranges = {{0x9ffff, 2}};
        assert(!memory.apply(batch).accepted);
        batch.id = "invalid-bound";
        batch.invalidate_linear_ranges = {{0xfffff, 2}};
        assert(!memory.apply(batch).accepted && memory.checksum() == checksum);
        batch.id = "forget-only";
        batch.effects.clear();
        batch.invalidate_linear_ranges = {{0xffe, 1}};
        assert(memory.apply(batch).accepted && !memory.read_byte(location(0xffe)));
    }
    {
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        using Location = eon::NativeRuntimeLocation;
        eon::NativeRuntimeMemory memory;
        std::map<Location, std::uint8_t> reference;
        std::mt19937 random(17);
        for (unsigned batch = 0; batch < 80; ++batch) {
            const Location location{Space::linear, std::nullopt, random() % 16384U};
            const auto value = static_cast<std::uint8_t>(random());
            auto snapshot = memory;
            const auto prior = snapshot.read_byte(location);
            const auto before = snapshot.checksum();
            const auto id = "cow-" + std::to_string(batch);
            assert(memory.apply({id, true, {{1, location, Width::byte, Order::big_endian, value}}}).accepted);
            reference[location] = value;
            assert(snapshot.checksum() == before);
            assert(snapshot.read_byte(location) == prior);
            assert(memory.read_byte(location) == value);
            assert(!memory.apply({id, true, {{1, location, Width::byte, Order::big_endian, 0}}}).accepted);
            const auto cells = memory.checkpoint().initialized_bytes;
            assert(cells.size() == reference.size());
            std::uint64_t reference_checksum = 1469598103934665603ULL;
            const auto mix = [&](const std::uint8_t byte) {
                reference_checksum ^= byte;
                reference_checksum *= 1099511628211ULL;
            };
            auto expected = reference.begin();
            for (const auto& cell : cells) {
                assert(cell.location == expected->first && cell.value == expected->second);
                mix(static_cast<std::uint8_t>(expected->first.address_space));
                mix(0);
                for (unsigned shift = 0; shift < 64; shift += 8)
                    mix(static_cast<std::uint8_t>(expected->first.offset >> shift));
                mix(expected->second);
                ++expected;
            }
            assert(memory.checksum() == reference_checksum);
        }
    }
    {
        eon::NativeRuntimeMemory memory;
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        assert(memory.apply({"unordered-pages", true, {
            {1, {Space::linear, std::nullopt, 0x2000}, Width::byte, Order::little_endian, 0x55},
            {2, {Space::linear, std::nullopt, 0xfff}, Width::word, Order::big_endian, 0x1234},
            {3, {Space::linear, std::nullopt, 0x10}, Width::byte, Order::little_endian, 0x77}
        }}).accepted);
        assert((memory.read_linear_range(0xfff, 2)
            == std::optional{std::vector<std::uint8_t>{0x12, 0x34}}));
        const auto before = memory.checkpoint();
        assert(!memory.apply({"unordered-overlap", true, {
            {1, {Space::linear, std::nullopt, 0x1000}, Width::byte, Order::little_endian, 1},
            {2, {Space::linear, std::nullopt, 0xfff}, Width::word, Order::big_endian, 0xabcd}
        }}).accepted);
        assert(memory.checkpoint().initialized_bytes == before.initialized_bytes);
    }
    {
        eon::NativeRuntimeMemory memory;
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        assert(memory.display_revision() == 0);
        assert(memory.apply({"display-cell-ranges", true, {
            {1, {Space::linear, std::nullopt, 0x9ffff}, Width::byte, Order::little_endian, 1},
            {2, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 2},
            {3, {Space::linear, std::nullopt, 0xafa00}, Width::byte, Order::little_endian, 3},
            {4, {Space::dos_segmented, 0x9000, 0xffff}, Width::byte, Order::little_endian, 4},
            {5, {Space::dos_segmented, 0x9001, 0xfff0}, Width::byte, Order::little_endian, 5},
            {6, {Space::dos_segmented, 0xa000, 0}, Width::byte, Order::little_endian, 6},
            {7, {Space::dos_segmented, 0xafa0, 0}, Width::byte, Order::little_endian, 7},
            {8, {Space::ega_planar, 3, 0xffff}, Width::byte, Order::little_endian, 8},
            {9, {Space::dos_segmented, 0x1000, 0}, Width::byte, Order::little_endian, 9}
        }}).accepted);
        const auto cells = memory.display_cells();
        assert(cells.size() == 2);
        assert(cells[0].value == 6 && cells[1].value == 8);
        assert(memory.revision() == 1 && memory.checkpoint().initialized_bytes.size() == 9);
        assert(memory.display_revision() == 1);
        auto snapshot = memory;
        assert(memory.apply({"non-display", true, {
            {1, {Space::linear, std::nullopt, 0x1234}, Width::byte, Order::little_endian, 10}
        }}).accepted);
        assert(memory.display_revision() == 1 && memory.revision() == 2);
        assert(memory.apply({"display-update", true, {
            {1, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 11}
        }}).accepted);
        assert(memory.display_revision() == 2 && snapshot.display_revision() == 1);
        assert(!memory.apply({"display-update", true, {
            {1, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 12}
        }}).accepted && memory.display_revision() == 2);
        assert(memory.read_dos_owned_byte(0xa000, 0) == 11);
        assert(memory.apply({"display-alias-update", true, {
            {1, {Space::dos_segmented, 0x9fff, 0x10}, Width::byte, Order::little_endian, 42}
        }}).accepted);
        assert(memory.read_dos_owned_byte(0xa000, 0) == 42);
        assert(memory.read_dos_owned_byte(0x9fff, 0x10) == 42);
        assert(memory.read_byte({Space::linear, std::nullopt, 0xa0000}) == 11);
        assert(memory.read_byte({Space::dos_segmented, 0xa000, 0}) == 6);
        assert(snapshot.read_dos_owned_byte(0xa000, 0) == 6);
        assert(memory.apply({"display-batch-order", true, {
            {1, {Space::dos_segmented, 0x9fff, 0x10}, Width::byte, Order::little_endian, 43},
            {2, {Space::linear, std::nullopt, 0xa0000}, Width::byte, Order::little_endian, 44},
            {3, {Space::dos_segmented, 0xa000, 0}, Width::byte, Order::little_endian, 45}
        }}).accepted);
        assert(memory.read_dos_owned_byte(0x9fff, 0x10) == 45);
        assert(memory.read_dos_owned_byte(0xa000, 0) == 45);
    }
    {
        eon::NativeRuntimeMemory aperture;
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        assert(!aperture.read_byte({Space::ega_planar, 2, 0xb218}));
        assert(aperture.apply({"ega-offscreen-owned", true, {
            {1, {Space::ega_planar, 2, 0xb218}, Width::byte, Order::little_endian, 0x42},
            {2, {Space::ega_planar, 2, 0xffff}, Width::byte, Order::little_endian, 0x24}
        }}).accepted);
        assert(aperture.read_byte({Space::ega_planar, 2, 0xb218}) == 0x42);
        assert(!aperture.apply({"ega-aperture-overflow", true, {
            {1, {Space::ega_planar, 2, 0xffff}, Width::word, Order::little_endian, 0x1234}
        }}).accepted);
    }
    {
        eon::NativeRuntimeMemory dos;
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        assert(dos.apply({"dos-alias-source", true, {
            {1, {Space::dos_segmented, 0x1000, 0x20}, Width::byte, Order::little_endian, 0x42}
        }}).accepted);
        assert(dos.read_dos_owned_byte(0x1002, 0) == 0x42);
        assert(!dos.read_dos_owned_byte(0x1002, 1));
        assert(!dos.read_dos_owned_byte(0xffff, 0x10));
        assert(dos.apply({"dos-alias-conflict", true, {
            {1, {Space::dos_segmented, 0x1001, 0x10}, Width::byte, Order::little_endian, 0x43}
        }}).accepted);
        assert(!dos.read_dos_owned_byte(0x1002, 0));
    }
    {
        using Space = eon::NativeRuntimeAddressSpace;
        using Width = eon::MemoryTransferElementWidth;
        using Order = eon::NativeRuntimeByteOrder;
        eon::NativeRuntimeMemory memory;
        assert(memory.apply({"old-allocation", true, {
            {1, {Space::dos_segmented, 0x1000, 0x21}, Width::byte, Order::little_endian, 1},
            {2, {Space::dos_segmented, 0x1002, 1}, Width::byte, Order::little_endian, 2},
            {3, {Space::dos_segmented, 0x1000, 0x30}, Width::byte, Order::little_endian, 3},
            {4, {Space::linear, std::nullopt, 0x10021}, Width::byte, Order::little_endian, 4}
        }}).accepted);
        const auto snapshot = memory;
        eon::NativeRuntimeEffectBatch replacement{"replacement", true, {
            {1, {Space::dos_segmented, 0x1002, 0}, Width::byte, Order::little_endian, 9}
        }};
        replacement.replace_dos_ranges = {{0x10020, 0x10}};
        auto invalid = replacement;
        invalid.replace_dos_ranges = {{0xfffff, 2}};
        assert(!memory.apply(invalid).accepted);
        assert(memory.read_byte({Space::dos_segmented, 0x1000, 0x21}) == 1);
        assert(memory.apply(replacement).accepted);
        assert(!memory.read_byte({Space::dos_segmented, 0x1000, 0x21}));
        assert(!memory.read_byte({Space::dos_segmented, 0x1002, 1}));
        assert(!memory.read_dos_owned_byte(0x1000, 0x21));
        assert(memory.read_dos_owned_byte(0x1000, 0x20) == 9);
        assert(memory.read_byte({Space::dos_segmented, 0x1000, 0x30}) == 3);
        assert(memory.read_byte({Space::linear, std::nullopt, 0x10021}) == 4);
        assert(snapshot.read_byte({Space::dos_segmented, 0x1002, 1}) == 2);
    }
    {
        eon::DeuterosAmigaTitlePlanarSurface surface;
        std::array<std::uint32_t, 32> addresses{};
        std::array<std::uint8_t, 32> values{};
        for (std::uint32_t row = 0; row < 8; ++row) {
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                addresses[row * 4 + plane] = 0xb5f0 + row * 0x28 + plane * 0x1f40;
            }
        }
        std::array<eon::RgbColor, 16> palette{};
        palette[0].red = 42;
        assert(!surface.snapshot(palette, 1));
        assert(surface.apply(addresses, values, 1).accepted);
        const auto first = surface.snapshot(palette, 2);
        assert(first && first->rgba[0] == 42 && first->runtime_memory_checksum == 2);
        const auto repeated = surface.snapshot(palette, 3);
        assert(repeated && repeated->rgba == first->rgba && repeated->runtime_memory_checksum == 3);
        palette[0].red = 17;
        const auto recolored = surface.snapshot(palette, 3);
        assert(recolored && recolored->rgba[0] == 17);
        assert(recolored->palette_rgb4_sha256 != first->palette_rgb4_sha256);
        assert(recolored->last_command_generation == first->last_command_generation);
        values[0] = 0x80;
        assert(surface.apply(addresses, values, 2).accepted);
        palette[1].green = 29;
        const auto updated = surface.snapshot(palette, 4);
        assert(updated && updated->rgba[1] == 29 && updated->last_command_generation == 2);
    }
    eon::BoundedMemoryTransferSession transfer({
        0x38a28,0x26cc0,0x1c482,4,4,2,2,
        eon::MemoryTransferElementWidth::longword,0x1000000});
    assert(!eon::make_bounded_memory_transfer_batch(transfer.checkpoint(),"partial"));
    assert(transfer.observe_chunk({1,0x38a28,0,0x26cc0,0x1c482,
        {0x11223344,0xaabbccdd}}).accepted);
    const auto batch=eon::make_bounded_memory_transfer_batch(transfer.checkpoint(),"deuteros-copy");
    assert(batch && batch->fully_admitted && batch->effects.size()==2);

    eon::NativeRuntimeMemory memory;
    assert(memory.apply(*batch).accepted);
    assert(memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1c482})==0x11);
    assert(memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1c485})==0x44);
    assert(memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1c486})==0xaa);
    assert(!memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x1c481}));
    const auto contiguous=memory.read_linear_range(0x1c482,8);
    assert(contiguous&&*contiguous==std::vector<std::uint8_t>({
        0x11,0x22,0x33,0x44,0xaa,0xbb,0xcc,0xdd}));
    assert(memory.revision()==1);
    assert(!memory.read_linear_range(0x1c481,8));
    assert(!memory.read_linear_range(0xffffffffULL,2));
    assert(!memory.apply(*batch).accepted);
    const auto before_rejection=memory.checkpoint();
    const auto assert_rejected_atomically=[&](const eon::NativeRuntimeEffectBatch& candidate) {
        assert(!memory.apply(candidate).accepted);
        const auto after=memory.checkpoint();
        assert(after.initialized_bytes==before_rejection.initialized_bytes);
        assert(after.applied_batch_count==before_rejection.applied_batch_count);
        assert(after.checksum==before_rejection.checksum);
    };

    eon::NativeRuntimeEffectBatch invalid_address_space{"invalid-address-space",true,{{
        1,{static_cast<eon::NativeRuntimeAddressSpace>(2),std::nullopt,0x600},
        eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,0x12}}};
    assert_rejected_atomically(invalid_address_space);

    eon::NativeRuntimeEffectBatch invalid_byte_order{"invalid-byte-order",true,{{
        1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x600},
        eon::MemoryTransferElementWidth::word,static_cast<eon::NativeRuntimeByteOrder>(2),0x1234}}};
    assert_rejected_atomically(invalid_byte_order);

    eon::NativeRuntimeEffectBatch overlap{"overlap",true,{
        {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x400},
            eon::MemoryTransferElementWidth::word,eon::NativeRuntimeByteOrder::big_endian,0x1234},
        {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x401},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::big_endian,0x56},
    }};
    assert(!memory.apply(overlap).accepted);
    assert(memory.checkpoint().initialized_bytes==before_rejection.initialized_bytes);
    assert(memory.checkpoint().checksum==before_rejection.checksum);

    eon::NativeRuntimeEffectBatch gap{"gap",true,{{
        2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x500},
        eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,1}}};
    assert(!memory.apply(gap).accepted);
    eon::NativeRuntimeEffectBatch invented{"invented",false,{{
        1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x500},
        eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,1}}};
    assert(!memory.apply(invented).accepted);

    eon::NativeRuntimeMemory same_memory;
    assert(same_memory.apply(*batch).accepted);
    assert(same_memory.diagnostics().checksum==memory.diagnostics().checksum);
    assert(same_memory.diagnostics().initialized_byte_count==8
        && same_memory.diagnostics().applied_batch_count==1);

    eon::NativeRuntimeMemory overwrite_memory;
    const eon::NativeRuntimeEffectBatch initial_byte{"initial-byte",true,{{
        1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x800},
        eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,0x11}}};
    assert(overwrite_memory.apply(initial_byte).accepted);
    const auto before_overwrite_snapshot = overwrite_memory;
    const auto initial_checksum = overwrite_memory.checksum();
    assert(initial_checksum == overwrite_memory.checkpoint().checksum);
    const eon::NativeRuntimeEffectBatch overwrite_and_add{"overwrite-and-add",true,{
        {1,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x800},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,0x22},
        {2,{eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x801},
            eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,0x33},
    }};
    assert(overwrite_memory.apply(overwrite_and_add).accepted);
    assert(before_overwrite_snapshot.read_byte(
        {eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x800}) == 0x11);
    assert(!before_overwrite_snapshot.read_byte(
        {eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x801}));
    assert(overwrite_memory.checksum() != initial_checksum);
    assert(overwrite_memory.checksum() == overwrite_memory.checkpoint().checksum);
    assert(overwrite_memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x800})==0x22
        &&overwrite_memory.read_byte({eon::NativeRuntimeAddressSpace::linear,std::nullopt,0x801})==0x33);
    const auto before_replay=overwrite_memory.checkpoint();
    assert(!overwrite_memory.apply(overwrite_and_add).accepted);
    const auto after_replay=overwrite_memory.checkpoint();
    assert(after_replay.initialized_bytes==before_replay.initialized_bytes
        &&after_replay.applied_batch_count==before_replay.applied_batch_count
        &&after_replay.checksum==before_replay.checksum);

    // Sorted, reverse and alternating IDs exercise rotations and snapshots.
    // A branch must retain its own replay history after either side advances.
    eon::NativeRuntimeMemory history;
    eon::NativeRuntimeEffectBatch history_batch = initial_byte;
    for (unsigned i = 0; i < 2048; ++i) {
        history_batch.id = "ascending-" + std::to_string(10000U + i);
        assert(history.apply(history_batch).accepted);
    }
    auto history_branch = history;
    for (unsigned i = 0; i < 2048; ++i) {
        history_batch.id = "descending-" + std::to_string(12000U - i);
        assert(history.apply(history_batch).accepted);
        history_batch.id = "alternating-" + std::to_string(i ^ (i >> 1U));
        assert(history_branch.apply(history_batch).accepted);
    }
    assert(history.revision() == 4096 && history_branch.revision() == 4096);
    history_batch.id = "ascending-10000";
    assert(!history.apply(history_batch).accepted && !history_branch.apply(history_batch).accepted);
    history_batch.id = "descending-12000";
    assert(!history.apply(history_batch).accepted && history_branch.apply(history_batch).accepted);
    history_batch.id = "alternating-0";
    assert(history.apply(history_batch).accepted && !history_branch.apply(history_batch).accepted);
    for (unsigned i = 0; i < 2048; ++i) {
        history_batch.id = "ascending-" + std::to_string(10000U + i);
        assert(!history.apply(history_batch).accepted && !history_branch.apply(history_batch).accepted);
        history_batch.id = "descending-" + std::to_string(12000U - i);
        assert(!history.apply(history_batch).accepted);
        history_batch.id = "alternating-" + std::to_string(i ^ (i >> 1U));
        assert(!history_branch.apply(history_batch).accepted);
    }

    eon::MillenniumDosExternalTransferAdmission bdf_transfer(
        eon::MillenniumDosExternalTransferKind::bdf_mode_two_jump);
    assert(bdf_transfer.observe_entry({10,0x0c4b,0x11f7}).accepted);
    assert(bdf_transfer.observe_return({11,0x12cb,0xd40d}).accepted);
    eon::MillenniumDosBdfCheckpoint bdf;
    bdf.terminal_transfer=bdf_transfer.checkpoint();
    bdf.mode_two=eon::MillenniumDosBdfModeTwoCheckpoint{
        eon::MillenniumDosBdfModeTwoState::returned,{0x12cb,0,false,0},
        {{0x12af,0xa000,0x6100,0x1234}}, {}, {}};
    const auto bdf_batch=eon::make_millennium_dos_bdf_effect_batch(bdf,"bdf-zero-copy");
    assert(bdf_batch && bdf_batch->effects.size()==1);
    assert(memory.apply(*bdf_batch).accepted);
    assert(memory.read_byte({eon::NativeRuntimeAddressSpace::dos_segmented,0xa000,0x6100})==0x34);
    assert(memory.read_byte({eon::NativeRuntimeAddressSpace::dos_segmented,0xa000,0x6101})==0x12);
    bdf.terminal_transfer->returned.reset();
    assert(!eon::make_millennium_dos_bdf_effect_batch(bdf,"not-returned"));

    // Exact title-display geometry from the admitted Deuteros v4/v5 trace.
    // The RGB values are the first 16 original RGB4 words at `$1ed24`,
    // expanded nibble-for-nibble rather than replaced with a host palette.
    constexpr std::array<eon::RgbColor,16> title_palette{{
        {0x00,0x00,0x00},{0x99,0xaa,0x77},{0x77,0x88,0x55},{0x55,0x66,0x33},
        {0x33,0x33,0x00},{0xaa,0x00,0x00},{0xcc,0x22,0x00},{0x66,0x00,0x00},
        {0x00,0x22,0x88},{0x00,0xcc,0xff},{0x00,0x88,0x00},{0x88,0x66,0x00},
        {0xff,0xff,0x00},{0xff,0x00,0x00},{0x88,0x00,0x00},{0xff,0xff,0xff},
    }};
    eon::NativeRuntimeEffectBatch patch_batch{"deuteros-planar-patch",true,{}};
    constexpr std::uint32_t patch_base=0xb782;
    for(std::uint32_t row=0;row<8;++row){
        const auto glyph=static_cast<std::uint8_t>(row*0x11U);
        for(std::uint32_t plane=0;plane<4;++plane){
            const auto first=static_cast<std::uint8_t>(0xa0U+plane);
            const auto second=static_cast<std::uint8_t>(0x50U+plane);
            const auto value=static_cast<std::uint8_t>(
                (first&static_cast<std::uint8_t>(~glyph))|(second&glyph));
            patch_batch.effects.push_back({patch_batch.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::linear,std::nullopt,
                    patch_base+row*0x28U+plane*0x1f40U},
                eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::big_endian,value});
        }
    }
    eon::NativeRuntimeMemory patch_memory;
    assert(patch_memory.apply(patch_batch).accepted);
    const auto patch=eon::decode_deuteros_amiga_title_planar_patch(
        patch_memory.checkpoint(),patch_base,6,title_palette);
    assert(patch && patch->pixel_x==16 && patch->pixel_y==10
        && patch->color_indices[0]==15 && patch->color_indices[1]==0
        && patch->color_indices[6]==12 && patch->color_indices[7]==10
        && patch->rgba[0]==0xff && patch->rgba[1]==0xff
        && patch->rgba[2]==0xff && patch->rgba[3]==0xff
        && patch->rgba[4]==0 && patch->rgba[5]==0
        && patch->rgba[6]==0 && patch->rgba[7]==0xff);
    auto incomplete_patch_memory=patch_memory.checkpoint();
    incomplete_patch_memory.initialized_bytes.pop_back();
    assert(!eon::decode_deuteros_amiga_title_planar_patch(
        incomplete_patch_memory,patch_base,6,title_palette));
    assert(!eon::decode_deuteros_amiga_title_planar_patch(
        patch_memory.checkpoint(),0x60000,6,title_palette));

    // The Eon display allocation may be relocated independently of the
    // historical address. A missing plane must not produce opaque pixels.
    auto relocated = patch_memory.checkpoint();
    constexpr std::uint32_t relocation = 0x80000;
    for (auto& cell : relocated.initialized_bytes) cell.location.offset += relocation;
    const auto owned_surface = eon::decode_deuteros_amiga_owned_title_surface(
        relocated, 0xb5f0 + relocation, 6, 1, title_palette);
    const auto pixel_offset = static_cast<std::size_t>(10 * 320 + 16);
    assert(owned_surface && owned_surface->decoded_pixel_count == 64
        && owned_surface->initialized_plane_byte_count == 32
        && owned_surface->color_indices[pixel_offset] == patch->color_indices[0]
        && owned_surface->rgba[pixel_offset * 4 + 3] == 0xff
        && owned_surface->valid_pixels[0] == 0
        && owned_surface->display_trace_bitplanes_sha256.empty());
    relocated.initialized_bytes.pop_back();
    const auto partial_surface = eon::decode_deuteros_amiga_owned_title_surface(
        relocated, 0xb5f0 + relocation, 6, 1, title_palette);
    assert(partial_surface && partial_surface->decoded_pixel_count == 56);
    assert(!eon::decode_deuteros_amiga_owned_title_surface(
        relocated, 0xb5f0 + relocation, 0, 1, title_palette));

    // The native presentation backing retains every admitted patch rather
    // than exposing only the most recent glyph. Missing pixels remain
    // invalid/transparent, and a malformed next patch is atomic.
    std::array<std::uint32_t,32> first_addresses{};
    std::array<std::uint8_t,32> first_values{};
    for(std::size_t index=0;index<first_addresses.size();++index){
        first_addresses[index]=static_cast<std::uint32_t>(
            patch_batch.effects[index].location.offset);
        first_values[index]=static_cast<std::uint8_t>(patch_batch.effects[index].value);
    }
    eon::DeuterosAmigaTitlePlanarSurface surface;
    assert(surface.apply(first_addresses,first_values,6).accepted);
    auto surface_snapshot=surface.snapshot(title_palette,patch_memory.checkpoint().checksum);
    const auto first_pixel=static_cast<std::size_t>(10*320+16);
    assert(surface_snapshot && surface_snapshot->width==320
        && surface_snapshot->height==200
        && surface_snapshot->last_command_generation==6
        && surface_snapshot->applied_patch_count==1
        && surface_snapshot->initialized_plane_byte_count==32
        && surface_snapshot->decoded_pixel_count==64
        && surface_snapshot->valid_pixels.size()==320*200
        && surface_snapshot->color_indices.size()==320*200
        && surface_snapshot->rgba.size()==320*200*4
        && surface_snapshot->valid_pixels[first_pixel]==1
        && surface_snapshot->color_indices[first_pixel]==15
        && surface_snapshot->rgba[first_pixel*4+3]==0xff
        && surface_snapshot->valid_pixels[0]==0
        && surface_snapshot->rgba[3]==0);

    auto malformed_addresses=first_addresses;
    malformed_addresses[17]++;
    assert(!surface.apply(malformed_addresses,first_values,7).accepted);
    assert(surface.snapshot(title_palette,1)->applied_patch_count==1
        && surface.snapshot(title_palette,1)->last_command_generation==6);

    std::array<std::uint32_t,32> second_addresses{};
    std::array<std::uint8_t,32> second_values{};
    constexpr std::uint32_t second_base=0xb5f0+4;
    for(std::uint32_t row=0;row<8;++row){
        for(std::uint32_t plane=0;plane<4;++plane){
            const auto index=row*4U+plane;
            second_addresses[index]=second_base+row*0x28U+plane*0x1f40U;
            second_values[index]=plane==0?0xff:0;
        }
    }
    assert(surface.apply(second_addresses,second_values,8).accepted);
    surface_snapshot=surface.snapshot(title_palette,0x1234);
    assert(surface_snapshot && surface_snapshot->applied_patch_count==2
        && surface_snapshot->last_command_generation==8
        && surface_snapshot->initialized_plane_byte_count==64
        && surface_snapshot->decoded_pixel_count==128
        && surface_snapshot->runtime_memory_checksum==0x1234
        && surface_snapshot->valid_pixels[32]==1
        && surface_snapshot->color_indices[32]==1
        && surface_snapshot->rgba[32*4]==0x99
        && surface_snapshot->rgba[32*4+1]==0xaa
        && surface_snapshot->rgba[32*4+2]==0x77
        && surface_snapshot->rgba[32*4+3]==0xff);
    std::array<std::uint8_t,32> overwritten_values{};
    assert(surface.apply(first_addresses,overwritten_values,9).accepted);
    surface_snapshot=surface.snapshot(title_palette,0x5678);
    assert(surface_snapshot && surface_snapshot->applied_patch_count==3
        && surface_snapshot->initialized_plane_byte_count==64
        && surface_snapshot->decoded_pixel_count==128
        && surface_snapshot->color_indices[first_pixel]==0
        && surface_snapshot->rgba[first_pixel*4+3]==0xff);

    const auto diagnostics=memory.diagnostics();
    assert(diagnostics.initialized_byte_count==10 && diagnostics.applied_batch_count==2);
    return 0;
}
