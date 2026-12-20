#include "engine/millennium_dos_gx_type_two_decode.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosGxTypeTwoImage decode_millennium_dos_gx_type_two(
    const std::span<const std::uint8_t> record) {
    const auto fail = []() -> void {
        throw std::runtime_error("Invalid or truncated Millennium GX type-2 record");
    };
    if (record.size() < 29 || record[4] != 2) fail();
    const auto word = [&](std::size_t at) -> std::uint16_t {
        return static_cast<std::uint16_t>(record[at] | (unsigned(record[at + 1]) << 8U));
    };
    // MUL.W stores only AX, then SUB.W wraps. A zero DX would make the
    // source's decrement loop wrap, so it is outside this bounded decoder.
    const auto count = static_cast<std::uint16_t>(
        static_cast<unsigned>(word(0x18)) * word(0x16) - word(0x14));
    if (count == 0) fail();
    const auto palette_count = static_cast<std::uint8_t>(record[1] + 1U);
    MillenniumDosGxTypeTwoImage result;
    result.indices.reserve(count);
    auto previous = record[0x1c];
    result.indices.push_back(previous);
    std::size_t byte = 0x1d;
    bool high = false;
    const auto nibble = [&]() -> std::uint8_t {
        if (byte >= record.size()) fail();
        const auto value = static_cast<std::uint8_t>((record[byte] >> (high ? 4U : 0U)) & 15U);
        if (high) ++byte;
        high = !high;
        return value;
    };
    const auto packed_byte = [&]() -> std::uint8_t {
        // LODSW reads two bytes even at a low-nibble boundary.
        if (byte >= record.size() || record.size() - byte < 2) fail();
        const auto low = nibble();
        return static_cast<std::uint8_t>(low | (nibble() << 4U));
    };
    while (result.indices.size() < count) {
        const auto code = nibble();
        if (code == 0x0eU) {
            auto run = static_cast<std::uint16_t>(packed_byte());
            if (run == 0xffU) {
                const auto upper = packed_byte();
                const auto lower = packed_byte();
                run = static_cast<std::uint16_t>((unsigned(upper) << 8U) | lower);
            }
            // ADD CX,2 / REP STOSB. Reject wrap and output past DX.
            const auto length = static_cast<std::size_t>(run) + 2U;
            if (length > count - result.indices.size()) fail();
            result.indices.insert(result.indices.end(), length, previous);
        } else {
            if (code == 0x0fU) {
                previous = packed_byte();
            } else {
                const auto translated = static_cast<std::uint8_t>(record[5U + code] + previous);
                previous = (unsigned(record[5U + code]) + previous > 255U
                    || translated >= palette_count)
                    ? static_cast<std::uint8_t>(translated - palette_count) : translated;
            }
            result.indices.push_back(previous);
        }
    }
    result.next_source_byte = byte;
    result.next_source_high_nibble = high;
    return result;
}

} // namespace eon
