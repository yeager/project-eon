#include "engine/millennium_dos_pc_speaker.hpp"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <stdexcept>

int main() {
    bool rejected_rate = false;
    try {
        const eon::MillenniumDosPcSpeaker invalid(0);
        static_cast<void>(invalid);
    } catch (const std::invalid_argument&) {
        rejected_rate = true;
    }
    assert(rejected_rate);

    eon::MillenniumDosPcSpeaker speaker;
    const auto disabled = speaker.render(32);
    assert(disabled.size() == 32);
    assert(std::all_of(disabled.begin(), disabled.end(),
        [](const float sample) { return sample == 0.0F; }));

    assert(speaker.write_port(0x43, 0xb6));
    assert(speaker.write_port(0x42, 0x98)); // 440 Hz, PIT divisor 2712
    assert(speaker.write_port(0x42, 0x0a));
    assert(speaker.divisor() == 0x0a98);
    assert(speaker.write_port(0x61, 0x03));
    const auto tone = speaker.render(480);
    assert(tone.size() == 480);
    assert(std::all_of(tone.begin(), tone.end(), [](const float sample) {
        return std::abs(sample) == 0.12F;
    }));
    const auto first_sign = std::signbit(tone.front());
    std::size_t transitions = 0;
    auto prior_sign = first_sign;
    for (const auto sample : tone) {
        const auto sign = std::signbit(sample);
        if (sign != prior_sign) ++transitions;
        prior_sign = sign;
    }
    assert(transitions >= 8 && transitions <= 10); // about 440 Hz over 10 ms

    assert(!speaker.write_port(0x43, 0x36)); // channel 0 is not the speaker timer
    assert(!speaker.write_port(0x40, 0x00));
    assert(speaker.write_port(0x61, 0x00));
    const auto muted = speaker.render(8);
    assert(std::all_of(muted.begin(), muted.end(),
        [](const float sample) { return sample == 0.0F; }));
}
