#include "engine/millennium_dos_post_gx_video_setup_eon.hpp"

#include "data/millennium_dos_video_driver.hpp"

#include <cassert>
#include <utility>

// The caller supplies the admitted in-place English game and driver leaves.
void test_millennium_dos_post_gx_video_setup(
    const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver_bytes,
    const eon::MillenniumDosVideoDriverKind kind) {
    using namespace eon;
    const auto profile = parse_millennium_dos_video_driver(driver_bytes, kind);
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = kind;
    driver.load_segment = driver.vector_segment = 0x9000;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded
        = driver.eon_owned_vector_installed = true;
    MillenniumDosPostGxModeCheckpoint mode;
    mode.generation = 1;
    mode.game_segment = 0x4000;
    mode.mode = 4;
    mode.boundary = MillenniumDosPostGxModeBoundary::video_setup_private_call;
    mode.next_call = 0xd1bd;
    mode.next_target = 0x124;
    mode.ax = 4;
    mode.es = mode.game_segment;
    mode.bx = 0xd19f;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch setup{"test-post-gx-video-setup", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset,
        const std::uint8_t value) {
        setup.effects.push_back({setup.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {
            std::pair{0xd1b5, 14}, std::pair{0x0124, 13},
            std::pair{0x0466, 23}, std::pair{0x0456, 16}})
        for (int i = 0; i < length; ++i)
            put(mode.game_segment, static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    const bool ega = kind == MillenniumDosVideoDriverKind::ega640;
    for (std::size_t i = 0; i < (ega ? 17U : 11U); ++i)
        put(driver.load_segment, static_cast<std::uint16_t>(profile.function_four_address + i),
            driver_bytes[profile.function_four_address + i]);
    put(mode.game_segment, 0xda05, 4);
    put(mode.game_segment, 0xd19f, 3);
    put(driver.load_segment, profile.function_four_state_address, ega ? 0x10 : 2);
    put(0, 0x244, 0);
    put(0, 0x245, 0);
    put(0, 0x246, 0);
    put(0, 0x247, 0x90);
    assert(memory.apply(setup).accepted);
    const auto result = MillenniumDosPostGxVideoSetupEon::execute(
        game, driver_bytes, driver, mode, memory);
    assert(result.accepted && result.checkpoint.return_ax == 2
        && result.checkpoint.state_after == (ega ? 24 : 3)
        && result.checkpoint.next_interrupt == 0x476
        && !result.checkpoint.original_bios_observed);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, driver.load_segment,
        profile.function_four_state_address}) == result.checkpoint.state_after);
    mode.mode = 1;
    assert(!MillenniumDosPostGxVideoSetupEon::execute(
        game, driver_bytes, driver, mode, memory).accepted);
}
