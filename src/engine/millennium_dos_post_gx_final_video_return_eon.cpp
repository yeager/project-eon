#include "engine/millennium_dos_post_gx_final_video_return_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxFinalVideoReturnResult MillenniumDosPostGxFinalVideoReturnEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosPostGxChangedVideoReturnCheckpoint& previous,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxFinalVideoReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_interrupt_observed || previous.returned_ax != 0x42 || previous.ax != 0x1a
        || previous.next_call != 0xd528 || previous.next_target != 0x0124
        || !driver.load_segment
        || previous.driver_segment != driver.load_segment || !driver.exact_leaf_hash_admitted
        || !driver.driver_bytes_loaded || !driver.eon_owned_vector_installed
        || driver.vector_segment != driver.load_segment || driver.vector_offset || driver.interrupt_number != 0x91
        || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || (driver.driver_kind == MillenniumDosVideoDriverKind::ega640
            ? driver_bytes.size() != 4632 || to_hex(sha256(driver_bytes)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
            : driver.driver_kind != MillenniumDosVideoDriverKind::mcga || driver_bytes.size() != 4366
                || to_hex(sha256(driver_bytes)) != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"))
        return reject("Final post-GX video return is detached from the admitted EGA call");

    const auto read = [&](const std::uint16_t segment, const std::uint16_t offset) {
        return memory.read_byte({NativeRuntimeAddressSpace::dos_segmented, segment, offset});
    };
    const auto matches = [&](const std::uint16_t segment, const std::uint16_t address,
        const std::span<const std::uint8_t> source) {
        for (std::size_t i = 0; i < source.size(); ++i) {
            const auto value = read(segment, static_cast<std::uint16_t>(address + i));
            if (!value || *value != source[i]) return false;
        }
        return true;
    };
    const auto vector_lo = read(0, 0x244), vector_hi = read(0, 0x245);
    const auto segment_lo = read(0, 0x246), segment_hi = read(0, 0x247);
    const auto owner_lo = read(previous.game_segment, 0xd513), owner_hi = read(previous.game_segment, 0xd514);
    if (!vector_lo || !vector_hi || *vector_lo || *vector_hi || !segment_lo || !segment_hi
        || (*segment_lo | static_cast<unsigned>(*segment_hi) << 8U) != driver.load_segment
        || !owner_lo || !owner_hi
        || (*owner_lo | static_cast<unsigned>(*owner_hi) << 8U) != previous.game_segment
        || !matches(previous.game_segment, 0x0124, game.subspan(0x24, 13))
        || !matches(previous.game_segment, 0xd528, game.subspan(0xd528U - 0x100U, 4))
        || !matches(driver.load_segment, 0, driver_bytes.first(0x13))
        || (driver.driver_kind == MillenniumDosVideoDriverKind::ega640
            ? !matches(driver.load_segment, 0x54, driver_bytes.subspan(0x54, 2))
                || !matches(driver.load_segment, 0x234, driver_bytes.subspan(0x234, 1))
                || (driver_bytes[0x54] | static_cast<unsigned>(driver_bytes[0x55]) << 8U) != 0x234
            : !matches(driver.load_segment, 0x66, driver_bytes.subspan(0x66, 2))
                || !matches(driver.load_segment, 0xb67, driver_bytes.subspan(0xb67, 0x3e))
                || (driver_bytes[0x66] | static_cast<unsigned>(driver_bytes[0x67]) << 8U) != 0xb67))
        return reject("Final post-GX dispatcher, wrapper or owner is not initialized");

    // The EGA handler returns immediately. The dispatcher has doubled AX
    // before entering it. No hardware effect or original interrupt is observed.
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.driver_segment = driver.load_segment; out.returned_ax = 0x34;
    if (driver.driver_kind == MillenniumDosVideoDriverKind::mcga) {
        out.returned_ax = 0;
        out.driver_boundary = 0xb67;
        out.next_address = 0xb67;
    }
    result.accepted = true;
    return result;
}

} // namespace eon
