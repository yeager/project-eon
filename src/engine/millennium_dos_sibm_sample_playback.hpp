#pragma once

#include "engine/native_runtime_memory.hpp"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

struct MillenniumDosSibmSamplePlaybackAdmission;

// Eon host audio for the source-bound SIBM $0e / admitted slot paths. The DOS
// driver polls the PIT synchronously. Host frames use the VOC time constant
// as a deterministic clock and do not claim historical CPU/PIT timing.
class MillenniumDosSibmSamplePlayback {
public:
    static constexpr std::uint32_t host_rate = 48'000;
    [[nodiscard]] std::vector<float> render(std::size_t frames);
    [[nodiscard]] bool complete() const noexcept { return frame_ == duration_frames_; }
    [[nodiscard]] std::size_t duration_frames() const noexcept { return duration_frames_; }
    [[nodiscard]] std::size_t rendered_frames() const noexcept { return frame_; }
    [[nodiscard]] std::uint32_t sample_rate() const noexcept { return sample_rate_; }
    [[nodiscard]] std::uint8_t voice_index() const noexcept { return voice_index_; }
    [[nodiscard]] bool belongs_to(std::uint64_t generation, std::uint16_t segment) const noexcept {
        return generation_ == generation && driver_segment_ == segment;
    }
    [[nodiscard]] NativeRuntimeEffectBatch completion_effects(
        const NativeRuntimeMemory& memory) const;

private:
    friend struct MillenniumDosSibmSamplePlaybackAdmission;
    friend MillenniumDosSibmSamplePlaybackAdmission prepare_millennium_dos_sibm_sample_playback(
        std::span<const std::uint8_t>, std::uint16_t, std::span<const std::uint8_t>,
        std::uint64_t, const NativeRuntimeMemory&, std::uint8_t, std::uint8_t);
    std::vector<std::uint8_t> samples_;
    std::uint64_t generation_ = 0;
    std::uint16_t driver_segment_ = 0;
    std::uint32_t sample_rate_ = 0;
    std::uint8_t time_constant_ = 0;
    std::uint8_t voice_index_ = 0;
    std::uint8_t prior_port_61_ = 0;
    std::size_t frame_ = 0, duration_frames_ = 0;
};

struct MillenniumDosSibmSamplePlaybackAdmission {
    std::optional<MillenniumDosSibmSamplePlayback> playback;
    std::string error;
};

// The English DOS SFX1, SFX2 and SFXA slots are admitted. All pointers and PCM bytes
// must resolve to the already loaded, owned driver allocations.
[[nodiscard]] MillenniumDosSibmSamplePlaybackAdmission prepare_millennium_dos_sibm_sample_playback(
    std::span<const std::uint8_t> driver, std::uint16_t driver_segment,
    std::span<const std::uint8_t> voc, std::uint64_t generation,
    const NativeRuntimeMemory& memory, std::uint8_t prior_port_61, std::uint8_t voice_index = 1);

} // namespace eon
