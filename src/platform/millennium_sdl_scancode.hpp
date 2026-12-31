#pragma once

#include <SDL3/SDL_scancode.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace eon {

// Set-1 positions for the admitted non-extended DOS INT 9 path. This maps
// physical SDL positions, never translated text or game-action meanings.
[[nodiscard]] inline std::optional<std::uint8_t> millennium_set1_scancode(
    const SDL_Scancode scancode) {
    // EON_ARTIFACT_POLICY_ALLOW: independently specified IBM PC/AT Set-1 scancodes.
    constexpr std::array<std::uint8_t, 26> letters{
        0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,
        0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c};
    if (scancode >= SDL_SCANCODE_A && scancode <= SDL_SCANCODE_Z)
        return letters[static_cast<std::size_t>(scancode - SDL_SCANCODE_A)];
    if (scancode >= SDL_SCANCODE_1 && scancode <= SDL_SCANCODE_9)
        return static_cast<std::uint8_t>(0x02U + scancode - SDL_SCANCODE_1);
    switch (scancode) {
    case SDL_SCANCODE_0: return 0x0b;
    case SDL_SCANCODE_ESCAPE: return 0x01;
    case SDL_SCANCODE_MINUS: return 0x0c;
    case SDL_SCANCODE_EQUALS: return 0x0d;
    case SDL_SCANCODE_BACKSPACE: return 0x0e;
    case SDL_SCANCODE_TAB: return 0x0f;
    case SDL_SCANCODE_LEFTBRACKET: return 0x1a;
    case SDL_SCANCODE_RIGHTBRACKET: return 0x1b;
    case SDL_SCANCODE_RETURN: return 0x1c;
    case SDL_SCANCODE_SEMICOLON: return 0x27;
    case SDL_SCANCODE_APOSTROPHE: return 0x28;
    case SDL_SCANCODE_GRAVE: return 0x29;
    case SDL_SCANCODE_BACKSLASH: return 0x2b;
    case SDL_SCANCODE_COMMA: return 0x33;
    case SDL_SCANCODE_PERIOD: return 0x34;
    case SDL_SCANCODE_SLASH: return 0x35;
    case SDL_SCANCODE_SPACE: return 0x39;
    // The $0a4b cursor routine samples Set-1 positions $47..$53.
    // Preserve keypad positions even when host Num Lock is enabled.
    case SDL_SCANCODE_KP_7: return 0x47;
    case SDL_SCANCODE_KP_8: return 0x48;
    case SDL_SCANCODE_KP_9: return 0x49;
    case SDL_SCANCODE_KP_4: return 0x4b;
    case SDL_SCANCODE_KP_5: return 0x4c;
    case SDL_SCANCODE_KP_6: return 0x4d;
    case SDL_SCANCODE_KP_1: return 0x4f;
    case SDL_SCANCODE_KP_2: return 0x50;
    case SDL_SCANCODE_KP_3: return 0x51;
    case SDL_SCANCODE_KP_0: return 0x52;
    case SDL_SCANCODE_KP_PERIOD: return 0x53;
    case SDL_SCANCODE_LSHIFT: return 0x2a;
    case SDL_SCANCODE_RSHIFT: return 0x36;
    case SDL_SCANCODE_LCTRL: return 0x1d;
    case SDL_SCANCODE_CAPSLOCK: return 0x3a;
    case SDL_SCANCODE_F1: return 0x3b;
    case SDL_SCANCODE_F2: return 0x3c;
    case SDL_SCANCODE_F3: return 0x3d;
    case SDL_SCANCODE_F4: return 0x3e;
    case SDL_SCANCODE_F5: return 0x3f;
    case SDL_SCANCODE_F6: return 0x40;
    case SDL_SCANCODE_F7: return 0x41;
    case SDL_SCANCODE_F8: return 0x42;
    case SDL_SCANCODE_F9: return 0x43;
    case SDL_SCANCODE_F10: return 0x44;
    case SDL_SCANCODE_F11: return 0x57;
    case SDL_SCANCODE_F12: return 0x58;
    default: return std::nullopt;
    }
}

// The game IRQ handler receives the E0 prefix as a byte before the
// navigation key's Set-1 byte. Keep this route separate from title input.
[[nodiscard]] inline std::optional<std::uint8_t> millennium_navigation_scancode(
    const SDL_Scancode scancode) {
    switch (scancode) {
    case SDL_SCANCODE_UP: return 0x48;
    case SDL_SCANCODE_DOWN: return 0x50;
    case SDL_SCANCODE_LEFT: return 0x4b;
    case SDL_SCANCODE_RIGHT: return 0x4d;
    default: return std::nullopt;
    }
}

[[nodiscard]] inline bool millennium_navigation_code(const std::uint8_t code) {
    return code == 0x48 || code == 0x50 || code == 0x4b || code == 0x4d;
}

// SDL distinguishes keypad and navigation keys. Keep separate latch slots
// for the four shared Set-1 codes, then decode before delivering the IRQ.
[[nodiscard]] inline std::optional<std::uint8_t> millennium_keypad_latch_code(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_KP_8: return 0x68;
    case SDL_SCANCODE_KP_2: return 0x69;
    case SDL_SCANCODE_KP_4: return 0x6a;
    case SDL_SCANCODE_KP_6: return 0x6b;
    default: return std::nullopt;
    }
}

[[nodiscard]] inline std::uint8_t millennium_latch_set1(std::uint8_t code) {
    switch (code) {
    case 0x68: return 0x48;
    case 0x69: return 0x50;
    case 0x6a: return 0x4b;
    case 0x6b: return 0x4d;
    default: return code;
    }
}

[[nodiscard]] inline std::optional<std::uint8_t> millennium_shared_latch_peer(std::uint8_t code) {
    switch (code) {
    case 0x68: return 0x48;
    case 0x69: return 0x50;
    case 0x6a: return 0x4b;
    case 0x6b: return 0x4d;
    case 0x48: return 0x68;
    case 0x50: return 0x69;
    case 0x4b: return 0x6a;
    case 0x4d: return 0x6b;
    default: return std::nullopt;
    }
}

} // namespace eon
