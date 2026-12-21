#pragma once

#include "engine/deuteros_atari_intro_host_session.hpp"
#include "engine/deuteros_atari_intro_text.hpp"
#include <limits>

namespace eon {

struct DeuterosAtariIntroRuntimeSnapshot {
    AtariStRgbaFrame frame;
    std::optional<AtariStRgbaFrame> localized_frame;
    std::optional<std::array<DeuterosAtariIntroTextPosition, 7>> text_positions;
    std::uint64_t sequence = 0;
    bool waiting = false, restored = false;
};

// Host-owned display policy for the verified, partial Atari introduction.
// The initial screen and palette are virtual ST state. No TOS execution is
// observed, and the original disk remains borrowed and read-only.
class DeuterosAtariIntroRuntime {
public:
    [[nodiscard]] bool begin(std::span<const std::uint8_t> disk,
        const DeuterosAtariRawRangeLoadPlan& plan,
        const DeuterosAtariState1DisplayServiceBoundary& source, std::uint64_t generation) {
        if (session_.state() || !generation || disk.size() < plan.source_offset
            || plan.byte_count > disk.size() - plan.source_offset
            || to_hex(sha256(disk)) != "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
            return false;
        DeuterosAtariVirtualDisplay display;
        display.generation = generation;
        display.sequence = 1;
        // A virtual 1 MiB ST screen, aligned as required by Setscreen.
        display.logical_screen = display.physical_screen = 0x78000;
        display.screen.resize(32000);
        const auto bytes = disk.subspan(plan.source_offset, plan.byte_count);
        const auto positions = deuteros_atari_intro_text_positions(bytes);
        const auto raster = raster_deuteros_atari_intro(bytes, plan, display.screen, true);
        if (!positions || !raster) return false;
        auto palette = display.palette;
        palette[0] = 0x777;
        palette[15] = 0;
        auto localized = decode_atari_st_colour_frame(AtariStColourMode::low, raster->screen, palette);
        if (!localized) return false;
        const auto frame = session_.begin(disk.subspan(plan.source_offset, plan.byte_count),
            plan, source, {generation, 2, 0}, std::move(display), true);
        if (!frame) return false;
        frame_ = frame->frame;
        localized_frame_ = std::move(localized);
        text_positions_ = positions;
        generation_ = generation;
        sequence_ = 2;
        return true;
    }

    [[nodiscard]] DeuterosAtariIntroHostDisposition submit(
        DeuterosAtariIntroHostEventKind kind, std::uint16_t key, bool repeated,
        std::span<const std::uint8_t> disk, const DeuterosAtariRawRangeLoadPlan& plan) {
        if (!generation_ || sequence_ == std::numeric_limits<std::uint64_t>::max() || disk.size() < plan.source_offset
            || plan.byte_count > disk.size() - plan.source_offset)
            return DeuterosAtariIntroHostDisposition::rejected;
        const auto result = session_.submit({generation_, ++sequence_, kind, key, repeated},
            disk.subspan(plan.source_offset, plan.byte_count), plan);
        if (result == DeuterosAtariIntroHostDisposition::restored && session_.state()) {
            const auto& display = session_.state()->display;
            auto frame = decode_atari_st_colour_frame(AtariStColourMode::low, display.screen, display.palette);
            if (frame) frame_ = std::move(*frame);
        }
        return result;
    }

    [[nodiscard]] const std::optional<AtariStRgbaFrame>& frame() const { return frame_; }
    [[nodiscard]] bool waiting() const { return session_.state() && !session_.state()->restored; }
    [[nodiscard]] bool restored() const { return session_.restore().has_value(); }
    [[nodiscard]] std::uint64_t sequence() const { return sequence_; }
    [[nodiscard]] std::optional<DeuterosAtariIntroRuntimeSnapshot> snapshot() const {
        if (!frame_) return std::nullopt;
        return DeuterosAtariIntroRuntimeSnapshot{*frame_,
            waiting() ? localized_frame_ : std::nullopt,
            waiting() ? text_positions_ : std::nullopt, sequence_, waiting(), restored()};
    }

private:
    DeuterosAtariIntroHostSession session_;
    std::optional<AtariStRgbaFrame> frame_;
    std::optional<AtariStRgbaFrame> localized_frame_;
    std::optional<std::array<DeuterosAtariIntroTextPosition, 7>> text_positions_;
    std::uint64_t generation_ = 0, sequence_ = 0;
};

} // namespace eon
