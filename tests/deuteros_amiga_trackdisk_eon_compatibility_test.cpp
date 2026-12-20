#include "data/amiga_adf.hpp"
#include "data/sha256.hpp"
#include "data/zip_archive.hpp"
#include "engine/deuteros_amiga_trackdisk_eon_compatibility_service.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#ifndef EON_DIRECT_DATA_DIR
#define EON_DIRECT_DATA_DIR ""
#endif

int main() {
    using namespace eon;
    constexpr std::string_view archive_hash =
        "7ecaa0457ad2b61b417bbe62943a4a11b4d164acfbc5a5097e95f8f7d1360533";
    constexpr std::string_view data_archive_hash =
        "b98ee3c36141773485c5e03dd8bb4aa59784eaf08a1363fa6a2951a5eb5fdc0a";
    constexpr std::string_view disk_hash =
        DeuterosAmigaTrackdiskEonCompatibilityService::disk_sha256;
    constexpr std::string_view data_disk_hash =
        DeuterosAmigaTrackdiskEonCompatibilityService::data_disk_sha256;
    const std::filesystem::path data_dir(EON_DIRECT_DATA_DIR);
    std::filesystem::path archive_path;
    std::filesystem::path data_archive_path;
    if (std::filesystem::is_directory(data_dir)) {
        for (const auto& entry : std::filesystem::directory_iterator(data_dir)) {
            if (!entry.is_regular_file()) continue;
            try {
                if (to_hex(sha256_file(entry.path())) == archive_hash) {
                    archive_path = entry.path();
                }
                if (to_hex(sha256_file(entry.path())) == data_archive_hash)
                    data_archive_path = entry.path();
            } catch (const std::exception&) {
            }
        }
    }
    if (archive_path.empty() || data_archive_path.empty()) {
        std::cout << "SKIP: exact Deuteros English Disk 1 or Disk 2 archive is unavailable\n";
        return 77;
    }

    const auto archive = ZipArchive::open_verified(archive_path, archive_hash);
    const auto data_archive = ZipArchive::open_verified(data_archive_path, data_archive_hash);
    auto disk_bytes = archive.extract_asset_by_sha256(disk_hash);
    auto data_disk_bytes = data_archive.extract_asset_by_sha256(data_disk_hash);
    assert(disk_bytes && disk_bytes->size() == AmigaAdf::standard_size);
    assert(data_disk_bytes && data_disk_bytes->size() == AmigaAdf::standard_size);
    const AmigaAdf disk{std::span<const std::uint8_t>(*disk_bytes)};
    const AmigaAdf data_disk{std::span<const std::uint8_t>(*data_disk_bytes)};
    const auto before_hash = to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size)));
    const auto data_before_hash = to_hex(sha256(
        data_disk.bytes(0, AmigaAdf::standard_size)));
    assert(before_hash == disk_hash);
    assert(data_before_hash == data_disk_hash);

    auto changed = *disk_bytes;
    changed[0x2000] ^= 0x01;
    const AmigaAdf wrong_disk(std::move(changed));
    bool wrong_disk_rejected = false;
    try {
        static_cast<void>(DeuterosAmigaTrackdiskEonCompatibilityService(wrong_disk));
    } catch (const std::invalid_argument&) {
        wrong_disk_rejected = true;
    }
    assert(wrong_disk_rejected);

    auto wrong_data_disk_bytes = *data_disk_bytes;
    wrong_data_disk_bytes[0x2000] ^= 0x01;
    const AmigaAdf wrong_data_disk(std::move(wrong_data_disk_bytes));
    bool wrong_data_disk_rejected = false;
    try {
        static_cast<void>(DeuterosAmigaTrackdiskEonCompatibilityService(
            disk, wrong_data_disk));
    } catch (const std::invalid_argument&) {
        wrong_data_disk_rejected = true;
    }
    assert(wrong_data_disk_rejected);

    DeuterosAmigaTrackdiskEonCompatibilityService service(disk, data_disk);
    assert(!service.read({0x20934, -0x1c8, 0x20938, 0x205e4,
        0x8002, 0, 0x14000, 0x26cc0, 0x1600}).accepted);
    assert(!service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 1, 0, 0x20736}).accepted);
    assert(!service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 1, 0x20736}).accepted);
    assert(!service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20738}).accepted);
    assert(!service.open_data_device({0x2079c, -0x1bc, 0x206ac,
        "trackdisk.device", 0x2063e, 0, 0, 0x207a4}).accepted);
    assert(!service.open_data_device({0x2079c, -0x1bc, 0x206ac,
        "trackdisk.device", 0x2063e, 1, 1, 0x207a4}).accepted);
    const auto opened = service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736});
    assert(opened.accepted && service.opened());
    const auto data_opened = service.open_data_device({0x2079c, -0x1bc, 0x206ac,
        "trackdisk.device", 0x2063e, 1, 0, 0x207a4});
    assert(data_opened.accepted);
    assert(!service.open_data_device({0x2079c, -0x1bc, 0x206ac,
        "trackdisk.device", 0x2063e, 1, 0, 0x207a4}).accepted);
    assert(!service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736}).accepted);

    DeuterosAmigaTrackdiskEonCompatibilityService title_media_service(disk, data_disk);
    assert(title_media_service.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736}).accepted);
    const auto title_media = title_media_service.read_title_load_media(0x205e4);
    assert(title_media.accepted && title_media.bytes.size() == 0x5800
        && title_media.source_disk_sha256 == disk_hash
        && title_media.first_disk_offset == 0x13400
        && title_media.destination_address == 0x26cc0
        && title_media.request_count == 4
        && !title_media.original_doio_payload_observed
        && std::equal(title_media.bytes.begin(), title_media.bytes.end(),
            disk.bytes(0x13400, 0x5800).begin())
        && title_media_service.completed_read_count() == 4);
    const auto selector_two_word = std::span<const std::uint8_t>(title_media.bytes)
        .subspan(0x1f2, 2);
    const auto other_selector_word = std::span<const std::uint8_t>(title_media.bytes)
        .subspan(0x2880 + 0x1f2, 2);
    assert(std::equal(selector_two_word.begin(), selector_two_word.end(),
            disk.bytes(0x135f2, 2).begin())
        && selector_two_word[0] == 0x13 && selector_two_word[1] == 0x39
        && to_hex(sha256(selector_two_word))
            == "ee082885e341ac6cd28ca56f973baf314a075f1035e23af9c2ed1de155b12b25"
        && 0x1c482U + static_cast<std::int16_t>(0x1339) == 0x1d7bbU);
    assert(std::equal(other_selector_word.begin(), other_selector_word.end(),
            disk.bytes(0x15e72, 2).begin())
        && other_selector_word[0] == 0x13 && other_selector_word[1] == 0x85
        && to_hex(sha256(other_selector_word))
            == "c0a360462766174c6427bf3858f5fd1648b1cc1d67ccd4b691b8d7fa85effce7"
        && 0x1c482U + static_cast<std::int16_t>(0x1385) == 0x1d807U);
    const auto other_selector_buffer_stream = std::span<const std::uint8_t>(title_media.bytes)
        .subspan(0x2880 + 0x1385, 14);
    assert(to_hex(sha256(other_selector_buffer_stream))
            == "1bb8a19fd070dac741690775d84b202d24ab418433b235e2a44d90f97792a869"
        && 0x1385U + 14U <= 0x2880U);
    assert(!title_media_service.read_title_load_media(0x205e4).accepted);

    DeuterosAmigaTrackdiskEonCompatibilityService swap(disk, data_disk);
    assert(!swap.mount_title_data_in_unit_zero_by_signature());
    assert(swap.open_device({0x20732, -0x1bc, 0x206ac,
        "trackdisk.device", 0x205e4, 0, 0, 0x20736}).accepted);
    assert(swap.open_data_device({0x2079c, -0x1bc, 0x206ac,
        "trackdisk.device", 0x2063e, 1, 0, 0x207a4}).accepted);
    assert(!swap.read_title_signature_track(0x2063e).accepted);
    const auto first_track = swap.read_title_signature_track(0x205e4);
    assert(first_track.accepted && to_hex(sha256(first_track.bytes))
        == "9e5a1d4adeef66026f1d299607122502266c463ad2806a7c23c394f2630c64c9");
    assert(!swap.read_title_signature_track(0x205e4).accepted);
    assert(swap.mount_title_data_in_unit_zero_by_signature()
        && swap.title_data_mounted_in_unit_zero());
    assert(!swap.mount_title_data_in_unit_zero_by_signature());
    const auto second_track = swap.read_title_signature_track(0x205e4);
    assert(second_track.accepted && to_hex(sha256(second_track.bytes))
        == "63a0bd22e277824cfc767a73d7f99e9bec5fccf4da12fa2379f2bc83268568c1");
    assert(!swap.read_title_signature_track(0x205e4).accepted
        && !swap.read_title_load_media(0x205e4).accepted);
    assert(!swap.read_title_workspace_track({0x20934, -0x1c8, 0x20938,
        0x205e4, 0x8002, 1, 0xbb000, 0x256c0, 0x1600}).accepted);
    assert(!swap.read_title_workspace_track({0x20934, -0x1c8, 0x20938,
        0x205e4, 0x8002, 0, 0x29400, 0x256c0, 0x1600}).accepted);
    for (std::uint32_t ordinal = 0; ordinal < 35; ++ordinal) {
        const auto offset = ordinal < 24 ? 0xbb000U + ordinal * 0x1600U
            : 0x29400U + (ordinal - 24U) * 0x1600U;
        const auto track = swap.read_title_workspace_track({0x20934, -0x1c8, 0x20938,
            0x205e4, 0x8002, 0, offset, 0x256c0, 0x1600});
        const auto original = data_disk.bytes(offset, 0x1600);
        assert(track.accepted && track.request_ordinal == ordinal
            && std::equal(track.bytes.begin(), track.bytes.end(), original.begin(), original.end()));
    }
    assert(!swap.read_title_workspace_track({0x20934, -0x1c8, 0x20938,
        0x205e4, 0x8002, 0, 0x38600, 0x256c0, 0x1600}).accepted);

    constexpr std::array<std::uint32_t, 4> offsets{
        0x13400, 0x14a00, 0x16000, 0x17600};
    constexpr std::array<std::uint32_t, 4> buffers{
        0x26cc0, 0x282c0, 0x298c0, 0x2aec0};
    assert(!service.read({0x20934, -0x1c8, 0x20938, 0x205e6,
        0x8002, 0, offsets[0], buffers[0], 0x1600}).accepted);
    assert(!service.read({0x20934, -0x1c8, 0x20938, 0x205e4,
        0x8002, 0, offsets[1], buffers[0], 0x1600}).accepted);
    for (std::uint32_t ordinal = 0; ordinal < offsets.size(); ++ordinal) {
        const auto result = service.read({0x20934, -0x1c8, 0x20938, 0x205e4,
            0x8002, 0, offsets[ordinal], buffers[ordinal], 0x1600});
        assert(result.accepted && result.request_ordinal == ordinal
            && result.bytes.size() == 0x1600);
        const auto original = disk.bytes(offsets[ordinal], 0x1600);
        assert(std::equal(result.bytes.begin(), result.bytes.end(), original.begin()));
    }
    assert(!service.read({0x20934, -0x1c8, 0x20938, 0x205e4,
        0x8002, 0, 0x18c00, 0x2c4c0, 0x1600}).accepted);
    assert(service.completed_read_count() == 4);
    assert(to_hex(sha256(disk.bytes(0, AmigaAdf::standard_size))) == before_hash);
    assert(to_hex(sha256(data_disk.bytes(0, AmigaAdf::standard_size)))
        == data_before_hash);
}
