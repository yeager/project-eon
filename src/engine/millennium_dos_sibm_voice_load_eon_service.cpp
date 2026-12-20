#include "engine/millennium_dos_sibm_voice_load_eon_service.hpp"

#include "data/millennium_dos_voice_bank.hpp"
#include "data/sha256.hpp"

#include <stdexcept>
#include <utility>

namespace eon {

MillenniumDosSibmVoiceLoadEonResult MillenniumDosSibmVoiceLoadEonService::execute(
    const VerifiedReleaseMedia& media, const MillenniumDosSibmStartupEonCheckpoint& startup,
    MillenniumDosCompatibilityRunner& runner) const {
    MillenniumDosSibmVoiceLoadEonResult result;
    if (startup.generation == 0 || startup.generation != runner.generation()
        || startup.driver_segment == 0 || !startup.stopped_before_function_b
        || !startup.function_zero_first_call || !startup.int08_vector_installed_eon_owned
        || startup.allocations.size() != 4
        || startup.next_function_b_request.entry_index != 1
        || startup.next_function_b_request.filename != "SFX1.VOC"
        || startup.driver_sha256 != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1") {
        result.error = "SIBM voice loading requires the owned startup continuation";
        return result;
    }
    auto staged = runner;
    try {
        const auto bank = parse_millennium_dos_voice_bank(media);
        if (bank.voices.size() != 14) throw std::runtime_error("Incomplete SIBM voice bank");
        const auto write_byte = [&](std::uint16_t segment, std::uint16_t offset, std::uint8_t value) {
            result.memory_writes.push_back({segment, offset, value});
        };
        const auto write_pointer = [&](std::uint16_t table, std::uint16_t index,
                                       std::uint16_t segment) {
            const auto offset = static_cast<std::uint16_t>(index * 4U);
            write_byte(table, offset, 0);
            write_byte(table, static_cast<std::uint16_t>(offset + 1U), 0);
            write_byte(table, static_cast<std::uint16_t>(offset + 2U), static_cast<std::uint8_t>(segment));
            write_byte(table, static_cast<std::uint16_t>(offset + 3U), static_cast<std::uint8_t>(segment >> 8U));
        };
        const auto allocate = [&](std::size_t bytes) {
            // The driver's helper requests (bytes >> 4) + 1 paragraphs.
            const auto allocation = staged.allocate_paragraphs(static_cast<std::uint32_t>(bytes / 16U + 1U));
            if (!allocation.allocation) throw std::runtime_error(allocation.error);
            return *allocation.allocation;
        };
        const auto copy = [&](std::uint16_t segment, std::span<const std::uint8_t> bytes) {
            for (std::size_t offset = 0; offset < bytes.size(); ++offset)
                write_byte(segment, static_cast<std::uint16_t>(offset), bytes[offset]);
        };
        for (std::size_t i = 0; i < bank.voices.size(); ++i) {
            const auto& voice = bank.voices[i];
            const auto bytes = media.borrow(voice.sha256);
            if (!bytes || bytes->size() < 33 || to_hex(sha256(*bytes)) != voice.sha256
                || (*bytes)[20] != 26 || (*bytes)[21] != 0 || (*bytes)[26] != 1
                || (*bytes)[31] != 0 || bytes->back() != 0)
                throw std::runtime_error("Unsupported SIBM VOC block layout");
            const auto length = static_cast<std::size_t>((*bytes)[27])
                | (static_cast<std::size_t>((*bytes)[28]) << 8U)
                | (static_cast<std::size_t>((*bytes)[29]) << 16U);
            if (length < 2 || length != bytes->size() - 31U
                || length - 2U != voice.unsigned_pcm_sample_count || length > 0xffffU)
                throw std::runtime_error("Unsupported SIBM VOC data length");
            const auto index = static_cast<std::uint16_t>(i + 1U);
            const auto header = allocate(26);
            const auto block = allocate(6);
            const auto samples = allocate(length - 2U);
            write_pointer(startup.allocations[2].segment, index, header.segment);
            write_pointer(startup.allocations[3].segment, index, block.segment);
            write_pointer(startup.allocations[1].segment, index, samples.segment);
            copy(header.segment, bytes->first(26));
            copy(block.segment, bytes->subspan(26, 6));
            copy(samples.segment, bytes->subspan(32, length - 2U));
            write_byte(startup.allocations[0].segment, index, 1);
            result.entries.push_back({voice.original_filename, voice.sha256, index,
                header, block, samples, length - 2U});
        }
    } catch (const std::exception& error) {
        result.error = error.what();
        result.entries.clear();
        result.memory_writes.clear();
        return result;
    }
    runner = std::move(staged);
    result.accepted = true;
    return result;
}

} // namespace eon
