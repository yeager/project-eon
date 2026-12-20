#include "engine/millennium_dos_post_gx_changed_video_return_eon.hpp"

#include "data/sha256.hpp"

namespace eon {

MillenniumDosPostGxChangedVideoReturnResult MillenniumDosPostGxChangedVideoReturnEon::execute(
    const std::span<const std::uint8_t> game, const std::span<const std::uint8_t> driver_bytes,
    const MillenniumDosPostGxChangedDispatchCheckpoint& previous,
    const MillenniumDosVideoDriverEonCheckpoint& driver, const NativeRuntimeMemory& memory) {
    MillenniumDosPostGxChangedVideoReturnResult result;
    const auto reject = [&result](const char* error) { result.error = error; return result; };
    if (!previous.generation || !previous.game_segment || !previous.eon_owned
        || previous.original_execution_observed || (previous.prior_ax != 1 && previous.prior_ax != 2 && previous.prior_ax != 3)
        || previous.ax != 0x21
        || previous.next_call != 0xd518 || previous.next_target != 0x0124
        || !driver.load_segment
        || !driver.exact_leaf_hash_admitted || !driver.driver_bytes_loaded
        || !driver.eon_owned_vector_installed || driver.vector_segment != driver.load_segment
        || driver.vector_offset || driver.interrupt_number != 0x91
        || game.size() != 54391
        || to_hex(sha256(game)) != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || (driver.driver_kind == MillenniumDosVideoDriverKind::ega640
            ? driver_bytes.size() != 4632 || to_hex(sha256(driver_bytes)) != "ba003dd155fee868980f6ece933c33f9b22af68ed376cd64f4e027abd65baf6a"
            : driver.driver_kind != MillenniumDosVideoDriverKind::mcga || driver_bytes.size() != 4366
                || to_hex(sha256(driver_bytes)) != "bb5106d7412a9f139b74ffdcacfc4f8dcdf25595aa90565eaec114a4301fb228"))
        return reject("Post-GX video return is detached from the admitted EGA call");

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
    if (!vector_lo || !vector_hi || *vector_lo || *vector_hi || !segment_lo || !segment_hi
        || (*segment_lo | static_cast<unsigned>(*segment_hi) << 8U) != driver.load_segment
        || !matches(previous.game_segment, 0x0124, game.subspan(0x24, 13))
        || !matches(previous.game_segment, 0xd515, game.subspan(0xd515U - 0x100U, 23))
        || !matches(driver.load_segment, 0, driver_bytes.first(0x13))
        || (driver.driver_kind == MillenniumDosVideoDriverKind::ega640
            ? !matches(driver.load_segment, 0x62, driver_bytes.subspan(0x62, 2))
                || !matches(driver.load_segment, 0x234, driver_bytes.subspan(0x234, 1))
                || (driver_bytes[0x62] | static_cast<unsigned>(driver_bytes[0x63]) << 8U) != 0x234
            : !matches(driver.load_segment, 0x74, driver_bytes.subspan(0x74, 2))
                || !matches(driver.load_segment, 0xf21, driver_bytes.subspan(0xf21, 4))
                || !matches(driver.load_segment, 0xeda, driver_bytes.subspan(0xeda, 0x19))
                || (driver_bytes[0x74] | static_cast<unsigned>(driver_bytes[0x75]) << 8U) != 0xf21))
        return reject("Post-GX video dispatcher, wrapper or vector is not owned");

    if (driver.driver_kind == MillenniumDosVideoDriverKind::mcga) {
        const auto lo = read(driver.load_segment, 0xe9e), hi = read(driver.load_segment, 0xe9f);
        if (!lo || !hi || *lo || *hi)
            return reject("MCGA vector restore requires an owned null saved vector");
    }

    // The dispatcher doubles AX to index the table. The admitted handler
    // returns immediately and the wrapper restores its saved registers.
    // The caller overwrites AX with CS, stores it at $d513, then requests $1a.
    auto& out = result.checkpoint;
    out.generation = previous.generation; out.game_segment = previous.game_segment;
    out.driver_segment = driver.load_segment; out.returned_ax = 0x42; out.ax = 0x1a;
    result.effects = {"millennium-dos-post-gx-changed-video-return-" + std::to_string(out.generation)
        + "-" + std::to_string(memory.revision()), true,
        {{1, {NativeRuntimeAddressSpace::dos_segmented, out.game_segment, 0xd513},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::little_endian, out.game_segment}}};
    result.accepted = true;
    return result;
}

} // namespace eon
