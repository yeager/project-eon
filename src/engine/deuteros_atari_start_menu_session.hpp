#pragma once

#include "engine/deuteros_atari_intro_start_choice.hpp"
#include "engine/deuteros_atari_start_menu_overlay.hpp"

namespace eon {

// $16e4e clears the screen at $25f4. $170a8 supplies the source
// palette to XBIOS 6. The bounded startup then reaches $27b28.
struct AtariStartMenuVideoEntry {
    std::uint64_t generation;
    std::uint32_t pc, screen_25f4;
    std::uint16_t resolution, selection_25d8;
};

class AtariStartMenuSession {
public:
    [[nodiscard]] static std::optional<AtariStartMenuSession> begin(
        std::span<const std::uint8_t> disk1, const AtariStartMenuVideoEntry& entry,
        unsigned initial_number_make) {
        if (!entry.generation || entry.pc != 0x16e4e || entry.screen_25f4 != 0x71100
            || entry.resolution || entry.selection_25d8
            || (initial_number_make && (initial_number_make < 2 || initial_number_make > 4)))
            return std::nullopt;
        const auto first = read_deuteros_atari_physical_raw_range(disk1, 0x55800, 0xb400);
        const auto second = read_deuteros_atari_physical_raw_range(disk1, 0x60c00, 0x12000);
        if (!first || !second) return std::nullopt;
        const auto a = std::span(*first), b = std::span(*second);
        if (to_hex(sha256(a.subspan(0x1447a - 0xb000, 32))) !=
                "2dc8f663059fdafb783e2b2a32514cf1ff973023491311cca3c6d1d4260f24e5"
            || to_hex(sha256(b.subspan(0x16e4e - 0x16400, 0x1e))) !=
                "54174aeb9419f5a58f5a40d90e2b04ff8c5615e11b2298ecb4770da0da84c0af"
            || to_hex(sha256(b.subspan(0x170a8 - 0x16400, 0x1c))) !=
                "aab414b41b10b052fd2eb5fb48cb9af55d0272a9c8f91ed6bee1991bd69fa474"
            || to_hex(sha256(b.subspan(0x1715e - 0x16400, 0x42))) !=
                "77c7fbac850a7c4c0b349e3ee8cd84a5ba4730953ca2f342a78152f217458e06")
            return std::nullopt;
        auto keyboard = AtariStartMenuKeyboard::begin(disk1);
        auto choice = AtariIntroStartChoice::begin(disk1, entry.generation, 0x27b7a, 0);
        if (!keyboard || !choice) return std::nullopt;
        // The source clear overwrites the entire owned low-resolution screen.
        const std::vector<std::uint8_t> cleared(32000);
        auto original = project_atari_start_menu_overlay(disk1, cleared, false);
        auto localized = project_atari_start_menu_overlay(disk1, cleared, true);
        if (!original || !localized) return std::nullopt;
        std::array<std::uint16_t, 16> palette{};
        for (std::size_t i = 0; i < palette.size(); ++i) {
            const auto offset = 0x1447a - 0xb000 + i * 2;
            palette[i] = static_cast<std::uint16_t>((a[offset] << 8U) | a[offset + 1]);
            if (palette[i] & 0xf888U) return std::nullopt;
        }
        return AtariStartMenuSession(std::move(*keyboard), std::move(*choice),
            std::move(*original), std::move(*localized), palette, initial_number_make);
    }

    // Sample at the source polling rate. A held key produces zero after its
    // first sample. The caller owns the current host key state.
    void poll() {
        if (choice_.selection()) return;
        const auto key = keyboard_.poll(make_);
        if (key) choice_.poll_key(*key);
    }
    void set_number_make(unsigned make) {
        if (!make || (make >= 2 && make <= 4)) make_ = make;
    }
    [[nodiscard]] unsigned selection() const { return choice_.selection(); }
    [[nodiscard]] const AtariIntroStartChoice& choice() const { return choice_; }
    [[nodiscard]] const AtariStartMenuOverlay& overlay(bool localized) const {
        return localized ? localized_ : original_;
    }
    [[nodiscard]] const std::array<std::uint16_t, 16>& palette() const { return palette_; }
private:
    AtariStartMenuSession(AtariStartMenuKeyboard keyboard, AtariIntroStartChoice choice,
        AtariStartMenuOverlay original, AtariStartMenuOverlay localized,
        std::array<std::uint16_t, 16> palette, unsigned make)
        : keyboard_(std::move(keyboard)), choice_(std::move(choice)),
          original_(std::move(original)), localized_(std::move(localized)), palette_(palette), make_(make) {}
    AtariStartMenuKeyboard keyboard_;
    AtariIntroStartChoice choice_;
    AtariStartMenuOverlay original_, localized_;
    std::array<std::uint16_t, 16> palette_;
    unsigned make_;
};

} // namespace eon
