#include "engine/millennium_dos_gx_mode4_planar.hpp"

#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace {
void require(const bool condition) {
    if (!condition)
        throw std::runtime_error("Mode-four planar conversion mismatch");
}

// Independent shift-and-carry model, using synthetic data only.
std::vector<std::uint8_t> reference(const std::vector<std::uint8_t>& pixels,
    const unsigned width, const unsigned height, const std::array<std::uint8_t, 256>& table) {
    const auto stride = width * ((height + 3U) / 4U);
    std::vector<std::uint8_t> output(4U * stride);
    unsigned destination = 0, rotation = 0, source = 0;
    for (unsigned column = 0; column < width; ++column) {
        std::uint8_t mask = 0x80;
        for (unsigned row = 0; row < height; ++row) {
            auto value = table[pixels[source++]];
            for (unsigned shift = 0; shift < rotation; ++shift)
                value = static_cast<std::uint8_t>((value >> 1U) | (value << 7U));
            const auto base = destination;
            std::uint8_t plane_mask = 0x88;
            for (;;) {
                const bool carry = (value & 1U) != 0;
                value >>= 1U;
                if (carry) {
                    require(destination < output.size());
                    output[destination] |= mask;
                }
                if (!value) {
                    destination = base;
                    if (mask & 0xaaU)
                        mask >>= 1U;
                    break;
                }
                destination += stride;
                const bool group_end = (plane_mask & 1U) != 0;
                plane_mask >>= 1U;
                if (group_end) {
                    destination = base;
                    if (!plane_mask)
                        break;
                    mask >>= 1U;
                }
            }
            const bool carry = (mask & 1U) != 0;
            mask = static_cast<std::uint8_t>((mask >> 1U) | (mask << 7U));
            if (carry)
                ++destination;
        }
        const bool carry = (mask & 0x80U) != 0;
        mask = static_cast<std::uint8_t>((mask << 1U) | (mask >> 7U));
        if (!carry)
            ++destination;
        rotation ^= 4U;
    }
    return output;
}
}

int main() {
    using eon::millennium_dos_gx_mode4_planar;
    std::array<std::uint8_t, 256> table{};
    for (unsigned i = 0; i < table.size(); ++i)
        table[i] = static_cast<std::uint8_t>(i);
    const std::vector<std::uint8_t> one{0x21};
    const auto first = millennium_dos_gx_mode4_planar(one, 1, 1, table);
    require(first && first->plane_stride == 1
        && first->bytes == std::vector<std::uint8_t>({0x80, 0x40, 0, 0}));
    for (unsigned width = 1; width <= 7; ++width) {
        for (unsigned height = 1; height <= 17; ++height) {
            std::vector<std::uint8_t> pixels(width * height);
            for (unsigned i = 0; i < pixels.size(); ++i)
                pixels[i] = static_cast<std::uint8_t>(i * 73U + width * 19U + height);
            for (unsigned i = 0; i < table.size(); ++i)
                table[i] = static_cast<std::uint8_t>((i * 37U) ^ (i >> 2U));
            const auto converted = millennium_dos_gx_mode4_planar(pixels,
                static_cast<std::uint16_t>(width), static_cast<std::uint16_t>(height), table);
            require(converted && converted->plane_stride == width * ((height + 3U) / 4U)
                && converted->bytes == reference(pixels, width, height, table));
        }
    }
    require(!millennium_dos_gx_mode4_planar(one, 0, 1, table));
    require(!millennium_dos_gx_mode4_planar(one, 2, 1, table));
    require(!millennium_dos_gx_mode4_planar(one, 1, 1, std::span(table).first(33)));
    require(millennium_dos_gx_mode4_planar(one, 1, 1, std::span(table).first(34)).has_value());
    require(!millennium_dos_gx_mode4_planar(one, 1, 1, {}));
    const std::array<std::uint8_t, 257> oversized_table{};
    require(!millennium_dos_gx_mode4_planar(one, 1, 1, oversized_table));
    require(!millennium_dos_gx_mode4_planar({}, 65535, 65535, table));
    const std::vector<std::uint8_t> boundary(16385);
    require(!millennium_dos_gx_mode4_planar(boundary, 16385, 1, table));
    const auto maximum = millennium_dos_gx_mode4_planar(
        std::span(boundary).first(16384), 16384, 1, table);
    require(maximum && maximum->bytes.size() == 65536);
}
