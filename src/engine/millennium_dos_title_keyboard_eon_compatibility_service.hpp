#pragma once

#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <span>
#include <string>
#include <string_view>

namespace eon {

struct MillenniumDosTitleKeyboardEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t last_sequence = 0;
    std::uint16_t cs_segment = 0;
    std::uint8_t last_scan_code = 0;
    std::uint16_t last_state_address = 0;
    bool key_down = false;
    bool old_int9_chain_invoked = false;
    bool original_irq_observed = false;
};

struct MillenniumDosTitleKeyboardEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleKeyboardEonCheckpoint checkpoint;
};

// Applies only the hash-bound local key-state stores of TITLES.EXE's INT 9
// handler. The SDL scan-code mapping is an Eon policy; the prior IRQ vector,
// PIC acknowledgement, and original interrupt result remain outside this
// service.
class MillenniumDosTitleKeyboardEonCompatibilityService final {
public:
    static constexpr std::string_view executable_sha256 =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    static constexpr std::string_view handler_sha256 =
        "ddffb23923176ab10e635128aa0f8e876c71df299689c77d9d28e0a5807e563d";

    MillenniumDosTitleKeyboardEonCompatibilityService(
        std::uint64_t generation, std::uint16_t cs_segment,
        std::span<const std::uint8_t> original_titles_exe);

    [[nodiscard]] MillenniumDosTitleKeyboardEonResult submit(
        std::uint64_t generation, std::uint16_t cs_segment,
        std::uint64_t sequence, std::uint8_t set1_scan_code,
        bool key_down, std::span<const std::uint8_t> original_titles_exe,
        NativeRuntimeMemory& memory);

    [[nodiscard]] const MillenniumDosTitleKeyboardEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    MillenniumDosTitleKeyboardEonCheckpoint checkpoint_;
};

} // namespace eon
