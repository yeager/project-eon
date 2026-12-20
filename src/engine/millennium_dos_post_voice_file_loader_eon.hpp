#pragma once

#include "data/sha256.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

namespace eon {

// Admission of the second caller of the already recovered AD4 loader.
// This validates code provenance only and supplies no DOS return values.
struct MillenniumDosPostVoiceFileLoaderAdmission {
    std::uint16_t caller = 0xd332;
    std::uint16_t loader = 0x101a;
    std::uint16_t open_wrapper = 0x053a;
    std::uint16_t read_wrapper = 0x0574;
    std::uint16_t close_wrapper = 0x0596;
    std::uint16_t success_return = 0xd335;
    std::uint16_t filename = 0x100d;
};

[[nodiscard]] inline std::optional<MillenniumDosPostVoiceFileLoaderAdmission>
admit_millennium_dos_post_voice_file_loader(const std::span<const std::uint8_t> game,
    const std::uint8_t mode, const std::uint16_t stored_cx,
    const std::uint16_t stored_dx, const std::uint16_t stored_bx) {
    if (game.size() != 54391 || to_hex(sha256(game)) !=
        "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57")
        return std::nullopt;
    const auto matches = [&](std::size_t address, std::size_t size, std::string_view hash) {
        return address >= 0x100 && address - 0x100 <= game.size()
            && size <= game.size() - (address - 0x100)
            && to_hex(sha256(game.subspan(address - 0x100, size))) == hash;
    };
    if (!matches(0x6bf2, 0x50, "bf0d353003b275fba8578646d26af6cab5dad4d83900b027426fec6d652b6bdd")
        || !matches(0x101a, 39, "d81719b0293c15ad5edbc5c816feb0c44e78abdde749473e5b5795848e4c86cb")
        || !matches(0x053a, 32, "f27141d712b6eb8026451907d83fad982c78e95100ab27bacb727f93b7870020")
        || !matches(0x0574, 34, "5e3f5c6232cff4603979868b8193ef2b17efa5182f029603e56c9966a74e3162")
        || !matches(0x0596, 17, "8712682ec8f2dbf97317a58b797aeddd3e747be914a84836cfb89daa1ac22017")
        || !matches(0xd332, 3, "f8b1e2bed8701d623133bbe3d5d24e133a2e78ee068a7f335fb43289bffaf286")
        || stored_bx != 0xffff) return std::nullopt;
    const std::uint16_t cx = mode == 1 ? 0x6726 : mode == 3 ? 0x61b6
        : mode == 4 ? 0x63b6 : 0x691e;
    const std::uint16_t dx = mode == 1 ? 0x48 : mode == 3 ? 0x40
        : mode == 4 ? 0x60 : 0x28;
    if (stored_cx != cx || stored_dx != dx) return std::nullopt;
    return MillenniumDosPostVoiceFileLoaderAdmission{};
}

} // namespace eon
