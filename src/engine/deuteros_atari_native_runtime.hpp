#pragma once

#include "engine/deuteros_atari_state0_game_entry.hpp"
#include "engine/deuteros_atari_mouse_buttons.hpp"
#include "platform/atari_st_frame.hpp"
#include "game_text_localization.hpp"

#include <memory>
#include <optional>
#include <span>

namespace eon {

enum class DeuterosAtariMenuPhase { none, language, disk_prompt, source_boundary };
struct DeuterosAtariMenuLabel {
    std::string id;
    unsigned x, y, width, height;
};
// A delivered interrupt, stopped within its source callback. Foreground
// cannot resume until the remaining callback services return.
struct DeuterosAtariVblProjection {
    std::uint32_t stop_before_address, game_clock_200hz;
    std::uint16_t d1_low;
    std::optional<std::uint16_t> palette;
    std::uint32_t foreground_resume_address = 0;
};

struct DeuterosAtariNativeRuntimeSnapshot {
    AtariStRgbaFrame frame;
    std::uint64_t sequence = 0;
    DeuterosAtariState0GameEntry entry;
    std::uint32_t stop_before_address = 0;
    DeuterosAtariMouseButtons mouse_buttons;
    std::optional<AdmittedGameText> wait_text{};
    std::array<std::uint16_t, 16> display_palette{};
    // Changes whenever the displayed pixels change, including source
    // palette fades while the game frame counter remains fixed.
    std::uint64_t presentation_revision = 1;
    // Nonzero when source execution needs previously owned virtual RAM.
    std::uint32_t required_workspace_address = 0;
    std::uint32_t required_workspace_bytes = 0;
    DeuterosAtariMenuPhase menu_phase = DeuterosAtariMenuPhase::none;
    std::vector<DeuterosAtariMenuLabel> menu_labels;
    std::vector<AdmittedGameText> menu_text;
    std::optional<DeuterosAtariVblProjection> vbl_projection;
    bool startup_palette_pending = false;
    bool startup_palette_delivered = false;
    std::optional<AdmittedGameText> sidebar_text{};
};

// Owns the virtual state reached through the physical raw-track loader.
class DeuterosAtariNativeRuntime {
public:
    DeuterosAtariNativeRuntime();
    ~DeuterosAtariNativeRuntime();
    DeuterosAtariNativeRuntime(DeuterosAtariNativeRuntime&&) noexcept;
    DeuterosAtariNativeRuntime& operator=(DeuterosAtariNativeRuntime&&) noexcept;
    [[nodiscard]] bool begin(std::span<const std::uint8_t> disk, std::uint64_t generation);
    [[nodiscard]] bool advance();
    [[nodiscard]] bool observe_mouse_buttons(bool left, bool right);
    // Zero denotes release. Number-row make codes 2..4 and Return $1c
    // are the supported source keyboard inputs.
    [[nodiscard]] bool observe_key(unsigned make_code);
    // GEMDOS direct console byte, distinct from an IKBD make code.
    [[nodiscard]] bool observe_console_key(unsigned ascii);
    [[nodiscard]] bool observe_mouse_position(std::uint16_t x,std::uint16_t y);
    [[nodiscard]] bool select_disk2(std::span<const std::uint8_t> disk);
    [[nodiscard]] const std::optional<DeuterosAtariNativeRuntimeSnapshot>& snapshot() const;
private:
    struct State;
    std::unique_ptr<State> state_;
    std::optional<DeuterosAtariNativeRuntimeSnapshot> snapshot_;
};

} // namespace eon
