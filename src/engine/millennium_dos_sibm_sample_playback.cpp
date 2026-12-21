#include "engine/millennium_dos_sibm_sample_playback.hpp"

#include "data/sha256.hpp"

#include <algorithm>

namespace eon {

MillenniumDosSibmSamplePlaybackAdmission prepare_millennium_dos_sibm_sample_playback(
    const std::span<const std::uint8_t> driver, const std::uint16_t driver_segment,
    const std::span<const std::uint8_t> voc, const std::uint64_t generation,
    const NativeRuntimeMemory& memory, const std::uint8_t prior_port_61, const std::uint8_t voice_index) {
    MillenniumDosSibmSamplePlaybackAdmission result;
    result.error = "SIBM playback requires an admitted driver and voice";
    if (!generation || !driver_segment || (voice_index != 1 && voice_index != 2 && voice_index != 10)
        || driver.size() != 2871 || voc.size() != (voice_index == 1 ? 771U : voice_index == 2 ? 514U : 2146U)
        || to_hex(sha256(driver)) != "f3224caa43c1149907f852fa98816ed68c489b70f1ba795592d684d4e51f31b1"
        || to_hex(sha256(voc)) != (voice_index == 1
            ? "5f796a7fe8bcf5113a65087f76853061f8d96065f9a3cbe66b6c61303b677a88"
            : voice_index == 2 ? "7da8ec44f635e5968a7d909a63c2539991a720718ef325a65231ebbe52d3aed3"
            : "5e3aab196c2199de9e045610cf1e5094e04619e78e2f27166d0b10a28a2b65c3")
        || driver[0x3c] != 0xcf || driver[0x3d] != 0x0a
        || voc[26] != 1 || voc[27] != (voice_index == 1 ? 0xe4 : voice_index == 2 ? 0xe3 : 0x43)
        || voc[28] != (voice_index == 1 ? 2 : voice_index == 2 ? 1 : 8) || voc[29]
        || voc[30] != (voice_index == 10 ? 90 : 156) || voc[31]) return result;
    const auto read = [&](std::uint16_t segment, std::uint16_t offset) {
        return memory.read_dos_owned_byte(segment, offset);
    };
    const auto word = [&](std::uint16_t segment, std::uint16_t offset) -> std::optional<std::uint16_t> {
        if (offset == 0xffffU) return std::nullopt;
        const auto lo = read(segment, offset), hi = read(segment, static_cast<std::uint16_t>(offset + 1U));
        if (!lo || !hi) return std::nullopt;
        return static_cast<std::uint16_t>(*lo | (static_cast<unsigned>(*hi) << 8U));
    };
    result.error = "SIBM slot-one driver code is detached";
    for (const auto& [start, size] : {std::pair{0U, 0x13U}, {0x3cU, 2U}, {0x6fbU, 0x1b8U},
             {0x973U, 0x3bU}, {0xacfU, 0x35U}})
        for (unsigned i = 0; i < size; ++i)
            if (read(driver_segment, static_cast<std::uint16_t>(start + i)) != driver[start + i])
                return result;
    result.error = "SIBM slot-one driver state is not active";
    const auto enabled = read(driver_segment, 0xcd), initialized = read(driver_segment, 0x71);
    const auto status_segment = word(driver_segment, 0x74), status_offset = word(driver_segment, 0x72);
    if (!enabled || !*enabled || !initialized || !*initialized || !status_segment || !status_offset
        || *status_offset > 0xffffU - voice_index
        || read(*status_segment, static_cast<std::uint16_t>(*status_offset + voice_index)) != 1)
        return result;
    const auto table_pointer = [&](std::uint16_t table) -> std::optional<std::uint16_t> {
        const auto offset = word(driver_segment, table), segment = word(driver_segment, table + 2U);
        if (!offset || !segment || *offset > 0xffffU - voice_index * 4U - 3U) return std::nullopt;
        const auto entry_offset = word(*segment, static_cast<std::uint16_t>(*offset + voice_index * 4U));
        const auto entry_segment = word(*segment, static_cast<std::uint16_t>(*offset + voice_index * 4U + 2U));
        if (!entry_offset || *entry_offset || !entry_segment || !*entry_segment) return std::nullopt;
        return entry_segment;
    };
    result.error = "SIBM slot-one block or sample pointer is detached";
    const auto block = table_pointer(0x7e), samples = table_pointer(0x76);
    if (!block || !samples) return result;
    for (unsigned i = 0; i < 6; ++i)
        if (read(*block, static_cast<std::uint16_t>(i)) != voc[26U + i]) return result;
    // $6fb checks for a container header at the sample pointer. This
    // admitted slot takes the raw-sample branch.
    bool header = true;
    MillenniumDosSibmSamplePlayback playback;
    playback.samples_.reserve(738);
    for (unsigned i = 0; i < voc.size() - 33U; ++i) {
        const auto value = read(*samples, static_cast<std::uint16_t>(i));
        if (!value || *value != voc[32U + i]) return result;
        if (i < 8 && *value != driver[0x13aU + i]) header = false;
        playback.samples_.push_back(*value);
    }
    if (header) return result;
    playback.generation_ = generation;
    playback.voice_index_ = voice_index;
    playback.driver_segment_ = driver_segment;
    playback.time_constant_ = voc[30];
    playback.prior_port_61_ = prior_port_61;
    playback.sample_rate_ = 1'000'000U / (256U - voc[30]);
    // $7fd decrements the length before each sample read.
    const auto count = playback.samples_.size() - 1U;
    playback.duration_frames_ = (count * MillenniumDosSibmSamplePlayback::host_rate
        + playback.sample_rate_ - 1U) / playback.sample_rate_;
    result.playback = std::move(playback);
    result.error.clear();
    return result;
}

std::vector<float> MillenniumDosSibmSamplePlayback::render(const std::size_t frames) {
    const auto count = std::min(frames, duration_frames_ - frame_);
    std::vector<float> result(count);
    for (auto& sample : result) {
        const auto index = frame_ * sample_rate_ / host_rate;
        sample = static_cast<float>(static_cast<int>(samples_[index]) - 128) / 128.0F * 0.12F;
        ++frame_;
    }
    return result;
}

NativeRuntimeEffectBatch MillenniumDosSibmSamplePlayback::completion_effects(
    const NativeRuntimeMemory& memory) const {
    if (!complete() || !generation_ || !driver_segment_ || samples_.size() < 2) return {};
    NativeRuntimeEffectBatch result{"millennium-sibm-sample-complete-" + std::to_string(generation_)
        + "-" + std::to_string(memory.revision()), true, {}};
    const auto flags = memory.read_dos_owned_byte(driver_segment_, 0xb1);
    if (!flags) return {};
    const auto put = [&](unsigned offset, std::uint8_t value) {
        result.effects.push_back({result.effects.size() + 1U,
            {NativeRuntimeAddressSpace::dos_segmented, driver_segment_, offset},
            MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::little_endian, value});
    };
    const auto last = samples_[samples_.size() - 2U];
    put(0x82, prior_port_61_); put(0x84, 1); put(0x85, last); put(0x86, last); put(0x87, time_constant_);
    put(0x8a, 1); put(0x8c, 0); put(0x8d, 0); put(0x96, 8); put(0x97, 0);
    for (unsigned i = 0; i < 4; ++i) put(0x9cU + i, 0xff);
    put(0xb1, static_cast<std::uint8_t>(*flags & ~0x20U));
    return result;
}

} // namespace eon
