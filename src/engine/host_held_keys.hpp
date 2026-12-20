#pragma once

#include <array>
#include <cstddef>

namespace eon {

// Host key ownership survives missing SDL key-up events on focus loss.
template<std::size_t Count>
class HostHeldKeys {
public:
    void set(const std::size_t key, const bool held) noexcept {
        if (key < Count) held_[key] = held;
    }

    template<class Release>
    void release_all(Release release) {
        for (std::size_t key = 0; key < Count; ++key) {
            if (!held_[key]) continue;
            release(key);
            held_[key] = false;
        }
    }

    void clear() noexcept { held_.fill(false); }

private:
    std::array<bool, Count> held_{};
};

} // namespace eon
