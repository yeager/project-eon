#pragma once

#include "data/amiga_adf.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace eon {

struct DeuterosAmigaTrackdiskOpenCall {
    std::uint32_t call_address = 0;
    std::int16_t exec_vector = 0;
    std::uint32_t device_name_address = 0;
    std::string_view device_name;
    std::uint32_t io_request_address = 0;
    std::uint32_t unit = 0;
    std::uint32_t flags = 0;
    std::uint32_t return_address = 0;
};

struct DeuterosAmigaTrackdiskReadCall {
    std::uint32_t call_address = 0;
    std::int16_t exec_vector = 0;
    std::uint32_t return_address = 0;
    std::uint32_t io_request_address = 0;
    std::uint16_t command = 0;
    std::uint32_t unit = 0;
    std::uint32_t disk_offset = 0;
    std::uint32_t buffer_address = 0;
    std::uint32_t length = 0;
};

struct DeuterosAmigaTrackdiskEonResult {
    bool accepted = false;
    std::string error;
    std::span<const std::uint8_t> bytes;
    std::uint32_t request_ordinal = 0;
};

// Bytes supplied by Eon's hash-bound read-only Disk 1 policy. This is not a
// claim about payload bytes returned by an original Exec DoIO call.
struct DeuterosAmigaTitleLoadEonMediaResult {
    bool accepted = false;
    std::string error;
    std::vector<std::uint8_t> bytes;
    std::string source_disk_sha256;
    std::uint32_t first_disk_offset = 0;
    std::uint32_t destination_address = 0;
    std::uint32_t request_count = 0;
    bool original_doio_payload_observed = false;
};

enum class DeuterosAmigaTrackdiskEonRuntimeProvenance : std::uint8_t {
    eon_virtual_read_only_disk1_device,
};

struct DeuterosAmigaTrackdiskEonCheckpoint {
    std::uint64_t generation = 0;
    DeuterosAmigaTrackdiskEonRuntimeProvenance provenance =
        DeuterosAmigaTrackdiskEonRuntimeProvenance::eon_virtual_read_only_disk1_device;
    std::string disk_sha256;
    std::string data_disk_sha256;
    std::uint32_t open_device_call_address = 0x20732;
    std::uint32_t open_device_request_address = 0x205e4;
    std::uint32_t eon_open_device_result = 0;
    std::uint32_t stop_before_address = 0x2072e;
    std::uint32_t second_open_device_call_address = 0;
    std::uint32_t second_open_device_request_address = 0;
    std::uint32_t second_open_device_unit = 0;
    bool second_open_device_call_verified = false;
    bool second_open_device_result_fabricated = false;
    std::uint32_t completed_read_count = 0;
    bool opened = false;
    std::uint32_t eon_data_open_device_result = 0;
    bool data_disk_opened = false;
    bool data_disk_open_result_is_eon_policy = false;
    bool original_data_open_device_result_observed = false;
    bool disk_source_mutated = false;
    bool original_open_device_result_observed = false;
    bool original_exec_boundary_mutated = false;
    bool title_load_media_prefetched_by_eon = false;
    std::string title_load_prefetch_sha256;
    bool title_load_media_staged_by_eon = false;
    bool title_load_original_doio_payload_observed = false;
    bool title_load_eon_doio_completed = false;
    std::string title_load_media_sha256;
    std::uint32_t title_load_media_bytes = 0;
    bool title_load_selector_observed = false;
    bool title_load_selector_eon_read = false;
    std::uint16_t title_load_selector_value = 0;
    bool title_load_copy_staged_by_eon = false;
    bool title_load_original_copy_observed = false;
    std::uint32_t title_load_copy_source_address = 0;
    std::uint32_t title_load_copy_destination_address = 0;
    std::uint32_t title_load_copy_bytes = 0;
    std::string title_load_copy_sha256;
    std::uint32_t active_dispatch_table_base = 0;
    std::optional<std::uint16_t> active_dispatch_table_word;
    std::string active_dispatch_table_word_sha256;
    std::uint32_t active_dispatch_table_target = 0;
    bool eon_command_stream_loaded = false;
    bool original_command_bytes_observed = false;
    std::uint32_t eon_command_stream_address = 0;
    std::uint32_t eon_command_stream_bytes = 0;
    std::string eon_command_stream_sha256;
};

// Eon-native, read-only media service for the hash-identified Deuteros
// English Disk 1. The source ADF remains borrowed and immutable. This is a
// deliberately narrow device contract, not an Amiga trackdisk emulator.
class DeuterosAmigaTrackdiskEonCompatibilityService {
public:
    static constexpr std::string_view disk_sha256 =
        "6ea0cc68d3af37203a885032eddf7c28e839e6abb59d8c9cd3792f1308bdec38";
    static constexpr std::string_view data_disk_sha256 =
        "99909db1e190be02e049084743af44f00e331be6bf2d97b4831ada5fe4c30b4a";

    explicit DeuterosAmigaTrackdiskEonCompatibilityService(const AmigaAdf& selected_disk);
    DeuterosAmigaTrackdiskEonCompatibilityService(
        const AmigaAdf& selected_disk, const AmigaAdf& selected_data_disk);

    [[nodiscard]] DeuterosAmigaTrackdiskEonResult open_device(
        const DeuterosAmigaTrackdiskOpenCall& call);
    // Eon's explicitly owned unit-1 policy accepts OpenDevice only for the
    // exact clean custom DEU data disk. It does not claim an original result
    // or imply that a data format/read contract has been recovered.
    [[nodiscard]] DeuterosAmigaTrackdiskEonResult open_data_device(
        const DeuterosAmigaTrackdiskOpenCall& call);
    [[nodiscard]] DeuterosAmigaTrackdiskEonResult read(
        const DeuterosAmigaTrackdiskReadCall& call);
    [[nodiscard]] DeuterosAmigaTitleLoadEonMediaResult read_title_load_media(
        std::uint32_t request_address);
    // The title's signature check uses the unit-0 request. A separately
    // admitted unit-1 disk may be mounted there by Eon's signature policy.
    [[nodiscard]] DeuterosAmigaTrackdiskEonResult read_title_signature_track(
        std::uint32_t request_address);
    [[nodiscard]] bool mount_title_data_in_unit_zero_by_signature();
    [[nodiscard]] DeuterosAmigaTrackdiskEonResult read_title_workspace_track(
        const DeuterosAmigaTrackdiskReadCall& call);
    [[nodiscard]] bool title_data_mounted_in_unit_zero() const noexcept {
        return title_data_mounted_in_unit_zero_;
    }
    [[nodiscard]] bool opened() const noexcept { return opened_; }
    [[nodiscard]] std::uint32_t completed_read_count() const noexcept { return completed_reads_; }

private:
    const AmigaAdf* disk_ = nullptr;
    const AmigaAdf* data_disk_ = nullptr;
    bool opened_ = false;
    bool data_opened_ = false;
    std::uint32_t read_request_address_ = 0;
    std::uint32_t completed_reads_ = 0;
    std::uint32_t title_signature_reads_ = 0;
    std::uint32_t title_workspace_reads_ = 0;
    bool title_data_mounted_in_unit_zero_ = false;
};

} // namespace eon
