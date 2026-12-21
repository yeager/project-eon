#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace eon {

// Bounded form of the $2cd04 planar stream. The caller validates the source
// hash and dimensions before decoding. Output is staged before RAM writes.
class AtariStartupPlanarRle {
public:
    template<std::size_t Size>
    [[nodiscard]] static std::optional<std::array<std::uint8_t,Size>> decode(
        std::span<const std::uint8_t> encoded) {
        static_assert(Size % 2 == 0);
        if (encoded.size() < 4) return std::nullopt;
        std::array<std::uint8_t,Size> decoded{};
        std::size_t cursor=4, out=0;
        const auto take = [&]() -> std::optional<std::uint8_t> {
            if (cursor >= encoded.size()) return std::nullopt;
            return encoded[cursor++];
        };
        while (out < Size) {
            const auto tag=take();
            if (!tag) return std::nullopt;
            unsigned count=*tag;
            enum class Run { literal, byte, pair } run=Run::literal;
            if (*tag >= 0x40 && *tag < 0x80) {
                run=Run::byte; count=*tag & 0x3fU;
                if (!count) count=65536;
            } else if (*tag >= 0x80) {
                run=Run::pair; count=*tag & 0x3fU;
                if (*tag < 0xc0) {
                    const auto low=take();
                    if (!low) return std::nullopt;
                    count=(count<<8U)|*low;
                }
                if (!count) count=65536;
            } else if (!count) count=256;
            std::uint8_t a=0,b=0;
            if (run == Run::byte) {
                const auto value=take();
                if (!value) return std::nullopt;
                a=b=*value;
            } else if (run == Run::pair) {
                if (cursor+2 > encoded.size()) return std::nullopt;
                a=encoded[cursor+1]; b=encoded[cursor];
            }
            while (count-- && out<Size) {
                if (run == Run::literal) {
                    const auto first=take(), second=take();
                    if (!first || !second) return std::nullopt;
                    a=*first; b=*second;
                }
                decoded[out++]=a; decoded[out++]=b;
            }
            if (run == Run::pair && out<Size) cursor+=2;
        }
        return decoded;
    }
};

} // namespace eon
