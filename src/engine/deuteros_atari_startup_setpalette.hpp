#pragma once

#include "engine/deuteros_atari_startup_palette.hpp"

namespace eon {

// One bounded XBIOS 6 request in the startup path. Setpalette retains a
// pointer until the next VBL, so foreground execution may resume before
// the hardware palette changes. See Atari Profibuch, Setpalette (XBIOS 6).
// The host must deliver the VBL explicitly. This service does not render.
class AtariStartupSetpaletteService {
public:
    [[nodiscard]] bool request(AtariReloadRam& ram, const AtariStartupPaletteTrap& trap) {
        if (pending_ || !ram.startup_palette_projected_ || ram.startup_setpalette_serviced_
            || ram.callback_pending_ || trap.trap_pc!=0x2c120 || trap.return_pc!=0x2c122
            || trap.selector!=6 || trap.source_pointer!=0x1447a) return false;
        const auto code=ram.read(0x2c120,8), next=ram.read(0x18e64,10);
        const auto source=ram.read(trap.source_pointer,32);
        if (!code || !next || !source
            || to_hex(sha256(*code))!="045c086e15fb8b69195b6c821d7b8fe64e2bd8c8ba83296e79915d5a53493f71"
            || to_hex(sha256(*next))!="34e4a3f4e90e41931e5de786e0a13dd892504f30078ff157d64ab85d5c303f6e"
            || !std::equal(source->begin(),source->end(),trap.source_bytes.begin())
            || !valid_palette(*source)) return false;
        pending_=Pending{ram.generation(),trap.source_pointer};
        ram.startup_setpalette_serviced_=true;
        return true;
    }

    [[nodiscard]] bool pending() const { return pending_.has_value(); }

    // Read the live table at VBL. A missing or invalid table leaves both the
    // pending request and the previously displayed palette unchanged.
    [[nodiscard]] bool on_vbl(const AtariReloadRam& ram, std::array<std::uint16_t,16>& display) {
        if (!pending_ || pending_->generation!=ram.generation()
            || !ram.startup_setpalette_serviced_) return false;
        const auto source=ram.read(pending_->pointer,32);
        if (!source || !valid_palette(*source)) return false;
        std::array<std::uint16_t,16> next{};
        for (std::size_t i=0;i<next.size();++i)
            next[i]=static_cast<std::uint16_t>(((*source)[i*2]<<8U)|(*source)[i*2+1]);
        display=next;
        pending_.reset();
        return true;
    }

private:
    struct Pending { std::uint64_t generation; std::uint32_t pointer; };
    std::optional<Pending> pending_;
    [[nodiscard]] static bool valid_palette(std::span<const std::uint8_t> bytes) {
        if (bytes.size()!=32) return false;
        for (std::size_t i=0;i<bytes.size();i+=2)
            if (((bytes[i]<<8U)|bytes[i+1]) & 0xf888U) return false;
        return true;
    }
};

} // namespace eon
