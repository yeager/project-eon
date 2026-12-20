#include "platform/game_data.hpp"

#include "data/release_manifest.hpp"
#include "data/sha256.hpp"
#include "data/zip_archive.hpp"

#include <algorithm>
#include <exception>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <limits>
#include <map>
#include <stdexcept>
#include <system_error>

namespace eon {
namespace {

const ReleaseManifestEntry& require_manifest_identity(const ReleaseArchive& release) {
    const auto manifest = release_manifest();
    const auto found = std::find_if(manifest.begin(), manifest.end(), [&release](const auto& candidate) {
        return candidate.sha256 == release.sha256
            && candidate.game == release.game
            && candidate.platform == release.platform
            && candidate.language == release.language;
    });
    if (found == manifest.end()) {
        throw std::runtime_error("Release metadata is not an exact recognised manifest identity");
    }
    return *found;
}

const DirectMediaSetManifestEntry& require_direct_set_identity(const ReleaseArchive& release) {
    if (!direct_media_set_manifest_is_valid()) {
        throw std::runtime_error("Direct media-set manifest is not internally consistent");
    }
    const auto sets = direct_media_set_manifest();
    const auto found = std::find_if(sets.begin(), sets.end(), [&release](const auto& candidate) {
        return candidate.content_release_sha256 == release.sha256
            && candidate.game == release.game && candidate.platform == release.platform
            && candidate.language == release.language;
    });
    if (found == sets.end()) {
        throw std::runtime_error("Release has no recognised direct-media set identity");
    }
    return *found;
}

const ContainerSetManifestEntry& require_container_set_identity(const ReleaseArchive& release) {
    if (!container_set_manifest_is_valid()) {
        throw std::runtime_error("Container media-set manifest is not internally consistent");
    }
    const auto sets = container_set_manifest();
    const auto found = std::find_if(sets.begin(), sets.end(), [&release](const auto& candidate) {
        return candidate.content_release_sha256 == release.sha256
            && candidate.game == release.game && candidate.platform == release.platform
            && candidate.language == release.language;
    });
    if (found == sets.end()) throw std::runtime_error("Release has no recognised container-media set identity");
    return *found;
}

std::vector<std::uint8_t> read_exact_regular_file(const std::filesystem::path& path,
                                                   const std::uint64_t expected_size) {
    if (expected_size > std::numeric_limits<std::size_t>::max()
        || expected_size > static_cast<std::uintmax_t>(std::numeric_limits<std::streamsize>::max())) {
        throw std::runtime_error("Direct media member exceeds supported read size");
    }
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status)
        || std::filesystem::file_size(path, error) != expected_size || error) {
        throw std::runtime_error("Direct media member is not the declared regular file");
    }
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Unable to open direct media member");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(expected_size));
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size())
        || stream.peek() != std::char_traits<char>::eof() || stream.bad() || !stream.eof()) {
        throw std::runtime_error("Direct media member changed while being read");
    }
    return bytes;
}

struct VerifiedDirectSet {
    std::vector<ArchiveAsset> inventory;
};

VerifiedDirectSet verify_direct_set(const std::filesystem::path& root,
                                    const DirectMediaSetManifestEntry& set) {
    std::error_code error;
    const auto root_status = std::filesystem::symlink_status(root, error);
    if (error || std::filesystem::is_symlink(root_status) || !std::filesystem::is_directory(root_status)) {
        throw std::runtime_error("Direct media root is not a regular directory");
    }
    VerifiedDirectSet verified;
    std::string canonical;
    for (const auto& member : set.members) {
        // The declarative manifest permits bare, direct-child DOS names only.
        const std::filesystem::path name(member.name);
        if (name.empty() || name.has_parent_path() || name.filename() != name) {
            throw std::runtime_error("Unsafe direct-media manifest member name");
        }
        const auto path = root / name;
        auto bytes = read_exact_regular_file(path, member.size);
        const auto digest = to_hex(sha256(bytes));
        if (digest != member.sha256) throw std::runtime_error("Direct media member hash mismatch");
        canonical += std::string(member.name) + "\t" + std::to_string(member.size) + "\t" + digest + "\n";
        verified.inventory.push_back({std::string(member.name), member.size, digest,
            classify_asset(member.name, bytes)});
    }
    const auto canonical_bytes = std::span(reinterpret_cast<const std::uint8_t*>(canonical.data()), canonical.size());
    if (to_hex(sha256(canonical_bytes)) != set.set_sha256) {
        throw std::runtime_error("Direct media set identity mismatch");
    }
    return verified;
}

struct VerifiedContainerSet {
    std::vector<std::filesystem::path> paths;
    std::vector<ZipArchive> archives;
    std::vector<ArchiveAsset> inventory;
};

VerifiedContainerSet verify_container_set(const std::vector<std::filesystem::path>& candidates,
    const ContainerSetManifestEntry& set,
    const std::map<std::filesystem::path, std::string>* fingerprints = nullptr) {
    VerifiedContainerSet verified;
    std::string canonical;
    for (const auto& member : set.members) {
        std::vector<std::filesystem::path> matches;
        if (fingerprints) {
            for (const auto& [candidate, digest] : *fingerprints)
                if (digest == member.outer_sha256) matches.push_back(candidate);
        } else for (const auto& candidate : candidates) {
            std::error_code error;
            const auto status = std::filesystem::symlink_status(candidate, error);
            if (error || std::filesystem::is_symlink(status) || !std::filesystem::is_regular_file(status)
                || std::filesystem::file_size(candidate, error) != member.outer_size || error) continue;
            // A candidate may disappear or become unreadable after discovery.
            // It must not invalidate an otherwise complete set in the same
            // collection. The later candidate pass accounts for unreadable
            // files independently.
            try {
                if (to_hex(sha256_file(candidate)) == member.outer_sha256) matches.push_back(candidate);
            } catch (const std::exception&) {
                continue;
            }
        }
        // One exact physical container is required for each declared disk.
        // A second matching copy is evidence, not an arbitrary tiebreaker.
        if (matches.size() != 1) throw std::runtime_error("Container media-set member is missing or ambiguous");
        auto archive = ZipArchive::open_verified(matches.front(), member.outer_sha256);
        const auto leaf = archive.extract_asset_by_sha256(member.leaf_sha256);
        if (!leaf || leaf->size() != member.leaf_size) {
            throw std::runtime_error("Container media-set leaf is absent or changed");
        }
        canonical += std::string(member.outer_sha256) + "\t" + std::to_string(member.outer_size) + "\t"
            + std::string(member.leaf_sha256) + "\t" + std::to_string(member.leaf_size) + "\n";
        for (const auto& entry : archive.entries()) {
            if (entry.directory) continue;
            auto bytes = archive.extract(entry);
            verified.inventory.push_back({entry.name, bytes.size(), to_hex(sha256(bytes)),
                classify_asset(entry.name, bytes)});
        }
        verified.paths.push_back(matches.front());
        verified.archives.push_back(std::move(archive));
    }
    const auto bytes = std::span(reinterpret_cast<const std::uint8_t*>(canonical.data()), canonical.size());
    if (to_hex(sha256(bytes)) != set.set_sha256) throw std::runtime_error("Container media-set identity mismatch");
    return verified;
}

bool is_bound_direct_path(const std::vector<std::filesystem::path>& paths,
                          const std::filesystem::path& candidate) {
    return std::find(paths.begin(), paths.end(), candidate) != paths.end();
}

bool is_bound_container_path(const std::vector<std::filesystem::path>& paths,
                             const std::filesystem::path& candidate) {
    return std::find(paths.begin(), paths.end(), candidate) != paths.end();
}

bool has_manifest_leaf_size(const std::uintmax_t size) {
    return std::any_of(parser_profile_manifest().begin(), parser_profile_manifest().end(),
        [size](const auto& profile) { return profile.leaf_size == size; });
}

bool is_manifest_leaf(const std::string_view sha256, const std::uintmax_t size) {
    return std::any_of(parser_profile_manifest().begin(), parser_profile_manifest().end(),
        [sha256, size](const auto& profile) {
            return profile.leaf_size == size && profile.leaf_sha256 == sha256;
        });
}

} // namespace

OriginalDataSourceKind classify_original_data_source(const std::filesystem::path& path) {
    std::error_code error;
    const auto status = std::filesystem::symlink_status(path, error);
    if (error || status.type() == std::filesystem::file_type::not_found) {
        return OriginalDataSourceKind::missing;
    }
    if (std::filesystem::is_symlink(status)) return OriginalDataSourceKind::unsupported;
    if (std::filesystem::is_directory(status)) return OriginalDataSourceKind::directory;
    if (std::filesystem::is_regular_file(status)) return OriginalDataSourceKind::archive;
    return OriginalDataSourceKind::unsupported;
}

bool is_original_data_source(const OriginalDataSourceKind kind) {
    return kind == OriginalDataSourceKind::directory || kind == OriginalDataSourceKind::archive;
}

std::string_view name(const OriginalDataSourceKind kind) {
    switch (kind) {
    case OriginalDataSourceKind::missing: return "missing";
    case OriginalDataSourceKind::directory: return "directory";
    case OriginalDataSourceKind::archive: return "archive";
    case OriginalDataSourceKind::unsupported: return "unsupported";
    }
    return "unsupported";
}

std::vector<ReleaseArchive> find_release_archives(const std::filesystem::path& directory) {
    ReleaseScanner scanner(directory);
    while (!scanner.advance(64)) {
    }
    return scanner.releases();
}

bool is_recognised_release_identity(const ReleaseArchive& release) {
    try {
        static_cast<void>(require_manifest_identity(release));
        if (release.layout == ReleaseMediaLayout::verified_directory) {
            static_cast<void>(require_direct_set_identity(release));
        } else if (release.layout == ReleaseMediaLayout::verified_container_set) {
            static_cast<void>(require_container_set_identity(release));
        }
        return true;
    } catch (...) {
        return false;
    }
}

std::optional<std::string> direct_media_set_sha256(const ReleaseArchive& release) {
    if (release.layout != ReleaseMediaLayout::verified_directory) return std::nullopt;
    try {
        return std::string(require_direct_set_identity(release).set_sha256);
    } catch (...) {
        return std::nullopt;
    }
}

void verify_release_archive(const ReleaseArchive& release) {
    static_cast<void>(VerifiedReleaseMedia::open(release));
}

VerifiedReleaseMedia VerifiedReleaseMedia::open(const ReleaseArchive& release) {
    static_cast<void>(require_manifest_identity(release));
    if (release.layout == ReleaseMediaLayout::zip_archive) {
        return VerifiedReleaseMedia(release, ZipArchive::open_verified(release.path, release.sha256));
    }
    if (release.layout == ReleaseMediaLayout::verified_container_set) {
        const auto& set = require_container_set_identity(release);
        if (release.containers.size() != set.members.size()) {
            throw std::runtime_error("Container media-set release has incomplete path binding");
        }
        auto verified = verify_container_set(release.containers, set);
        if (verified.paths != release.containers) {
            throw std::runtime_error("Container media-set release has reordered path binding");
        }
        return VerifiedReleaseMedia(release, std::move(verified.archives), std::move(verified.inventory));
    }
    const auto& set = require_direct_set_identity(release);
    auto verified = verify_direct_set(release.path, set);
    std::map<std::string, VerifiedReleaseMedia::DirectAssetReference> references;
    for (const auto& member : set.members) {
        if (!references.emplace(std::string(member.sha256),
                VerifiedReleaseMedia::DirectAssetReference{release.path / std::string(member.name), member.size})
                .second) {
            throw std::runtime_error("Ambiguous direct media asset hash");
        }
    }
    return VerifiedReleaseMedia(release, std::move(verified.inventory), std::move(references));
}

std::optional<std::vector<std::uint8_t>> VerifiedReleaseMedia::extract(
    const std::string_view expected_asset_sha256) const {
    const auto leaf = borrow(expected_asset_sha256);
    if (!leaf) return std::nullopt;
    // Compatibility for readers that intentionally take ownership (for
    // example fragmented filesystem materialisation). New span-aware paths
    // should use borrow() so they do not duplicate this original leaf.
    return std::vector<std::uint8_t>(leaf->begin(), leaf->end());
}

std::optional<std::span<const std::uint8_t>> VerifiedReleaseMedia::borrow(
    const std::string_view expected_asset_sha256) const {
    const auto cached = borrowed_assets_.find(std::string(expected_asset_sha256));
    // An archive is held by this admission's verified in-memory container.
    // Direct media remains a host file, so rehash it before returning even an
    // already-borrowed backing view. This closes a later file replacement
    // from being hidden by the session cache while preserving existing spans'
    // lifetime for callers that already parsed an admitted leaf.
    if (cached != borrowed_assets_.end() && !archives_.empty()) {
        return std::span<const std::uint8_t>(cached->second);
    }
    std::vector<std::uint8_t> bytes;
    if (!archives_.empty()) {
        for (const auto& archive : archives_) {
            const auto extracted = archive.extract_asset_by_sha256(expected_asset_sha256);
            if (!extracted) continue;
            if (!bytes.empty()) throw std::runtime_error("Ambiguous container media asset hash");
            bytes = std::move(*extracted);
        }
        if (bytes.empty()) return std::nullopt;
    } else {
        const auto found = direct_assets_.find(std::string(expected_asset_sha256));
        if (found == direct_assets_.end()) return std::nullopt;
        bytes = read_exact_regular_file(found->second.path, found->second.size);
    }
    // `open()` verified the complete set; the second hash closes the interval
    // between that set admission and this individual parser read. The
    // session retains only this immutable, hash-addressed leaf backing.
    if (to_hex(sha256(bytes)) != expected_asset_sha256) return std::nullopt;
    if (cached != borrowed_assets_.end()) {
        return std::span<const std::uint8_t>(cached->second);
    }
    const auto [inserted, added] = borrowed_assets_.emplace(
        std::string(expected_asset_sha256), std::move(bytes));
    if (!added) return std::nullopt;
    return std::span<const std::uint8_t>(inserted->second);
}

bool verified_release_media_has_declared_profile_ranges(const VerifiedReleaseMedia& media) {
    // Avoid reopening/decompressing the same declared leaf for profiles that
    // identify different spans within it. Borrowed views stay internal to
    // this release-bound media session and expose no paths or mutable bytes.
    std::vector<std::pair<std::string_view, std::size_t>> verified_leaves;
    bool found_profile = false;
    for (const auto& profile : parser_profile_manifest()) {
        if (profile.release_sha256 != media.release().sha256) continue;
        found_profile = true;
        const auto already_verified = std::find_if(verified_leaves.begin(), verified_leaves.end(),
            [&profile](const auto& candidate) { return candidate.first == profile.leaf_sha256; });
        std::size_t leaf_size = 0;
        if (already_verified == verified_leaves.end()) {
            const auto leaf = media.borrow(profile.leaf_sha256);
            if (!leaf || leaf->size() != profile.leaf_size) return false;
            leaf_size = leaf->size();
            verified_leaves.emplace_back(profile.leaf_sha256, leaf_size);
        } else {
            leaf_size = already_verified->second;
        }
        // The complete original leaf is hash-verified by `extract`; profile
        // offsets/lengths are compiled preservation declarations and must
        // still be bounded before any adapter starts to use them.
        if (leaf_size != profile.leaf_size || profile.offset > leaf_size
            || profile.length > leaf_size - profile.offset) return false;
    }
    return found_profile;
}

std::vector<ArchiveAsset> VerifiedReleaseMedia::inventory() const {
    if (release_.layout != ReleaseMediaLayout::zip_archive) return direct_inventory_;
    if (archives_.size() != 1U) throw std::runtime_error("Verified ZIP media has no unique archive");
    // Do not reopen release_.path here: the inventory must describe exactly
    // the same byte stream whose outer hash was checked at admission.
    return archives_.front().inventory(archive_inventory_prefix_);
}

std::vector<ArchiveAsset> inventory_verified_release(const ReleaseArchive& release) {
    return VerifiedReleaseMedia::open(release).inventory();
}

std::optional<std::vector<std::uint8_t>> extract_verified_release_asset(
    const ReleaseArchive& release, std::string_view expected_asset_sha256) {
    return VerifiedReleaseMedia::open(release).extract(expected_asset_sha256);
}

ReleaseScanner::ReleaseScanner(const std::filesystem::path& directory) {
    report_.source_kind = classify_original_data_source(directory);
    switch (report_.source_kind) {
    case OriginalDataSourceKind::archive:
        candidates_.push_back(directory);
        return;
        return;
    case OriginalDataSourceKind::directory:
        directories_.push_back(directory);
        return;
    case OriginalDataSourceKind::missing:
        // A missing default data directory is an empty, completed scan. The
        // lookup itself never creates it.
        candidate_inventory_complete_ = true;
        inventory_phase_ = InventoryPhase::complete;
        return;
    case OriginalDataSourceKind::unsupported:
        // Do not traverse devices, FIFOs, sockets, or symlinks. They cannot
        // provide an exact user-selected original-media identity.
        candidate_inventory_complete_ = true;
        inventory_phase_ = InventoryPhase::complete;
        return;
    }
}

ReleaseScanSnapshot ReleaseScanner::snapshot() const {
    return {report_.source_kind, discovering(), done(), candidate_count(), scanned_count(),
        releases_.size(), unbound_direct_media_.size(), report_};
}

void ReleaseScanner::advance_set_inventory(std::size_t& remaining) {
    if (remaining == 0) return;
    if (!candidates_sorted_) {
        std::sort(candidates_.begin(), candidates_.end());
        candidates_sorted_ = true;
    }
    const auto direct_sets = direct_media_set_manifest();
    const auto container_sets = container_set_manifest();
    while (remaining && inventory_phase_ != InventoryPhase::complete) {
        if (inventory_phase_ == InventoryPhase::directories) {
            if (set_directory_index_ == directories_.size() || direct_sets.empty()) {
                inventory_phase_ = InventoryPhase::fingerprints;
                set_index_ = 0;
                continue;
            }
            const auto& directory = directories_[set_directory_index_];
            const auto& set = direct_sets[set_index_++];
            if (set_index_ == direct_sets.size()) { ++set_directory_index_; set_index_ = 0; }
            --remaining;
            try {
                static_cast<void>(verify_direct_set(directory, set));
                ++report_.verified_direct_set_occurrences;
                const auto existing = std::find_if(releases_.begin(), releases_.end(), [&set](const auto& release) {
                    return release.sha256 == set.content_release_sha256;
                });
                if (existing == releases_.end()) {
                    releases_.push_back({set.game, set.platform, std::string(set.language),
                        std::string(set.content_release_sha256), directory,
                        ReleaseMediaLayout::verified_directory, {}});
                    for (const auto& member : set.members) {
                        bound_direct_media_paths_.push_back(directory / std::string(member.name));
                    }
                } else {
                    ++report_.duplicate_direct_set_occurrences;
                }
            } catch (const std::exception&) {
                // An incomplete or changed directory remains ordinary direct
                // evidence only; its individual leaves are handled below.
            }
            continue;
        }
        if (inventory_phase_ == InventoryPhase::fingerprints) {
            if (fingerprint_index_ == candidates_.size()) {
                inventory_phase_ = InventoryPhase::containers;
                continue;
            }
            const auto& candidate = candidates_[fingerprint_index_++];
            --remaining;
            std::error_code error;
            const auto size = std::filesystem::file_size(candidate, error);
            if (error || std::none_of(container_sets.begin(), container_sets.end(), [size](const auto& set) {
                return std::any_of(set.members.begin(), set.members.end(),
                    [size](const auto& member) { return member.outer_size == size; });
            })) continue;
            if (classify_original_data_source(candidate) != OriginalDataSourceKind::archive) continue;
            try {
                const auto digest = to_hex(sha256_file(candidate));
                if (std::any_of(container_sets.begin(), container_sets.end(), [&digest](const auto& set) {
                    return std::any_of(set.members.begin(), set.members.end(),
                        [&digest](const auto& member) { return member.outer_sha256 == digest; });
                })) container_fingerprints_.emplace(candidate, digest);
            }
            catch (const std::exception&) {}
            continue;
        }
        if (set_index_ == container_sets.size()) {
            report_.candidates = candidates_.size();
            candidate_inventory_complete_ = true;
            inventory_phase_ = InventoryPhase::complete;
            break;
        }
        const auto& set = container_sets[set_index_++];
        --remaining;
        try {
            auto verified = verify_container_set(candidates_, set, &container_fingerprints_);
            ++report_.verified_container_set_occurrences;
            const auto existing = std::find_if(releases_.begin(), releases_.end(), [&set](const auto& release) {
                return release.sha256 == set.content_release_sha256;
            });
            bound_container_media_paths_.insert(bound_container_media_paths_.end(),
                verified.paths.begin(), verified.paths.end());
            if (existing == releases_.end()) {
                releases_.push_back({set.game, set.platform, std::string(set.language),
                    std::string(set.content_release_sha256), {},
                    ReleaseMediaLayout::verified_container_set, std::move(verified.paths)});
            }
        } catch (const std::exception&) {
            // Partial, repacked, or ambiguous disk collections remain
            // unbound preservation evidence and cannot create a launch card.
        }
    }
}

bool ReleaseScanner::advance(std::size_t max_files) {
    std::size_t remaining = max_files;
    while (remaining != 0 && !candidate_inventory_complete_) {
        if (active_directory_ == std::filesystem::directory_iterator{}) {
            if (next_directory_ == directories_.size()) {
                break;
            }
            std::error_code error;
            active_directory_ = std::filesystem::directory_iterator(
                directories_[next_directory_++],
                std::filesystem::directory_options::skip_permission_denied, error);
            if (error) {
                // Directory traversal has no candidate to account for. This
                // matches the previous recursive scanner: unreadable files,
                // not inaccessible directories, are part of the aggregate
                // candidate accounting contract.
                active_directory_ = {};
                --remaining;
                continue;
            }
            if (active_directory_ == std::filesystem::directory_iterator{}) {
                // Empty directories are work too. Otherwise a single advance
                // can open an unbounded number of previously discovered empty
                // directories without returning to the launcher.
                --remaining;
                continue;
            }
        }

        const auto entry = *active_directory_;
        std::error_code increment_error;
        active_directory_.increment(increment_error);
        if (increment_error) {
            active_directory_ = {};
        }
        --remaining;

        std::error_code type_error;
        const auto type = entry.symlink_status(type_error);
        if (type_error) continue;
        if (std::filesystem::is_symlink(type)) {
            ++report_.symlink_rejected_entries;
            continue;
        }
        if (std::filesystem::is_directory(type)) {
            directories_.push_back(entry.path());
            continue;
        }
        if (std::filesystem::is_regular_file(type)) candidates_.push_back(entry.path());
    }

    if (next_directory_ == directories_.size() && active_directory_ == std::filesystem::directory_iterator{}
        && !candidate_inventory_complete_) {
        advance_set_inventory(remaining);
    }

    while (remaining != 0 && candidate_inventory_complete_ && next_candidate_ < candidates_.size()) {
        const auto& candidate = candidates_[next_candidate_++];
        --remaining;
        try {
            if (classify_original_data_source(candidate) != OriginalDataSourceKind::archive) {
                ++report_.unreadable_candidates;
                continue;
            }
            const auto size = std::filesystem::file_size(candidate);
            // Full split sets were verified before this incremental archive
            // pass. They are a recognised original-media layout, not loose
            // archives whose size should be reported as rejected.
            if (is_bound_container_path(bound_container_media_paths_, candidate)) {
                ++report_.bound_container_candidates;
                continue;
            }
            const auto manifest = release_manifest();
            const bool outer_size_matches = std::any_of(manifest.begin(), manifest.end(),
                [size](const auto& known) { return known.size == size; });
            const bool direct_size_matches = has_manifest_leaf_size(size);
            if (!outer_size_matches && !direct_size_matches) {
                ++report_.size_rejected_candidates;
                continue;
            }
            ++report_.size_admitted_candidates;
            if (outer_size_matches) ++report_.size_candidates;
            if (direct_size_matches) ++report_.direct_media_size_candidates;
            const auto fingerprint = to_hex(sha256_file(candidate));
            ++report_.hashed_candidates;
            if (direct_size_matches) ++report_.direct_media_hashed_candidates;
            const auto found = std::find_if(manifest.begin(), manifest.end(),
                [&fingerprint](const auto& known) { return fingerprint == known.sha256; });
            if (found != manifest.end()) {
                ++report_.verified_occurrences;
                const auto existing = std::find_if(releases_.begin(), releases_.end(),
                    [&fingerprint](const auto& release) { return release.sha256 == fingerprint; });
                if (existing == releases_.end()) {
                    releases_.push_back({found->game, found->platform, std::string(found->language),
                        fingerprint, candidate, ReleaseMediaLayout::zip_archive, {}});
                } else {
                    // Candidates are lexically sorted before scanning. Keep
                    // the first path as a deterministic in-place read target
                    // and record every additional copy/link as evidence only.
                    ++report_.duplicate_occurrences;
                }
            } else if (is_manifest_leaf(fingerprint, size)
                       && !is_bound_direct_path(bound_direct_media_paths_, candidate)) {
                ++report_.verified_direct_media_occurrences;
                const auto existing = std::find_if(unbound_direct_media_.begin(),
                    unbound_direct_media_.end(), [&fingerprint](const auto& media) {
                        return media.sha256 == fingerprint;
                    });
                if (existing == unbound_direct_media_.end()) {
                    unbound_direct_media_.push_back({fingerprint,
                        static_cast<std::uint64_t>(size), candidate});
                } else {
                    ++report_.duplicate_direct_media_occurrences;
                }
            } else {
                // The complete outer archive was read but does not have a
                // recognised identity. Keep this aggregate evidence so an
                // alternate/cracked/repacked release cannot disappear into
                // the generic candidate total.
                ++report_.hash_rejected_candidates;
            }
        } catch (const std::exception&) {
            // A file may disappear during a scan. It is simply not a verified
            // release; no filename fallback is allowed.
            ++report_.unreadable_candidates;
        }
    }
    if (!done()) return false;
    std::sort(releases_.begin(), releases_.end(), [](const auto& left, const auto& right) {
        return left.sha256 < right.sha256;
    });
    std::sort(unbound_direct_media_.begin(), unbound_direct_media_.end(),
        [](const auto& left, const auto& right) { return left.sha256 < right.sha256; });
    return true;
}

std::string name(Game game) {
    return game == Game::millennium ? "Millennium 2.2" : "Deuteros";
}

std::string name(Platform platform) {
    switch (platform) {
    case Platform::dos: return "DOS";
    case Platform::amiga: return "Amiga";
    case Platform::atari_st: return "Atari ST";
    }
    return "Unknown";
}

} // namespace eon
