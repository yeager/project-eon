#pragma once

#include "engine/deuteros_atari_game_ram_vbl.hpp"

namespace eon {

// $18a2c resumes the source callback after its sound service. The callback
// returns to the host-owned VBL dispatcher at $18a5a. The interrupted
// foreground resumes at its retained $18fc6 checkpoint under Eon's policy.
class AtariStartupVblReturnProjection {
public:
    [[nodiscard]] static std::optional<std::uint32_t> project(AtariReloadRam& ram) {
        if (!ram.callback_pending_ || !ram.startup_vbl_sound_projected_
            || !ram.startup_string_pass_projected_ || ram.startup_first_text_projected_)
            return std::nullopt;
        auto next = ram;
        const auto admit = [&](std::uint32_t address, std::size_t count, const char* hash) {
            if (address > next.bytes_.size() || count > next.bytes_.size() - address
                || to_hex(sha256(std::span(next.bytes_).subspan(address, count))) != hash)
                return false;
            std::fill_n(next.owned_.begin() + address, count, 1);
            return true;
        };
        // These resident words are untouched by the bounded startup
        // projections preceding the first VBL.
        if (!admit(0x18a2c, 0x30, "91cd47a217057a9faeacf974467619ae919181bdcec570402ddae9bc56e136f1")
            || !admit(0x17fce, 4, "1fc244af2b96d0169a177e2559af29e0484744e4b8501d1044d76c9f7b3cf307"))
            return std::nullopt;
        auto flags = next.word(0x17fce);
        auto count = next.word(0x17fd0);
        if (!(flags & 1U)) count = 0x19;
        else {
            if (!count) {
                flags |= 4U;
                count = 1;
            }
            --count;
        }
        next.word_at(0x17fce, flags);
        next.word_at(0x17fd0, count);
        next.callback_pending_ = false;
        ram = std::move(next);
        return 0x18fc6;
    }
};

} // namespace eon
