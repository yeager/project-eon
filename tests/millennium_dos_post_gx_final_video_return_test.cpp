#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

#include <cassert>
#include <utility>

void test_millennium_dos_post_gx_final_video_return(const std::span<const std::uint8_t> game,
    const std::span<const std::uint8_t> driver_bytes) {
    using namespace eon;
    MillenniumDosPostGxChangedVideoReturnCheckpoint previous;
    previous.generation = 1; previous.game_segment = 0x4000; previous.driver_segment = 0x5000;
    previous.returned_ax = 0x42; previous.ax = 0x1a;
    MillenniumDosVideoDriverEonCheckpoint driver;
    driver.driver_kind = MillenniumDosVideoDriverKind::ega640;
    driver.load_segment = driver.vector_segment = 0x5000;
    driver.exact_leaf_hash_admitted = driver.driver_bytes_loaded = driver.eon_owned_vector_installed = true;
    NativeRuntimeMemory memory;
    NativeRuntimeEffectBatch batch{"test-final-video-return", true, {}};
    const auto put = [&](const std::uint16_t segment, const std::uint16_t offset, const std::uint8_t value) {
        batch.effects.push_back({batch.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, segment, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    for (const auto& [address, length] : {std::pair{0x124, 13}, std::pair{0xd528, 4}})
        for (int i = 0; i < length; ++i)
            put(previous.game_segment, static_cast<std::uint16_t>(address + i),
                game[static_cast<std::size_t>(address - 0x100 + i)]);
    for (const auto& [address, length] : {std::pair{0, 0x13}, std::pair{0x54, 2}, std::pair{0x234, 1}})
        for (int i = 0; i < length; ++i)
            put(driver.load_segment, static_cast<std::uint16_t>(address + i), driver_bytes[address + i]);
    put(0, 0x244, 0); put(0, 0x245, 0); put(0, 0x246, 0); put(0, 0x247, 0x50);
    put(previous.game_segment, 0xd513, 0); put(previous.game_segment, 0xd514, 0x40);
    assert(memory.apply(batch).accepted);
    const auto result = MillenniumDosPostGxFinalVideoReturnEon::execute(game, driver_bytes, previous, driver, memory);
    assert(result.accepted && result.checkpoint.returned_ax == 0x34 && result.checkpoint.next_address == 0xd52b
        && !result.checkpoint.original_interrupt_observed);
    previous.ax = 0x21;
    assert(!MillenniumDosPostGxFinalVideoReturnEon::execute(game, driver_bytes, previous, driver, memory).accepted);
}
