#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"
#include "engine/deuteros_atari_ram_configuration.hpp"

namespace eon {

struct AtariStartupEntryReceipt {
    std::uint32_t next_pc = 0x171be;
    std::uint32_t d0 = 0, d1 = 0;
};

// Independent straight-line projection of $171a2 through $171ba.
// The first resource decoder at $2cb88 is still pending. This does not
// establish that the intervening startup preamble has executed.
class AtariStartupEntryProjection {
public:
    [[nodiscard]] static std::optional<AtariStartupEntryReceipt> project(
        AtariReloadRam& ram, const AtariRamConfiguration& configuration) {
        const auto register_value = configuration.read_byte(0xff8001);
        if (!ram.installed_ || !ram.graphics_projected_ || ram.callback_pending_
            || ram.startup_entry_projected_ || !register_value || *register_value < 5
            || !configuration.contains(0xc8000, 0x31000)
            || !matches(ram,0x27ae4,8,
                "cb91343ecc1c2bcddcf2752e2605e4f07f3257fe93f8101733ff06c26229fa1e")
            || !matches(ram,0x171a2,0x1c,
                "3b48b0f759b61c1316956c3892be0c4861187723a12146069385928451ccf8fb"))
            return std::nullopt;
        // $27ae4 sets the expanded graphics workspace. $171a8 reads it,
        // so the nonzero branch selects $80000 at $171ae.
        ram.longword(0x25dc,0xc8000);
        ram.longword(0x1e89a,0x80000);
        ram.startup_entry_projected_ = true;
        // $171ba replaces only D0's low word before the pending JSR.
        return AtariStartupEntryReceipt{0x171be,0xc004d,0x80000};
    }

private:
    [[nodiscard]] static bool matches(const AtariReloadRam& ram, std::uint32_t address,
        std::size_t count, const char* hash) {
        const auto bytes = ram.read(address,count);
        return bytes && to_hex(sha256(*bytes)) == hash;
    }
};

} // namespace eon
