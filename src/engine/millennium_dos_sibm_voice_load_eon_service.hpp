#pragma once

#include "engine/millennium_dos_sibm_startup_eon_compatibility_service.hpp"
#include "platform/game_data.hpp"

namespace eon {

struct MillenniumDosSibmVoiceLoadEonEntry {
    std::string filename;
    std::string sha256;
    std::uint16_t index = 0;
    MillenniumDosParagraphAllocation header;
    MillenniumDosParagraphAllocation block_header;
    MillenniumDosParagraphAllocation samples;
    std::size_t sample_byte_count = 0;
};

struct MillenniumDosSibmVoiceLoadEonResult {
    bool accepted = false;
    std::string error;
    std::vector<MillenniumDosSibmVoiceLoadEonEntry> entries;
    std::vector<MillenniumDosSibmStartupEonMemoryWrite> memory_writes;
    std::uint16_t next_address = 0xd0c6;
    bool original_dos_results_observed = false;
};

// Reconstructs the exact first-block reads performed by the SIBM loader.
// The caller applies the writes only after the entire transaction succeeds.
class MillenniumDosSibmVoiceLoadEonService final {
public:
    [[nodiscard]] MillenniumDosSibmVoiceLoadEonResult execute(
        const VerifiedReleaseMedia& media,
        const MillenniumDosSibmStartupEonCheckpoint& startup,
        MillenniumDosCompatibilityRunner& runner) const;
};

} // namespace eon
