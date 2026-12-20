#pragma once

#include "data/sha256.hpp"
#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <utility>

namespace eon {

// Source-bounded arithmetic for SIBM.DRV. No PIT, PIC, BIOS or host clock
// is driven by this model. The caller supplies the observed accumulator.
struct MillenniumDosSibmPitPeriod {
    std::uint16_t programmed_divisor = 0;
    std::uint16_t accumulator_increment = 0;
};

struct MillenniumDosSibmIrq0Step {
    std::uint16_t accumulator = 0;
    bool chain_prior_irq0 = false;
};

struct MillenniumDosSibmIrq0InitialState {
    std::uint16_t accumulator = 0;
    std::uint16_t increment = 0xffff;
};

struct MillenniumDosSibmPlaybackPitSetup {
    std::uint16_t source_word = 0;
    std::uint16_t divisor = 0;
    std::uint16_t accumulator_increment = 0;
};

// $640 divides unsigned DX:AX=$0012:$34dc by ES:[BX+$0c].
// A zero divisor or a quotient exceeding AX raises a CPU divide error.
[[nodiscard]] inline std::optional<MillenniumDosSibmPlaybackPitSetup>
project_millennium_dos_sibm_playback_pit_setup(std::uint16_t source_word) noexcept {
    if (!source_word) return std::nullopt;
    constexpr std::uint32_t numerator = 0x1234dcU;
    const auto quotient = numerator / source_word;
    if (quotient > 0xffffU) return std::nullopt;
    const auto divisor = static_cast<std::uint16_t>(quotient);
    return MillenniumDosSibmPlaybackPitSetup{source_word, divisor,
        divisor ? divisor : std::uint16_t{0xffff}};
}

[[nodiscard]] inline bool admit_millennium_dos_sibm_irq0_source(
    std::span<const std::uint8_t> driver) {
    if (driver.size() != 2871 || to_hex(sha256(driver))
        != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") return false;
    const auto matches = [&](unsigned at, unsigned size, const char* hash) {
        return to_hex(sha256(driver.subspan(at, size))) == hash;
    };
    return matches(0x203, 0x21, "ad25ddfe934863d3ae3479d5a1cd875175742d41adf30143a407f41543f4fad9")
        && matches(0x221, 0x2a, "4fd2fb8ee42b5990f90a0d449db7486bfdb01270e499d490b2ce9ccd2e3f456d")
        && matches(0x34d, 0xd7, "3f2ab2b798a0ae1e2923de9d012581cd5a332946bf188f1bbd352107743221b1")
        && matches(0x640, 0x10, "83dd03432db74ddf7bc9a7fab152272bbdba856598df574b698170acbc6364f0");
}

// First function zero installs the vector without programming PIT channel 0.
// Check the loaded driver, including its initial words, before admitting them.
[[nodiscard]] inline std::optional<MillenniumDosSibmIrq0InitialState>
capture_millennium_dos_sibm_irq0_initial_state(const NativeRuntimeMemory& memory,
    std::uint16_t segment, std::span<const std::uint8_t> driver) {
    if (!segment || !admit_millennium_dos_sibm_irq0_source(driver)) return std::nullopt;
    for (const auto& [start, end] : {std::pair{0xc7U, 0xcbU},
            {0x203U, 0x221U}, {0x221U, 0x24bU}, {0x4a8U, 0x4c8U}, {0xa27U, 0xa9dU}})
        for (unsigned at = start; at < end; ++at)
            if (memory.read_dos_owned_byte(segment, static_cast<std::uint16_t>(at)) != driver[at])
                return std::nullopt;
    if (driver[0xc7] != 0 || driver[0xc8] != 0 || driver[0xc9] != 0xff || driver[0xca] != 0xff)
        return std::nullopt;
    return MillenniumDosSibmIrq0InitialState{};
}

// Capture the operand at the actual $640 call boundary. The caller must
// supply the observed ES:BX; no VOC field or playback rate is inferred.
[[nodiscard]] inline std::optional<MillenniumDosSibmPlaybackPitSetup>
capture_millennium_dos_sibm_playback_pit_setup(const NativeRuntimeMemory& memory,
    std::uint16_t driver_segment, std::span<const std::uint8_t> driver,
    std::uint16_t es, std::uint16_t bx) {
    if (!driver_segment || !es || bx > 0xfff2U || !admit_millennium_dos_sibm_irq0_source(driver))
        return std::nullopt;
    for (const auto& [start, end] : {std::pair{0x203U, 0x221U}, {0x640U, 0x650U}})
        for (unsigned at = start; at < end; ++at)
            if (memory.read_dos_owned_byte(driver_segment, static_cast<std::uint16_t>(at)) != driver[at])
                return std::nullopt;
    const auto lo = memory.read_dos_owned_byte(es, static_cast<std::uint16_t>(bx + 0x0cU));
    const auto hi = memory.read_dos_owned_byte(es, static_cast<std::uint16_t>(bx + 0x0dU));
    if (!lo || !hi) return std::nullopt;
    return project_millennium_dos_sibm_playback_pit_setup(
        static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U)));
}

// $203 stores AX in $c9, except AX=0 stores $ffff there.
// The two writes to PIT channel 0 still receive the original AX.
[[nodiscard]] inline MillenniumDosSibmPitPeriod millennium_dos_sibm_pit_period(
    std::uint16_t ax) noexcept {
    return {ax, ax ? ax : std::uint16_t{0xffff}};
}

// $3f9..$418 adds $c9 to $c7. Carry or a result of $ffff
// chains the saved IRQ0 after subtracting $ffff. Otherwise it sends EOI.
[[nodiscard]] inline MillenniumDosSibmIrq0Step step_millennium_dos_sibm_irq0(
    std::uint16_t accumulator, std::uint16_t increment) noexcept {
    const auto sum = static_cast<std::uint32_t>(accumulator) + increment;
    const bool chain = sum >= 0xffffU;
    return {static_cast<std::uint16_t>(chain ? sum - 0xffffU : sum), chain};
}

} // namespace eon
