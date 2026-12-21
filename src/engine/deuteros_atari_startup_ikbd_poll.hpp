#pragma once

#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/sha256.hpp"

namespace eon {

// Bytes corresponding to $18796..$18799. The caller owns the IKBD
// samples at $17fbe/$17fc0 and the mode at $17fbc.
struct AtariStartupIkbdState {
    std::uint8_t caps, previous_scan, previous_joystick, last_key;
};

class AtariStartupIkbdPoll {
public:
    [[nodiscard]] static std::optional<AtariStartupIkbdPoll> begin(
        std::span<const std::uint8_t> disk1) {
        if (disk1.size()!=DeuterosAtariDisk::standard_size
            || to_hex(sha256(disk1))!="aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return std::nullopt;
        const auto intro=read_deuteros_atari_physical_raw_range(disk1,0x60c00,0x12000);
        const auto matches=[&](std::uint32_t address,std::size_t count,const char* hash) {
            return intro && address>=0x16400
                && address-0x16400<=intro->size() && count<=intro->size()-(address-0x16400)
                && to_hex(sha256(std::span(*intro).subspan(address-0x16400,count)))==hash;
        };
        if (!matches(0x1879a,0xa8,"9f672359d55ac0bd21af570b6b3497de0af0e2c44e5d096265d03009453f5859")
            || !matches(0x1872a,0x6c,"e86ac39d12b06432c52d4f1094518f3062073f01a0a0225a7e96f5ff7a1ca776"))
            return std::nullopt;
        AtariStartupIkbdPoll result;
        std::copy_n(intro->begin()+(0x1872a-0x16400),result.keys_.size(),result.keys_.begin());
        return result;
    }

    // $1879a takes this branch only for a nonzero source mode byte.
    // A zero mode belongs to the separate GEMDOS service.
    [[nodiscard]] std::optional<std::uint8_t> poll(AtariStartupIkbdState& state,
        std::uint8_t mode, std::uint8_t scan, std::uint8_t joystick) const {
        if (!mode) return std::nullopt;
        const auto previous=state.previous_scan;
        state.previous_scan=scan;
        if (scan) {
            if (scan==previous) return 0;
            if (scan==0x3a) { state.caps^=1; return 0; }
            if (scan>=0x36) return 0;
            const auto key=keys_[scan+(state.caps ? 0x36 : 0)];
            state.last_key=key;
            return key;
        }
        const auto old_joystick=state.previous_joystick;
        state.previous_joystick=joystick & 0x80U;
        return joystick!=old_joystick && state.previous_joystick ? 0x20 : 0;
    }

private:
    std::array<std::uint8_t,0x6c> keys_{};
};

} // namespace eon
