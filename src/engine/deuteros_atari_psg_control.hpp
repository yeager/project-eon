#pragma once

#include "engine/deuteros_atari_state0_initial_palette.hpp"
#include "engine/deuteros_atari_state2_initial.hpp"
#include <algorithm>
#include <array>
#include <optional>
#include <span>

namespace eon {

// Source-bound control sequencer for the playing flag at $15dc7.
// The game span must remain immutable and outlive the sequencer. This
// service models the control path of $156f2/$1577c/$15cb4. PSG register
// output and audio synthesis remain separate services.
class DeuterosAtariPsgControl {
public:
    [[nodiscard]] static std::optional<DeuterosAtariPsgControl> create(
        std::span<const std::uint8_t> game, const DeuterosAtariState0InitialPayload& payload) {
        const auto setup = project_deuteros_atari_state0_palette(payload);
        if (!setup || !setup->optional_address || game.size() != 0x4800
            || to_hex(sha256(game)) !=
                "59c2ccb158f6382273ba903377eaf1ab130c91ea1fb135fb1e194270d14fb3b2"
            || setup->optional_address < 0x273a2
            || setup->optional_address - 0x273a2 > payload.requested_bytes - 2)
            return std::nullopt;
        const auto at = static_cast<std::size_t>(setup->optional_address - 0x273a2);
        const auto number = static_cast<unsigned>((payload.payload_read[at] << 8U)
            | payload.payload_read[at+1]);
        DeuterosAtariPsgControl result(game);
        if (!result.initialize(number)) return std::nullopt;
        return result;
    }

    // The returned sequencer borrows load.game. Keep that verified game
    // buffer alive and immutable until the sequencer is destroyed.
    [[nodiscard]] static std::optional<DeuterosAtariPsgControl> create_state2(
        const AtariState2DiskLoad& load) {
        const auto frame = project_atari_state2_first_frame(load);
        if (!frame || frame->sound_address < 0x273a2
            || frame->sound_address - 0x273a2 > load.requested_bytes - 2)
            return std::nullopt;
        const auto at = static_cast<std::size_t>(frame->sound_address - 0x273a2);
        const auto number = static_cast<unsigned>((load.payload[at] << 8U) | load.payload[at+1]);
        if (number != frame->sound_number) return std::nullopt;
        DeuterosAtariPsgControl result(load.game);
        if (!result.initialize(number)) return std::nullopt;
        return result;
    }

    [[nodiscard]] bool playing() const { return state_[1] != 0; }
    // $15618 writes command 2 even when the playing flag is already clear.
    void request_fade() { state_[0] = 2; }

    // A delivered VBL executes $15696 and the source sound callback.
    // Reject a bad source address or exhausted stream budget atomically.
    [[nodiscard]] bool tick_vbl() {
        auto next = *this;
        if (!next.step()) return false;
        state_ = next.state_;
        return true;
    }

    // $15618 waits 12 units of the 200 Hz clock. $14a8e adds four
    // units per VBL, so this is three VBLs even if playback ends
    // during the wait. The caller owns the subsequent palette callback.
    [[nodiscard]] std::optional<bool> fade_wait() {
        if (!playing()) return std::nullopt;
        auto next = *this;
        for (unsigned i = 0; i < 3; ++i) if (!next.tick_vbl()) return std::nullopt;
        state_ = next.state_;
        return playing();
    }

    // Observable control bytes in source-address order. Audio-only fields
    // are intentionally excluded.
    [[nodiscard]] std::array<std::uint8_t, 34> control_snapshot() const {
        std::array<std::uint8_t, 34> result{};
        std::size_t n = 0;
        for (const auto i : {0U, 1U, 6U, 7U}) result[n++] = state_[i];
        for (unsigned i = 0x18; i < 0x27; ++i) result[n++] = state_[i];
        for (unsigned i = 0x28; i < 0x31; ++i) result[n++] = state_[i];
        for (unsigned i = 0x31; i < 0x37; ++i) result[n++] = state_[i];
        return result;
    }

private:
    static constexpr std::uint32_t base = 0x13200;
    std::span<const std::uint8_t> game_;
    std::array<std::uint8_t, 0x80> state_{};

    explicit DeuterosAtariPsgControl(std::span<const std::uint8_t> game) : game_(game) {}
    [[nodiscard]] std::optional<std::uint8_t> raw(std::uint32_t address) const {
        if (address < base || address - base >= game_.size()) return std::nullopt;
        return game_[address - base];
    }
    [[nodiscard]] std::optional<std::uint16_t> raw_word(std::uint32_t address) const {
        const auto hi = raw(address), lo = raw(address + 1U);
        if (!hi || !lo) return std::nullopt;
        return static_cast<std::uint16_t>((*hi << 8U) | *lo);
    }
    [[nodiscard]] std::uint16_t word(unsigned at) const {
        return static_cast<std::uint16_t>((state_[at] << 8U) | state_[at+1]);
    }
    void put_word(unsigned at, std::uint16_t value) {
        state_[at] = static_cast<std::uint8_t>(value >> 8U);
        state_[at+1] = static_cast<std::uint8_t>(value);
    }
    [[nodiscard]] std::optional<std::uint8_t> stream(unsigned channel, unsigned index) const {
        return raw(0x16d52U + word(8 + channel*2) + static_cast<std::uint8_t>(index));
    }

    // $15cb4 follows the channel's source stream. A malformed jump or
    // command cycle cannot escape the supplied game image or this budget.
    [[nodiscard]] bool next_event(unsigned ch) {
        for (unsigned budget = 0; budget < 256; ++budget) {
            auto index = static_cast<std::uint8_t>(state_[0x18+ch] + 1U);
            state_[0x18+ch] = index;
            auto value = stream(ch, index);
            if (!value) return false;
            if (*value == 0xfd) {
                index = static_cast<std::uint8_t>(index + 1U);
                state_[0x18+ch] = index;
                value = stream(ch, index);
                if (!value) return false;
                state_[0] = *value;
                continue;
            }
            if (*value >= 0xfe) {
                state_[0x21+ch] = *value;
                value = stream(ch, static_cast<unsigned>(index) + 1U);
                if (!value) return false;
                state_[0x18+ch] = static_cast<std::uint8_t>(*value - 1U);
                return true;
            }
            if (*value & 0x40U) {
                if (state_[0x28+ch] & 0x80U) {
                    --state_[0x2b+ch];
                    if (!state_[0x2b+ch]) {
                        state_[0x28+ch] = 0;
                        continue;
                    }
                    index = state_[0x2e + ch];
                    state_[0x18+ch] = index;
                } else {
                    state_[0x28+ch] = 0xff;
                    state_[0x2b+ch] = *value & 0x3fU;
                    index = static_cast<std::uint8_t>(index + 1U);
                    state_[0x18+ch] = index;
                    state_[0x2e + ch] = index;
                }
                value = stream(ch, index);
                if (!value) return false;
            }
            state_[0x1e + ch] = *value;
            state_[0x18+ch] = static_cast<std::uint8_t>(state_[0x18+ch] + 1U);
            value = stream(ch, static_cast<unsigned>(index) + 1U);
            if (!value) return false;
            state_[0x21+ch] = *value;
            return true;
        }
        return false;
    }

    [[nodiscard]] bool initialize(unsigned number) {
        std::copy_n(game_.begin() + (0x15dc6 - base), state_.size(), state_.begin());
        if (!number || number > 256) return false;
        const auto header = 0x16d12U + (number - 1U)*16U;
        for (unsigned i = 0; i < 16; ++i) {
            const auto v = raw(header+i);
            if (!v) return false;
            state_[8+i] = *v;
        }
        for (int channel = 2; channel >= 0; --channel) {
            const auto ch = static_cast<unsigned>(channel);
            state_[2+ch] = state_[0x28+ch] = state_[0x1b+ch] = 0;
            state_[0x34+ch] = 1;
            state_[0x40+ch] = 0xff;
            state_[0x18+ch] = state_[0x61+ch];
            if (!next_event(ch)) return false;
        }
        state_[0x25] = state_[0x24] = 0;
        state_[0] = state_[1] = 0xff;
        put_word(6, 15);
        return true;
    }

    [[nodiscard]] bool step() {
        if (!playing()) return true;
        if (!(state_[0] & 0x80U)) {
            --state_[0x24];
            if (state_[0x24] & 0x80U) {
                state_[0x24] = state_[0];
                const auto count = static_cast<std::uint16_t>(word(6) - 1U);
                put_word(6, count);
                if (!count) { state_[1] = 0; return true; }
            }
        }
        for (int channel = 2; channel >= 0; --channel) {
            const auto ch = static_cast<unsigned>(channel);
            if (state_[0x25]) continue;
            --state_[0x34+ch];
            if (state_[0x34+ch]) continue;
            auto instrument = state_[0x21+ch];
            if (instrument == 0xfe) { state_[1] = 0; return true; }
            if (instrument == 0xff) {
                state_[0x1b+ch] = 0;
                if (!next_event(ch)) return false;
                instrument = state_[0x21+ch];
            }
            const auto offset = raw_word(0x161eaU + instrument*2U);
            if (!offset) return false;
            const auto instrument_base = 0x162d8U + static_cast<std::int16_t>(*offset);
            auto index = state_[0x1b+ch];
            const auto flags = raw(instrument_base + index);
            if (!flags) return false;
            state_[0x31+ch] = *flags;
            state_[0x34+ch] = *flags & 0x3fU;
            if (*flags & 0x80U) ++index;
            ++index;
            ++index;
            const auto value = raw(instrument_base + index);
            if (!value) return false;
            state_[0x1b+ch] = index;
            if (*value == 0xff) {
                state_[0x1b+ch] = 0;
                --state_[0x1e + ch];
                if (!state_[0x1e + ch] && !next_event(ch)) return false;
            }
        }
        --state_[0x25];
        if (state_[0x25] & 0x80U) {
            --state_[0x26];
            if (state_[0x26] & 0x80U) state_[0x26] = 7;
            if (state_[0x26] > 7) return false;
            state_[0x25] = state_[0x10+state_[0x26]];
        }
        return true;
    }
};

} // namespace eon
