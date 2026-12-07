#pragma once

#include "engine/native_runtime_memory.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

enum class MillenniumDosTitleTimerBranch : std::uint8_t {
    below_threshold,
    alternate_rollover,
    callback_rollover,
};

struct MillenniumDosTitleTimerEonCheckpoint {
    std::uint64_t generation = 0;
    std::uint64_t last_sequence = 0;
    std::uint16_t cs_segment = 0;
    std::uint16_t counter = 0;
    std::uint16_t threshold = 0;
    std::uint8_t alternate_flag = 0;
    std::uint8_t title_flag = 0;
    std::uint16_t callback_pointer = 0;
    std::uint16_t alternate_counter = 0;
    std::uint16_t alternate_cycle = 0;
};

struct MillenniumDosTitleTimerEonResult {
    bool accepted = false;
    std::string error;
    MillenniumDosTitleTimerEonCheckpoint checkpoint;
    MillenniumDosTitleTimerBranch branch = MillenniumDosTitleTimerBranch::below_threshold;
    NativeRuntimeEffectBatch effects;
};

// Translates only the local effects of the hash-bound English DOS title timer
// routine. It owns neither timer cadence nor DOS/BIOS interrupt state.
class MillenniumDosTitleTimerEonCompatibilityService {
public:
    static constexpr std::string_view executable_sha256 =
        "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
    static constexpr std::string_view handler_sha256 =
        "4823038dbdaa1fa5db9792968882757807766e982dcccb2757c5c58290e7211e";
    static constexpr std::string_view callback_sha256 =
        "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";

    MillenniumDosTitleTimerEonCompatibilityService(
        std::uint64_t generation, std::uint16_t cs_segment,
        std::span<const std::uint8_t> original_titles_exe);

    [[nodiscard]] MillenniumDosTitleTimerEonResult tick(
        std::uint64_t generation, std::uint16_t cs_segment,
        std::uint64_t sequence, NativeRuntimeMemory& memory);
    [[nodiscard]] const MillenniumDosTitleTimerEonCheckpoint& checkpoint() const noexcept {
        return checkpoint_;
    }

private:
    [[nodiscard]] MillenniumDosTitleTimerEonResult reject(std::string message) const;
    MillenniumDosTitleTimerEonCheckpoint checkpoint_;
};

} // namespace eon
