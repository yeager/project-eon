#pragma once

#include "engine/deuteros_atari_psg_control.hpp"
#include <memory>

namespace eon {

// Owns the loaded game for the lifetime of the PSG sequencer's borrowed
// span. The host can publish only after delivering the first source VBL.
class AtariState2Resume {
public:
    AtariState2Resume(const AtariState2Resume&) = delete;
    AtariState2Resume& operator=(const AtariState2Resume&) = delete;
    AtariState2Resume(AtariState2Resume&&) = delete;
    AtariState2Resume& operator=(AtariState2Resume&&) = delete;
    [[nodiscard]] static std::unique_ptr<AtariState2Resume> create(
        std::span<const std::uint8_t> disk1, std::span<const std::uint8_t> disk2,
        std::uint64_t generation, unsigned selector, std::uint32_t clock_200hz) {
        auto load = read_atari_state2_disk(disk1, disk2, generation, selector);
        if (!load) return {};
        auto result = std::unique_ptr<AtariState2Resume>(new AtariState2Resume(std::move(*load)));
        result->frame_ = project_atari_state2_first_frame(result->load_);
        result->sound_ = DeuterosAtariPsgControl::create_state2(result->load_);
        if (!result->frame_ || !result->sound_) return {};
        // $15236 applies the palette, $155d6 initializes sound and
        // $14afe installs $14a8e before the first $155c4.
        result->clock_200hz_ = clock_200hz;
        result->vbl_slot_ = 0x14a8e;
        return result;
    }

    [[nodiscard]] bool deliver_first_vbl() {
        if (ready_ || !sound_ || vbl_slot_ != 0x14a8e || !sound_->tick_vbl()) return false;
        clock_200hz_ += 4U;
        ready_ = true;
        return true;
    }

    [[nodiscard]] const AtariState2FirstFrame* frame() const {
        return ready_ ? &*frame_ : nullptr;
    }
    [[nodiscard]] std::uint32_t clock_200hz() const { return clock_200hz_; }
    [[nodiscard]] std::uint32_t vbl_slot() const { return vbl_slot_; }
    [[nodiscard]] std::uint32_t stop_before_address() const { return ready_ ? 0x1390e : 0x155c4; }
    [[nodiscard]] std::optional<std::array<std::uint8_t, 34>> sound_control() const {
        if (!sound_) return std::nullopt;
        return sound_->control_snapshot();
    }
private:
    explicit AtariState2Resume(AtariState2DiskLoad load) : load_(std::move(load)) {}
    AtariState2DiskLoad load_;
    std::optional<AtariState2FirstFrame> frame_;
    std::optional<DeuterosAtariPsgControl> sound_;
    std::uint32_t clock_200hz_ = 0, vbl_slot_ = 0;
    bool ready_ = false;
};

} // namespace eon
