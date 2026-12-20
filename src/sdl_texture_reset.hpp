#pragma once

#include <SDL3/SDL.h>

namespace eon {

// SDL_EVENT_RENDER_DEVICE_RESET invalidates every renderer texture. Revoke
// upload identities at the same time so an unchanged frame is uploaded again.
template <typename... OptionalKeys>
void reset_sdl_texture(SDL_Texture*& texture, OptionalKeys&... keys) noexcept {
    if (texture) SDL_DestroyTexture(texture);
    texture = nullptr;
    (keys.reset(), ...);
}

} // namespace eon
