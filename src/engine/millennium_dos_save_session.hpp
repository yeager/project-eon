#pragma once

#include "data/millennium_dos_game_data.hpp"

#include <cstddef>
#include <cstdint>
#include <array>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace eon {

class NativeRuntimeMemory;

// Reads only the four loader-proven columns from the owned game CS.
// Returns no table for an unrecognised executable or incomplete ownership.
[[nodiscard]] std::optional<std::array<MillenniumDosStateTableEntry,
    MillenniumDosSaveLayout::state_table_count>> capture_millennium_dos_state_table(
        const NativeRuntimeMemory& memory, std::uint16_t game_segment,
        std::span<const std::uint8_t> game);

// A read-only view of one original English DOS save serialization.  This is
// intentionally not a save-game implementation: it has no setters, export,
// or simulation rules.  It preserves the input bytes in memory so that known
// table fields and still-opaque ranges can be inspected together.
class MillenniumDosSaveSession {
public:
    explicit MillenniumDosSaveSession(std::span<const std::uint8_t> serialized);

    [[nodiscard]] const MillenniumDosSaveLayout& layout() const { return layout_; }
    [[nodiscard]] const MillenniumDosStateTableEntry& state_record(std::size_t index) const;

    // Original file bytes, retained verbatim in memory.  No archive or save
    // file is unpacked, written, or modified by this class.
    [[nodiscard]] std::span<const std::uint8_t> serialized_bytes() const { return serialized_; }
    [[nodiscard]] std::span<const std::uint8_t> opaque_bytes(
        std::size_t offset, std::size_t length) const;
    [[nodiscard]] const std::string& sha256() const { return sha256_; }

    // Project only the verified four-word table into a private byte buffer.
    // All unmodelled bytes retain their template values. This does not
    // serialize a complete runtime or write any file.
    [[nodiscard]] std::vector<std::uint8_t> project_state_table(
        std::span<const MillenniumDosStateTableEntry> entries) const;

private:
    std::vector<std::uint8_t> serialized_;
    MillenniumDosSaveLayout layout_;
    std::string sha256_;
};

} // namespace eon
