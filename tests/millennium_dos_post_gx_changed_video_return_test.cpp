#include "engine/millennium_dos_post_gx_changed_video_return_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_changed_video_return(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver_bytes) {
    using namespace eon;
    MillenniumDosPostGxChangedDispatchCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000;
    previous.prior_ax = 1; previous.ax = 0x21;
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = 0x5000;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-changed-video-return", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x124, 13}, std::pair{0xd515, 23}})
        for (int i = 0; i < length; ++i)
            put(previous.game_segment, static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    for (const auto& [address, length] : {std::pair{0, 0x13}, std::pair{0x62, 2}, std::pair{0x234, 1}})
        for (int i = 0; i < length; ++i)
            put(driver.load_segment, static_cast<std::uint16_t>(address + i), driver_bytes[address + i]);
    put(0, 0x244, 0); put(0, 0x245, 0); put(0, 0x246, 0); put(0, 0x247, 0x50);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxChangedVideoReturnEon::execute(game, driver_bytes, previous, driver, memory);
    assert(result.accepted && result.checkpoint.returned_ax == 0x42 && result.checkpoint.ax == 0x1a
        && result.checkpoint.next_call == 0xd528 && result.effects.effects.size() == 1
        && result.effects.effects[0].value == previous.game_segment);
    assert(memory.apply(result.effects).accepted);
    assert(memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, previous.game_segment, 0xd514}) == 0x40);
    driver.vector_segment = 0x5100;
    assert(!MillenniumDosPostGxChangedVideoReturnEon::execute(game, driver_bytes, previous, driver, memory).accepted);
}

void test_millennium_dos_post_gx_changed_mcga_video_return(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver_bytes) {
    using namespace eon;
    MillenniumDosPostGxChangedDispatchCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000;
    previous.prior_ax = 1; previous.ax = 0x21;
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = MillenniumDosVideoDriverKind::mcga;
    driver.load_segment = driver.vector_segment = 0x5000;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-changed-mcga-video-return", true, {}};
    const auto put = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x124, 13}, std::pair{0xd515, 23}})
        for (int i = 0; i < length; ++i)
            put(previous.game_segment, static_cast<std::uint16_t>(address + i), game[address - 0x100 + i]);
    for (const auto& [address, length] : {
            std::pair{0, 0x13}, std::pair{0x74, 2}, std::pair{0xf21, 4}, std::pair{0xeda, 0x19}})
        for (int i = 0; i < length; ++i)
            put(driver.load_segment, static_cast<std::uint16_t>(address + i), driver_bytes[address + i]);
    put(driver.load_segment, 0xe9e, 0); put(driver.load_segment, 0xe9f, 0);
    put(0, 0x244, 0); put(0, 0x245, 0); put(0, 0x246, 0); put(0, 0x247, 0x50);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxChangedVideoReturnEon::execute(
        game, driver_bytes, previous, driver, memory);
    assert(result.accepted && result.checkpoint.next_call == 0xd528);
    batch = {"test-changed-mcga-vector-corrupt", true, {}};
    put(driver.load_segment, 0xe9e, 1);
    assert(memory.apply(batch).accepted);
    assert(!MillenniumDosPostGxChangedVideoReturnEon::execute(game, driver_bytes, previous, driver, memory).accepted);
}
