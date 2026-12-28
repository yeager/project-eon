#include "engine/millennium_amiga_bootstrap_frame.hpp"

#include "data/sha256.hpp"

#include <array>
#include <map>

namespace eon {

std::optional<MillenniumAmigaBootstrapFrame>
decode_millennium_amiga_bootstrap_frame(const NativeRuntimeMemoryCheckpoint& memory) {
    std::map<std::uint32_t, std::uint8_t> bytes;
    for (const auto& cell : memory.initialized_bytes) {
        if (cell.location.address_space != NativeRuntimeAddressSpace::linear
            || cell.location.segment || cell.location.offset > 0xffffffU) continue;
        if (!bytes.emplace(static_cast<std::uint32_t>(cell.location.offset), cell.value).second)
            return std::nullopt;
    }
    const auto byte = [&](std::uint32_t address) -> std::optional<std::uint8_t> {
        const auto it = bytes.find(address);
        return it == bytes.end() ? std::nullopt : std::optional(it->second);
    };
    const auto longword = [&](std::uint32_t address) -> std::optional<std::uint32_t> {
        std::uint32_t value = 0;
        for (unsigned i = 0; i < 4; ++i) {
            const auto part = byte(address + i);
            if (!part) return std::nullopt;
            value = (value << 8U) | *part;
        }
        return value;
    };
    const auto base = longword(0x418d4);
    if (!base || !*base || (*base & 1U) || *base > 0x1000000U - 32000U)
        return std::nullopt;
    for (unsigned plane = 0; plane < 4; ++plane) {
        if (longword(0x418d4U + plane * 4U) != *base + plane * 8000U
            || longword(0x41866U - plane * 4U) != *base + plane * 8000U)
            return std::nullopt;
    }
    std::vector<std::uint8_t> planes, palette;
    planes.reserve(32000);
    palette.reserve(32);
    for (unsigned i = 0; i < 32000; ++i) {
        const auto value = byte(*base + i);
        if (!value) return std::nullopt;
        planes.push_back(*value);
    }
    for (unsigned i = 0; i < 32; ++i) {
        const auto value = byte(0x41f50U + i);
        if (!value) return std::nullopt;
        palette.push_back(*value);
    }
    if (to_hex(sha256(planes)) != "3813630f431f5082ef4df7ecf033fec09797f1ae17a2b7c6dcec4e8ff2e26530"
        || to_hex(sha256(palette)) != "a8004e9584b70bf87b1bcee223327472ef360bbdad2685e9a924dcd75108a55b")
        return std::nullopt;
    std::array<std::uint16_t, 16> colors{};
    for (unsigned i = 0; i < colors.size(); ++i)
        colors[i] = static_cast<std::uint16_t>((unsigned(palette[2*i]) << 8U) | palette[2*i+1]);
    MillenniumAmigaBootstrapFrame frame;
    frame.rgba.reserve(320U * 200U * 4U);
    for (unsigned offset = 0; offset < 8000; ++offset) {
        for (unsigned bit = 0; bit < 8; ++bit) {
            unsigned index = 0;
            for (unsigned plane = 0; plane < 4; ++plane)
                index |= ((planes[plane * 8000U + offset] >> (7U-bit)) & 1U) << plane;
            const auto color = colors[index];
            frame.rgba.insert(frame.rgba.end(), {
                static_cast<std::uint8_t>(((color >> 8U) & 15U) * 17U),
                static_cast<std::uint8_t>(((color >> 4U) & 15U) * 17U),
                static_cast<std::uint8_t>((color & 15U) * 17U), 255});
        }
    }
    frame.rgba_sha256 = to_hex(sha256(frame.rgba));
    if (frame.rgba_sha256 != "d56ec8aba223889bcc91f302bd507425a6674416e3c248a8b9267cdd8cc3a40f")
        return std::nullopt;
    return frame;
}

} // namespace eon
