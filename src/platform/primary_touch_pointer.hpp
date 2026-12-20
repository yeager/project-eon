#pragma once

#include <cmath>
#include <cstdint>
#include <optional>

namespace eon {

// One physical finger owns the emulated primary mouse button until release.
// Other fingers cannot release or move that pointer. Focus loss and session
// reset must clear ownership explicitly.
class PrimaryTouchPointer {
public:
    [[nodiscard]] bool begin(std::uint64_t id) {
        if (owner_) return false;
        owner_ = id;
        return true;
    }

    [[nodiscard]] bool owns(std::uint64_t id) const { return owner_ && *owner_ == id; }

    [[nodiscard]] bool end(std::uint64_t id) {
        if (!owns(id)) return false;
        owner_.reset();
        return true;
    }

    void clear() { owner_.reset(); }

private:
    std::optional<std::uint64_t> owner_;
};

struct TouchWindowPoint { float x; float y; };

[[nodiscard]] inline std::optional<TouchWindowPoint> touch_window_point(
    float x, float y, int width, int height) {
    if (!std::isfinite(x) || !std::isfinite(y) || x < 0 || x > 1 || y < 0 || y > 1
        || width <= 0 || height <= 0) return std::nullopt;
    return TouchWindowPoint{x * static_cast<float>(width), y * static_cast<float>(height)};
}

} // namespace eon
