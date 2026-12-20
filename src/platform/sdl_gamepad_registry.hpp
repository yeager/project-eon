#pragma once

#include <SDL3/SDL.h>

#include <memory>
#include <unordered_map>
#include <utility>

namespace eon {

// SDL gamepad button events require an opened device. Keep each handle alive
// until removal or SDL shutdown, including devices connected at startup.
class SdlGamepadRegistry {
    struct CloseGamepad {
        void operator()(SDL_Gamepad* gamepad) const noexcept {
            if (gamepad) SDL_CloseGamepad(gamepad);
        }
    };
    using Handle = std::unique_ptr<SDL_Gamepad, CloseGamepad>;
    std::unordered_map<SDL_JoystickID, Handle> devices_;

public:
    bool open(SDL_JoystickID id) {
        if (devices_.contains(id)) return true;
        Handle device(SDL_OpenGamepad(id));
        if (!device) return false;
        devices_.emplace(id, std::move(device));
        return true;
    }

    void open_existing() {
        int count = 0;
        SDL_JoystickID* ids = SDL_GetGamepads(&count);
        if (!ids) return;
        for (int i = 0; i < count; ++i) static_cast<void>(open(ids[i]));
        SDL_free(ids);
    }

    void remove(SDL_JoystickID id) { devices_.erase(id); }
    [[nodiscard]] bool contains(SDL_JoystickID id) const { return devices_.contains(id); }
    void clear() { devices_.clear(); }
};

} // namespace eon
