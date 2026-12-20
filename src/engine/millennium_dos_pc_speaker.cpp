#include "engine/millennium_dos_pc_speaker.hpp"

#include <stdexcept>

namespace eon {

MillenniumDosPcSpeaker::MillenniumDosPcSpeaker(const std::uint32_t sample_rate)
    : sample_rate_(sample_rate) {
    if (sample_rate_ == 0)
        throw std::invalid_argument("PC speaker sample rate must be nonzero");
}

bool MillenniumDosPcSpeaker::write_port(const std::uint16_t port,
    const std::uint8_t value) {
    switch (port) {
    case 0x61: {
        const auto was_enabled = enabled();
        port_61_ = value;
        if (was_enabled != enabled()) phase_ = 0;
        return true;
    }
    case 0x43:
        if (value != 0xb6) return false; // channel 2, lobyte/hibyte, mode 3
        pit_command_ = value;
        divisor_low_.reset();
        return true;
    case 0x42:
        if (pit_command_ != 0xb6) return false;
        if (!divisor_low_) {
            divisor_low_ = value;
            return true;
        }
        divisor_ = static_cast<std::uint16_t>(
            static_cast<std::uint16_t>(value) << 8U | *divisor_low_);
        divisor_low_.reset();
        phase_ = 0;
        return true;
    default:
        return false;
    }
}

void MillenniumDosPcSpeaker::reset() {
    port_61_ = 0;
    pit_command_ = 0;
    divisor_low_.reset();
    divisor_ = 0;
    phase_ = 0;
}

std::vector<float> MillenniumDosPcSpeaker::render(const std::size_t frames) {
    std::vector<float> samples(frames, 0.0F);
    if (!enabled()) return samples;

    const auto effective_divisor = divisor_ == 0 ? 65'536U : divisor_;
    const auto step = (static_cast<std::uint64_t>(pit_clock_hz) << 32U)
        / (static_cast<std::uint64_t>(effective_divisor) * sample_rate_);
    for (auto& sample : samples) {
        sample = (phase_ & 0x80000000ULL) != 0 ? 0.12F : -0.12F;
        phase_ = (phase_ + step) & 0xffffffffULL;
    }
    return samples;
}

} // namespace eon
