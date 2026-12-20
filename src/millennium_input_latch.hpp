#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace eon {

// F1 belongs to the running Millennium process while its presentation
// profile is fixed. Other screens retain the inert historical shortcut.
[[nodiscard]] constexpr bool millennium_owns_f1(const bool launching, const bool millennium) noexcept {
    return launching && millennium;
}

// While the settings modal is open, F10 always closes or backs out of it.
// During Millennium, Shift+F10 opens settings and plain F10 belongs to the game.
[[nodiscard]] constexpr bool renderer_handles_f10(const bool launching, const bool millennium,
    const bool settings_open, const bool shift) noexcept {
    return settings_open || !millennium_owns_f1(launching, millennium) || shift;
}

// Once the DOS game owns input, Escape reaches its keyboard handler.
// Shift+Escape remains available to leave the host session.
[[nodiscard]] constexpr bool renderer_handles_escape(const bool millennium_game_active,
    const bool shift) noexcept {
    return !millennium_game_active || shift;
}

// A touch and a physical mouse can hold the same DOS button concurrently.
// Only changes to the combined level should reach the game's mouse driver.
class MillenniumPrimaryButtonSources {
public:
    [[nodiscard]] std::optional<bool> mouse(bool down) { return update(mouse_, down); }
    [[nodiscard]] std::optional<bool> touch(bool down) { return update(touch_, down); }
    void reset() noexcept { mouse_ = touch_ = false; }

private:
    std::optional<bool> update(bool& source, bool down) {
        const bool previous = mouse_ || touch_;
        source = down;
        const bool current = mouse_ || touch_;
        return previous == current ? std::nullopt : std::optional<bool>{current};
    }
    bool mouse_ = false, touch_ = false;
};

// Keep opposite edges of one DOS key in different native drive frames.
// The game IRQ state is level based, so a down/up pair in one SDL event
// batch would otherwise disappear before the game can poll it.
class MillenniumInputLatch {
public:
    struct Edge {
        std::uint8_t code;
        bool down;
        std::uint16_t x = 0, y = 0;
        bool positioned = false;
    };
    static constexpr std::size_t capacity = 256;

    template<class Deliver>
    bool submit(Edge edge, Deliver&& deliver) {
        if (edge.code >= touched_.size()) return false;
        if (!size_ && !touched_[edge.code]) {
            if (!deliver(edge)) return false;
            touched_[edge.code] = true;
            return true;
        }
        if (size_ == capacity) return false;
        queue_[(head_ + size_) % capacity] = edge;
        ++size_;
        return true;
    }

    template<class Deliver>
    void begin_frame(Deliver&& deliver) {
        touched_.fill(false);
        while (size_) {
            const auto edge = queue_[head_];
            if (touched_[edge.code]) break;
            head_ = (head_ + 1U) % capacity;
            --size_;
            if (deliver(edge)) touched_[edge.code] = true;
        }
    }

    void reset() noexcept { touched_.fill(false); head_ = 0; size_ = 0; }
    [[nodiscard]] std::size_t pending() const noexcept { return size_; }
    [[nodiscard]] bool touched_this_frame() const noexcept {
        for (const bool touched : touched_) if (touched) return true;
        return false;
    }

private:
    std::array<bool, 128> touched_{};
    std::array<Edge, capacity> queue_{};
    std::size_t head_ = 0, size_ = 0;
};

} // namespace eon
