#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

#include "data/sha256.hpp"
#include "data/deuteros_amiga_data_disk.hpp"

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
    constexpr std::uint32_t first_offset = 0x14000;
    constexpr std::uint32_t chunk_bytes = 0x1600;
    constexpr std::uint32_t first_buffer = 0x26cc0;
    if (!opened_)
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

} // namespace eon
