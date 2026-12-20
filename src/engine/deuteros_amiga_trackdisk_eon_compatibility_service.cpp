#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

#include "data/sha256.hpp"
#include "data/deuteros_amiga_data_disk.hpp"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

namespace eon {
namespace {

DeuterosAmigaTrackdiskEonResult reject(std::string message) {
    return {false, std::move(message), {}, 0};
}

} // namespace

DeuterosAmigaTrackdiskEonCompatibilityService::
DeuterosAmigaTrackdiskEonCompatibilityService(const AmigaAdf& selected_disk)
    : disk_(&selected_disk) {
    if (selected_disk.kind() != AmigaDiskKind::dos
        || selected_disk.bytes(0, AmigaAdf::standard_size).size() != AmigaAdf::standard_size
        || to_hex(sha256(selected_disk.bytes(0, AmigaAdf::standard_size))) != disk_sha256) {
        throw std::invalid_argument(
            "Deuteros trackdisk requires the hash-verified English Disk 1 ADF");
    }
}

DeuterosAmigaTrackdiskEonCompatibilityService::
DeuterosAmigaTrackdiskEonCompatibilityService(
    const AmigaAdf& selected_disk, const AmigaAdf& selected_data_disk)
    : DeuterosAmigaTrackdiskEonCompatibilityService(selected_disk) {
    if (selected_data_disk.kind() != AmigaDiskKind::deuteros_data
        || selected_data_disk.identifier() != std::string("DEU\0", 4)
        || selected_data_disk.bytes(0, AmigaAdf::standard_size).size()
            != AmigaAdf::standard_size
        || to_hex(sha256(selected_data_disk.bytes(0, AmigaAdf::standard_size)))
            != data_disk_sha256) {
        throw std::invalid_argument(
            "Deuteros unit-1 trackdisk policy requires the hash-verified English Disk 2 ADF");
    }
    static_cast<void>(inspect_deuteros_amiga_data_disk_header(selected_data_disk));
    data_disk_ = &selected_data_disk;
}

DeuterosAmigaTrackdiskEonResult
DeuterosAmigaTrackdiskEonCompatibilityService::open_device(
    const DeuterosAmigaTrackdiskOpenCall& call) {
    if (opened_ || call.call_address != 0x20732 || call.exec_vector != -0x1bc
        || call.device_name_address != 0x206ac || call.device_name != "trackdisk.device"
        || call.io_request_address != 0x205e4 || call.unit != 0 || call.flags != 0
        || call.return_address != 0x20736) {
        return reject("OpenDevice is outside the hash-bound Deuteros unit-0 contract");
    }
    opened_ = true;
    read_request_address_ = call.io_request_address;
    return {true, {}, {}, 0};
}

DeuterosAmigaTrackdiskEonResult
DeuterosAmigaTrackdiskEonCompatibilityService::open_data_device(
    const DeuterosAmigaTrackdiskOpenCall& call) {
    if (!data_disk_ || data_opened_ || call.call_address != 0x2079c
        || call.exec_vector != -0x1bc || call.device_name_address != 0x206ac
        || call.device_name != "trackdisk.device"
        || call.io_request_address != 0x2063e || call.unit != 1 || call.flags != 0
        || call.return_address != 0x207a4) {
        return reject("OpenDevice is outside the hash-bound Eon data-disk unit-1 policy");
    }
    data_opened_ = true;
    return {true, {}, {}, 0};
}

DeuterosAmigaTrackdiskEonResult
DeuterosAmigaTrackdiskEonCompatibilityService::read(
    const DeuterosAmigaTrackdiskReadCall& call) {
    constexpr std::uint32_t first_offset = 0x13400;
    constexpr std::uint32_t chunk_bytes = 0x1600;
    constexpr std::uint32_t first_buffer = 0x26cc0;
    if (!opened_ || title_data_mounted_in_unit_zero_)
        return reject("ETD_READ requires the admitted Deuteros trackdisk OpenDevice");
    if (call.call_address != 0x20934 || call.exec_vector != -0x1c8
        || call.return_address != 0x20938
        || call.io_request_address != read_request_address_ || call.unit != 0
        || call.command != 0x8002 || call.length != chunk_bytes
        || completed_reads_ >= 4
        || call.disk_offset != first_offset + completed_reads_ * chunk_bytes
        || call.buffer_address != first_buffer + completed_reads_ * chunk_bytes) {
        return reject("ETD_READ request does not match the next recovered Deuteros request");
    }
    const auto source = disk_->bytes(call.disk_offset, call.length);
    if (source.size() != call.length)
        return reject("ETD_READ extent falls outside the selected original ADF");
    const auto ordinal = completed_reads_++;
    return {true, {}, source, ordinal};
}

DeuterosAmigaTrackdiskEonResult
DeuterosAmigaTrackdiskEonCompatibilityService::read_title_signature_track(
    const std::uint32_t request_address) {
    if (!opened_ || request_address != read_request_address_
        || title_signature_reads_ >= 2
        || (title_signature_reads_ == 0 && title_data_mounted_in_unit_zero_)
        || (title_signature_reads_ == 1 && !title_data_mounted_in_unit_zero_))
        return reject("Deuteros title signature read is outside the unit-0 sequence");
    const auto* mounted = title_data_mounted_in_unit_zero_ ? data_disk_ : disk_;
    if (!mounted) return reject("Deuteros title signature has no mounted unit-0 media");
    const auto bytes = mounted->bytes(0, 0x1600);
    if (bytes.size() != 0x1600) return reject("Deuteros title signature track is incomplete");
    return {true, {}, bytes, title_signature_reads_++};
}

bool DeuterosAmigaTrackdiskEonCompatibilityService::
mount_title_data_in_unit_zero_by_signature() {
    if (!opened_ || !data_opened_ || !disk_ || !data_disk_
        || title_signature_reads_ != 1 || title_data_mounted_in_unit_zero_) return false;
    const auto old_signature = disk_->bytes(0x3fc, 4);
    const auto new_signature = data_disk_->bytes(0x3fc, 4);
    constexpr auto expected = "24851bf16258841061e5dc493d56b663027f8eecc85b09153c1e89408c946e5d";
    if (old_signature.size() != 4 || new_signature.size() != 4
        || to_hex(sha256(old_signature)) == expected
        || to_hex(sha256(new_signature)) != expected) return false;
    // Both virtual units borrow the same immutable Disk 2. Unit 1's
    // independent OpenDevice state is unchanged.
    title_data_mounted_in_unit_zero_ = true;
    return true;
}

DeuterosAmigaTrackdiskEonResult
DeuterosAmigaTrackdiskEonCompatibilityService::read_title_workspace_track(
    const DeuterosAmigaTrackdiskReadCall& call) {
    if (!opened_ || !data_disk_ || !title_data_mounted_in_unit_zero_
        || title_signature_reads_ != 2 || title_workspace_reads_ >= 35)
        return reject("Deuteros workspace read requires the mounted unit-0 data disk");
    const auto ordinal = title_workspace_reads_;
    const auto offset = ordinal < 24 ? 0xbb000U + ordinal * 0x1600U
        : 0x29400U + (ordinal - 24U) * 0x1600U;
    if (call.call_address != 0x20934 || call.exec_vector != -0x1c8
        || call.return_address != 0x20938 || call.io_request_address != read_request_address_
        || call.command != 0x8002 || call.unit != 0 || call.disk_offset != offset
        || call.buffer_address != 0x256c0 || call.length != 0x1600)
        return reject("Deuteros workspace read is outside the recovered track sequence");
    const auto bytes = data_disk_->bytes(offset, call.length);
    if (bytes.size() != call.length)
        return reject("Deuteros workspace track is outside the admitted Disk 2");
    ++title_workspace_reads_;
    return {true, {}, bytes, ordinal};
}

DeuterosAmigaTitleLoadEonMediaResult
DeuterosAmigaTrackdiskEonCompatibilityService::read_title_load_media(
    const std::uint32_t request_address) {
    constexpr std::array<std::uint32_t, 4> offsets{
        0x13400, 0x14a00, 0x16000, 0x17600};
    constexpr std::array<std::uint32_t, 4> buffers{
        0x26cc0, 0x282c0, 0x298c0, 0x2aec0};
    constexpr std::uint32_t chunk_bytes = 0x1600;

    DeuterosAmigaTitleLoadEonMediaResult result;
    result.source_disk_sha256 = std::string(disk_sha256);
    result.first_disk_offset = offsets.front();
    result.destination_address = buffers.front();
    if (completed_reads_ != 0) {
        result.error = "ETD title-load media requires a fresh four-request read sequence";
        return result;
    }
    result.bytes.reserve(offsets.size() * chunk_bytes);
    for (std::size_t index = 0; index < offsets.size(); ++index) {
        const auto read_result = read({0x20934, -0x1c8, 0x20938,
            request_address, 0x8002, 0, offsets[index], buffers[index], chunk_bytes});
        if (!read_result.accepted) {
            result.bytes.clear();
            result.error = read_result.error;
            return result;
        }
        result.bytes.insert(result.bytes.end(), read_result.bytes.begin(),
            read_result.bytes.end());
        ++result.request_count;
    }
    result.accepted = result.bytes.size() == 0x5800;
    if (!result.accepted) {
        result.bytes.clear();
        result.error = "ETD title-load media did not produce the exact recovered extent";
    }
    return result;
}

} // namespace eon
