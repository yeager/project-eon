#pragma once

#include "engine/deuteros_atari_startup_sprite_draw.hpp"

namespace eon {

// State immediately before the source's XBIOS Setpalette trap. The caller
// must independently service the trap and its VBL timing. This is not a
// receipt for a displayed palette or for executing the intervening $18f6e.
struct AtariStartupPaletteTrap {
    std::uint32_t trap_pc, source_pointer, return_pc;
    std::uint16_t selector;
    std::array<std::uint8_t,32> source_bytes;
};

class AtariStartupPaletteProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupPaletteTrap> project(AtariReloadRam& ram) {
        if (!ram.sprite_draw_projected_ || ram.startup_palette_projected_ || ram.callback_pending_
            || (ram.startup_score_projected_ && (!ram.startup_sprite_repeat_projected_
                || !matches(ram,0x171dc,8,"bfdfe162ab8a169242614db774d6a8a5510122fc4e74e7928a4c3abbad87bd12")))
            || !matches(ram,0x18e54,0x1a,"ac17d1f961e4b5736000d27901e3d009ded9225d36f8b029f5fbf765abc6151b")
            || !matches(ram,0x2c0ee,0x3a,"091422193538e2c25f86749e3fa1c8948d66e856098be2779788a652fdc817b0")
            || !matches(ram,0x2c0d8,1,"6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d")
            || !matches(ram,0x2c05a,6,"eeab60870a27c4c7bf71d8c9c5c0418f66ed72697b87e39a886fc430a3bd043a")
            || !matches(ram,0x1447a,32,"2dc8f663059fdafb783e2b2a32514cf1ff973023491311cca3c6d1d4260f24e5"))
            return std::nullopt;
        // $18e5a selects index zero. $2c0ee reads its bank byte, copies
        // six bytes into palette entries 5..7, and requests XBIOS 6.
        const auto bank=(*ram.read(0x2c0d8,1))[0];
        if (bank!=0) return std::nullopt;
        AtariStartupPaletteTrap result{0x2c120,0x1447a,0x2c122,6,{}};
        const auto palette=*ram.read(0x1447a,32);
        const auto colors=*ram.read(0x2c05a,6);
        std::copy(palette.begin(),palette.end(),result.source_bytes.begin());
        std::copy(colors.begin(),colors.end(),result.source_bytes.begin()+10);
        for (unsigned i=0;i<32;i+=2)
            if (((result.source_bytes[i]<<8U)|result.source_bytes[i+1]) & 0xf888U)
                return std::nullopt;
        const std::array<std::uint8_t,1> bank_byte{bank};
        ram.store(0x18884,bank_byte);
        ram.store(0x14484,colors);
        ram.startup_palette_projected_=true;
        return result;
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes=ram.read(address,count);
        return bytes && to_hex(sha256(*bytes))==hash;
    }
};

} // namespace eon
