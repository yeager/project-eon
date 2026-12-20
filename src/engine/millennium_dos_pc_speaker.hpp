#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace eon {

// Small Eon-side model of the IBM PC PIT channel 2 / speaker gate. It accepts
// only the command emitted by the supported SIBM path and leaves DOS vector
// and IRQ policy to the runtime service that owns those effects.
class MillenniumDosPcSpeaker {
public:
    static constexpr std::uint32_t pit_clock_hz = 1'193'182;
    static constexpr std::uint32_t default_sample_rate = 48'000;

    explicit MillenniumDosPcSpeaker(std::uint32_t sample_rate = default_sample_rate);

    [[nodiscard]] bool write_port(std::uint16_t port, std::uint8_t value);
    void reset();
    [[nodiscard]] std::uint8_t port_61() const { return port_61_; }
    [[nodiscard]] std::uint16_t divisor() const { return divisor_; }
    [[nodiscard]] bool pit_mode3_channel2_selected() const { return pit_command_ == 0xb6; }
    [[nodiscard]] bool awaiting_divisor_high_byte() const { return divisor_low_.has_value(); }
    [[nodiscard]] bool enabled() const { return (port_61_ & 0x03U) == 0x03U; }
    [[nodiscard]] std::vector<float> render(std::size_t frames);

private:
    std::uint32_t sample_rate_;
    std::uint8_t port_61_ = 0;
    std::uint8_t pit_command_ = 0;
    std::optional<std::uint8_t> divisor_low_;
    std::uint16_t divisor_ = 0;
    std::uint64_t phase_ = 0;
};

} // namespace eon
