#include "engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_graphics_eon_compatibility_service.hpp"
#include "engine/deuteros_amiga_title_special_hit.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace eon {
namespace {

constexpr std::uint32_t stage_base = 0x13000;
constexpr std::uint32_t stage_size = 0x6ca00;
constexpr std::uint32_t x_address = 0x1ffc8;
constexpr std::uint32_t y_address = 0x1ffce;
constexpr std::uint32_t selector_identity_address = 0x22292;
constexpr std::uint32_t selector_index_address = 0x2229e;
constexpr std::uint32_t slot_address = 0x222a0;
constexpr std::uint32_t action_caller_address = 0x22354;
constexpr std::uint32_t action_caller_prefix_size = 58;
constexpr std::uint32_t action_service_address = 0x3f780;
constexpr std::uint32_t descriptor_routine_address = 0x3fbf8;
constexpr std::uint32_t descriptor_routine_size = 184;
constexpr std::uint32_t post_descriptor_address = 0x2021e;
constexpr std::uint32_t post_descriptor_size = 66;
constexpr std::uint32_t descriptor_table_address = 0x3f7fa;
constexpr std::uint32_t descriptor_row_stride = 14;
constexpr std::uint32_t descriptor_flags_address = 0x3f7be;
constexpr std::uint32_t descriptor_flag_gate_address = 0x3f752;
constexpr std::uint32_t descriptor_row_destination_one = 0x3f7de;
constexpr std::uint32_t descriptor_row_destination_two = 0x3f7ec;
constexpr std::uint32_t descriptor_enabled_gate_address = 0x1c396;
constexpr std::uint32_t sprite_change_gate_address = 0x1ffd8;
constexpr std::uint32_t selection_transition_flag_address = 0x1ffd9;

std::optional<std::uint16_t> read_word(const NativeRuntimeMemory& memory,
    const std::uint32_t address) {
    const auto bytes = memory.read_linear_range(address, 2);
    if (!bytes) return std::nullopt;
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>((*bytes)[0]) << 8U) | (*bytes)[1]);
}

std::optional<std::uint32_t> read_long(const NativeRuntimeMemory& memory,
    const std::uint32_t address) {
    const auto bytes = memory.read_linear_range(address, 4);
    if (!bytes) return std::nullopt;
    return (static_cast<std::uint32_t>((*bytes)[0]) << 24U)
        | (static_cast<std::uint32_t>((*bytes)[1]) << 16U)
        | (static_cast<std::uint32_t>((*bytes)[2]) << 8U)
        | (*bytes)[3];
}

std::optional<std::uint32_t> read_selector_identity(const NativeRuntimeMemory& memory) {
    return read_long(memory, selector_identity_address);
}

bool stage_span_matches(const std::span<const std::uint8_t> stage,
    const std::uint32_t address, const std::size_t length,
    const std::string_view expected_hash) {
    if (address < stage_base || address - stage_base > stage.size()
        || length > stage.size() - (address - stage_base)) return false;
    return to_hex(sha256(stage.subspan(address - stage_base, length))) == expected_hash;
}

std::span<const std::uint8_t> stage_span(const std::span<const std::uint8_t> stage,
    const std::uint32_t address, const std::size_t length) {
    return stage.subspan(address - stage_base, length);
}

bool stage_memory_matches(const std::span<const std::uint8_t> stage,
    const std::uint32_t address, const std::size_t length,
    const NativeRuntimeMemory& memory) {
    if (address < stage_base || address - stage_base > stage.size()
        || length > stage.size() - (address - stage_base)) return false;
    const auto active = memory.read_linear_range(address, length);
    if (!active) return false;
    const auto source = stage.subspan(address - stage_base, length);
    return std::equal(source.begin(), source.end(), active->begin(), active->end());
}

std::uint16_t decode_word(const std::span<const std::uint8_t> bytes) {
    return static_cast<std::uint16_t>(
        (static_cast<std::uint16_t>(bytes[0]) << 8U) | bytes[1]);
}

} // namespace

DeuterosAmigaTitleHitSelectionEonCompatibilityService::
DeuterosAmigaTitleHitSelectionEonCompatibilityService(
    const std::uint64_t generation) : generation_(generation) {
    if (generation == 0)
        throw std::invalid_argument("Deuteros title hit selection requires a nonzero generation");
}

DeuterosAmigaTitleHitSelectionResult
DeuterosAmigaTitleHitSelectionEonCompatibilityService::advance(
    const std::uint64_t sequence, const std::uint32_t current_instruction_address,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    const std::span<const std::uint8_t> original_stage_bytes,
    const std::uint32_t stage_destination, NativeRuntimeMemory& memory) {
    const auto reject = [](std::string message) {
        return DeuterosAmigaTitleHitSelectionResult{false, std::move(message), std::nullopt};
    };
    if (sequence == 0 || sequence != last_sequence_ + 1U
        || current_instruction_address != profile.coordinate_selector_address
        || current_instruction_address != 0x223f0
        || stage_destination != stage_base || original_stage_bytes.size() != stage_size
        || to_hex(sha256(original_stage_bytes)) != title_stage_sha256
        || profile.coordinate_selector_size != 0x370
        || profile.coordinate_selector_sha256 != selector_sha256
        || profile.upper_hit_map_address != 0x214d8
        || profile.upper_hit_map_records_address != 0x214de
        || profile.upper_hit_map_record_pointer != 0x1301a
        || profile.lower_hit_map_address != 0x214fe
        || profile.upper_hit_map_sha256 != "cf578644be98bd6cbbd3e3f3da8053d393b7d3cd111fb9ff02a320aa10821c78"
        || profile.lower_hit_map_sha256 != "4663b8959a0bc6828d5b907f2341f98cc779305068704d43a398ae0436af3562"
        || !stage_span_matches(original_stage_bytes, 0x13008, 2,
            "0c85b39d1274655a177d66ec7ccffed81b45d06c4105d61207f36ff51c542499")
        || !stage_span_matches(original_stage_bytes, 0x1301a, 4,
            "898284d1b15470f6b4616efaac9800a6f98867cddb73ae881f2a913acdc030d9")
        || !stage_span_matches(original_stage_bytes, 0x222ae, 4,
            "a768587f8095b5b3a8de1a274bf6942d5a78f39ef82db5d77737a8a22bf9f70a")
        || !stage_span_matches(original_stage_bytes, 0x2151a, 4,
            "fd3f637ce8b32f1cfb140b4dc6759816f307a3a42b20455ba4840b2690033088")
        || !stage_span_matches(original_stage_bytes, 0x13020, 4,
            "a111fad0ddb5dfc6c39f558b5fc3bf875cf22e5e0f43a00b1678ca72fd19397b")
        || !stage_span_matches(original_stage_bytes, 0x1301e, 2,
            "5e5c0068d905404b460383a94fd59017c4628df6432916ffcf3be3ada4be7f5d")) {
        return reject("Unsupported or detached Deuteros title hit-selection route");
    }

    const auto selector_code = stage_span(original_stage_bytes, 0x223f0, 0x370);
    const auto upper_map = stage_span(original_stage_bytes, 0x214d8, 38);
    const auto lower_map = stage_span(original_stage_bytes, 0x214fe, 28);
    if (to_hex(sha256(selector_code)) != selector_sha256
        || to_hex(sha256(upper_map)) != profile.upper_hit_map_sha256
        || to_hex(sha256(lower_map)) != profile.lower_hit_map_sha256
        || decode_word(upper_map.first(2)) != 8
        || ((static_cast<std::uint32_t>(upper_map[2]) << 24U)
            | (static_cast<std::uint32_t>(upper_map[3]) << 16U)
            | (static_cast<std::uint32_t>(upper_map[4]) << 8U)
            | upper_map[5]) != 0x1301aU) {
        return reject("Deuteros title hit-map source bytes changed");
    }

    const auto x = read_word(memory, x_address);
    const auto y = read_word(memory, y_address);
    const auto previous_identity = read_selector_identity(memory);
    if (!x || !y || !previous_identity)
        return reject("Deuteros title hit-selection coordinates or identity are not owned");
    // The SDL viewport admits only the original 320x200 coordinate range.
    // Values outside that range cannot be interpreted as a title hit test.
    if (*x >= 320U || *y >= 200U)
        return reject("Deuteros title hit-selection coordinates are outside the game viewport");
    std::optional<std::uint16_t> null_descriptor_mode;
    if (*x >= 0x61U) {
        if (!stage_span_matches(original_stage_bytes, 0x22584, 74,
            "ff6cd388a467271f0d53930664a58620584faa156386fc947d5d6bb76418cfc9"))
            return reject("Deuteros special title rectangle source changed");
        const auto hit = deuteros_amiga_title_special_hit(*x, *y, *previous_identity);
        if (hit.next_pc == 0x225ce) {
            const auto pointer = read_long(memory, 0x222b2);
            const auto mode = read_word(memory, 0x3f77e);
            // Earth City slot 2 redirects through $222b6 at $2263a.
            // The secondary table's slot 3 selects the $f4/$56 action.
            if (pointer == std::optional<std::uint32_t>{0x216ec} && mode
                && read_long(memory, 0x222b6) == std::optional<std::uint32_t>{0x21850}
                && *x >= 160 && *x < 208 && *y >= 20 && *y < 32
                && stage_span_matches(original_stage_bytes, 0x216ec, 38,
                    "61e2add25a54dff564a6ab8d8154ee55afca153f8ea16995f3132e408cbf7476")
                && stage_memory_matches(original_stage_bytes, 0x216ec, 38, memory)
                && stage_span_matches(original_stage_bytes, 0x21850, 74,
                    "ac1edece119b2559f08dbfa6d9183a6cbb3105d7f7f1395929c68ccf26da5e5e")
                && stage_memory_matches(original_stage_bytes, 0x21850, 74, memory)
                && stage_span_matches(original_stage_bytes, 0x21408, 4,
                    "58b1c52534e68d00d89a8b36363d6ae00cee84cfb26223aad0a7d5fad3a1058f")
                && stage_memory_matches(original_stage_bytes, 0x21408, 4, memory)) {
                DeuterosAmigaTitleHitSelectionOutcome outcome;
                outcome.sequence = sequence;
                outcome.branch = DeuterosAmigaTitleHitMapBranch::lower;
                outcome.mouse_x = *x; outcome.mouse_y = *y;
                outcome.previous_selector_identity = *previous_identity;
                outcome.map_slot = 3; outcome.map_slot_valid = true;
                outcome.selector_index = 0x56; outcome.selector_identity = 0xf4;
                outcome.dispatch_target = 0x332f4;
                outcome.selector_changed = *previous_identity != 0xf4;
                outcome.cursor_mode_write_instruction_address = 0x225d4;
                outcome.map_slot_write_instruction_address = 0x22624;
                outcome.selector_index_write_instruction_address = 0x2264c;
                if (outcome.selector_changed) outcome.selector_identity_write_instruction_address = 0x2265e;
                outcome.stop_before_address = outcome.selector_changed ? 0x22484 : 0x2265c;
                NativeRuntimeEffectBatch effects{"deuteros-earth-secondary-hit-"
                    + std::to_string(generation_) + "-" + std::to_string(sequence), true, {}};
                const auto add = [&effects](std::uint32_t address, MemoryTransferElementWidth width,
                                          std::uint32_t value) {
                    effects.effects.push_back({effects.effects.size() + 1U,
                        {NativeRuntimeAddressSpace::linear, std::nullopt, address}, width,
                        NativeRuntimeByteOrder::big_endian, value});
                };
                using W = MemoryTransferElementWidth;
                add(0x20a13, W::byte, 0); add(0x3f77c, W::word, *mode);
                add(0x222a0, W::word, 3); add(0x2229e, W::word, 0x56);
                if (outcome.selector_changed) add(0x22292, W::longword, 0xf4);
                const auto applied = memory.apply(effects);
                if (!applied.accepted) return reject(applied.error);
                last_sequence_ = sequence; last_selection_outcome_ = outcome;
                return {true, {}, outcome};
            }
            if (!pointer || *pointer != 0 || !mode)
                return reject("Deuteros title descriptor pointer is nonzero or mode is unowned");
            null_descriptor_mode = mode;
        } else {
        DeuterosAmigaTitleHitSelectionOutcome outcome;
        outcome.sequence = sequence;
        outcome.branch = DeuterosAmigaTitleHitMapBranch::lower;
        outcome.mouse_x = *x;
        outcome.mouse_y = *y;
        outcome.previous_selector_identity = *previous_identity;
        outcome.selector_index = hit.selector_index;
        outcome.selector_identity = hit.selector_identity;
        outcome.selector_changed = hit.changed;
        outcome.cursor_mode_write_instruction_address = 0x2258c;
        outcome.selector_index_write_instruction_address = 0x225ac;
        if (hit.changed) outcome.selector_identity_write_instruction_address = 0x225c4;
        outcome.stop_before_address = hit.next_pc;
        NativeRuntimeEffectBatch effects{
            "deuteros-amiga-special-title-hit-" + std::to_string(generation_)
                + "-" + std::to_string(sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, 1},
            {3, {NativeRuntimeAddressSpace::linear, std::nullopt, selector_index_address},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian, hit.selector_index},
        }};
        if (hit.changed) effects.effects.push_back({4,
            {NativeRuntimeAddressSpace::linear, std::nullopt, selector_identity_address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            hit.selector_identity});
        const auto applied = memory.apply(effects);
        if (!applied.accepted) return reject(applied.error);
        last_sequence_ = sequence;
        last_selection_outcome_ = outcome;
        return {true, {}, outcome};
        }
    }

    DeuterosAmigaTitleHitSelectionOutcome outcome;
    outcome.sequence = sequence;
    outcome.mouse_x = *x;
    outcome.mouse_y = *y;
    outcome.previous_selector_identity = *previous_identity;
    outcome.branch = !null_descriptor_mode && *y < 79U ? DeuterosAmigaTitleHitMapBranch::upper
                              : DeuterosAmigaTitleHitMapBranch::lower;
    // Both map arms share MOVE.B #0,$20a13 at $22404. The upper arm sets
    // $3f77c=4 at $22414; the lower arm sets it to one at $2250e.
    outcome.cursor_mode_write_instruction_address = null_descriptor_mode ? 0x225d4U :
        outcome.branch == DeuterosAmigaTitleHitMapBranch::upper ? 0x22414U : 0x2250eU;

    const auto bit_is_set = [](const std::uint16_t value, const std::uint16_t bit) {
        return bit < 16U && (value & static_cast<std::uint16_t>(1U << bit)) != 0;
    };
    if (outcome.branch == DeuterosAmigaTitleHitMapBranch::upper) {
        const auto active_pointer = read_long(memory, profile.upper_hit_map_record_pointer);
        const auto active_mask = active_pointer == std::optional<std::uint32_t>{0x13008}
            ? read_word(memory, *active_pointer) : std::nullopt;
        if (!active_pointer || !active_mask || *active_mask != 0x0071U)
            return reject("Deuteros upper hit-map runtime pointer or word is not the owned initial state");

        const auto adjusted_y = static_cast<std::uint16_t>(*y - 16U);
        const auto row = static_cast<std::uint16_t>(adjusted_y >> 4U);
        if (row < 4U) {
            const auto slot = static_cast<std::uint16_t>(row * 2U + (*x >= 48U ? 1U : 0U));
            outcome.map_slot = slot;
            outcome.map_slot_valid = true;
            outcome.map_slot_write_instruction_address = 0x22446;
            outcome.selector_index_write_instruction_address = 0x22458;
            if (bit_is_set(*active_mask, slot)) {
                const auto entry = upper_map.subspan(6U + static_cast<std::size_t>(slot) * 4U, 4U);
                outcome.selector_identity = decode_word(entry.first(2));
                outcome.selector_index = decode_word(entry.subspan(2));
            }
        }
    } else if (!null_descriptor_mode) {
        const auto lower_pointer = read_long(memory, 0x222ae);
        const auto first_link = lower_pointer == std::optional<std::uint32_t>{0x2151a}
            ? read_long(memory, *lower_pointer) : std::nullopt;
        const auto second_link = first_link == std::optional<std::uint32_t>{0x13020}
            ? read_long(memory, *first_link) : std::nullopt;
        const auto active_mask = second_link == std::optional<std::uint32_t>{0x1301e}
            ? read_word(memory, *second_link) : std::nullopt;
        // $32412 enables the newly constructed shuttle in both masks.
        // Admit that state only while its initialized record is present.
        const bool new_shuttle = active_mask == std::optional<std::uint16_t>{0x0bd1U}
            && read_word(memory, 0x1305e) == std::optional<std::uint16_t>{0x001fU}
            && read_word(memory, 0x1a376) == std::optional<std::uint16_t>{0}
            && read_word(memory, 0x1a378) == std::optional<std::uint16_t>{0x0001U}
            && stage_span_matches(original_stage_bytes, 0x32412, 0x1c,
                "092bfba5e2a16f0b3affa13962b507cd129f4e357b20da0d6ca579a092aa4b8f")
            && stage_memory_matches(original_stage_bytes, 0x32412, 0x1c, memory);
        if (!lower_pointer || !first_link || !second_link || !active_mask
            || (*active_mask != 0x0bc1U && !new_shuttle))
            return reject("Deuteros lower hit-map pointer chain or mask is not the owned initial state");

        const auto adjusted_y = static_cast<std::uint16_t>(*y - 88U);
        const auto row = static_cast<std::uint16_t>(adjusted_y >> 4U);
        if (row < 14U) {
            const auto slot = static_cast<std::uint16_t>(row * 2U + (*x >= 48U ? 1U : 0U));
            outcome.map_slot = slot;
            // The real viewport bounds Y below $c8, so the reachable lower
            // row range is 0..6 and the slot range is 0..13 (14 words).
            outcome.map_slot_valid = true;
            outcome.map_slot_write_instruction_address = 0x22542;
            outcome.selector_index_write_instruction_address = 0x22558;
            if (bit_is_set(*active_mask, slot)) {
                const auto entry_offset = static_cast<std::size_t>(slot) * 2U;
                if (entry_offset + 2U > lower_map.size())
                    return reject("Deuteros lower hit-map slot exceeds its admitted source span");
                outcome.selector_identity = decode_word(lower_map.subspan(entry_offset, 2U));
                outcome.selector_index = static_cast<std::uint16_t>(9U + slot);
            }
        }
    }

    // The local selector word is proven even where it exceeds the verified
    // 16-entry dispatch table. Preserve that write, but do not infer a target
    // from adjacent, unadmitted memory.
    if (outcome.selector_index < profile.target_addresses.size())
        outcome.dispatch_target = profile.target_addresses[outcome.selector_index];
    // The Earth City personnel selector reaches the next source word after
    // the original 16-entry profile. Admit only this hash-bound entry.
    else if (outcome.selector_index == 17 && outcome.selector_identity == 18
        && outcome.branch == DeuterosAmigaTitleHitMapBranch::lower
        && stage_span_matches(original_stage_bytes, 0x212f4, 4,
            "85c75f28909362a7ce6add3cbe091496d0be6d63c10b8cd5f91b2eb1b64975b6"))
        outcome.dispatch_target = 0x3249e;
    outcome.selector_changed = outcome.selector_identity != *previous_identity;
    if (outcome.selector_changed) {
        outcome.stop_before_address = outcome.selector_identity == 0
            ? 0x22486U
            : (outcome.branch == DeuterosAmigaTitleHitMapBranch::upper
                ? 0x2247eU : 0x2257aU);
    } else {
        outcome.stop_before_address = !outcome.map_slot_valid ? 0x224fcU
            : (outcome.branch == DeuterosAmigaTitleHitMapBranch::upper
                ? 0x22466U : 0x22566U);
    }
    if (outcome.selector_changed) {
        outcome.selector_identity_write_instruction_address = outcome.map_slot_valid
            ? (outcome.branch == DeuterosAmigaTitleHitMapBranch::upper ? 0x22468U : 0x22568U)
            : 0x22504U;
        if (!outcome.map_slot_valid)
            outcome.selector_index_write_instruction_address = 0x224feU;
    }

    NativeRuntimeEffectBatch effects{
        "deuteros-amiga-title-hit-selection-eon-"
            + std::to_string(generation_) + "-" + std::to_string(sequence),
        true,
        {
            // Exact source is $22404: MOVE.B #0,$20a13, shared by both
            // hash-bound upper/lower map branches.
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x20a13},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            // Exact source is $22414 (upper) or $2250e (lower).
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x3f77c},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
                null_descriptor_mode ? *null_descriptor_mode :
                outcome.branch == DeuterosAmigaTitleHitMapBranch::upper ? 4U : 1U},
        },
    };
    std::size_t next_effect_order = 3;
    if (outcome.map_slot_valid) {
        effects.effects.push_back({next_effect_order++,
            {NativeRuntimeAddressSpace::linear, std::nullopt, slot_address},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            outcome.map_slot});
        effects.effects.push_back({next_effect_order++,
            {NativeRuntimeAddressSpace::linear, std::nullopt, selector_index_address},
            MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
            outcome.selector_index});
    }
    if (outcome.selector_changed) {
        if (!outcome.map_slot_valid) {
            effects.effects.push_back({next_effect_order++,
                {NativeRuntimeAddressSpace::linear, std::nullopt, selector_index_address},
                MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
                0});
        }
        effects.effects.push_back({next_effect_order,
            {NativeRuntimeAddressSpace::linear, std::nullopt, selector_identity_address},
            MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian,
            outcome.selector_identity});
    }
    const auto applied = memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);

    last_sequence_ = sequence;
    last_selection_outcome_ = outcome;
    return {true, {}, outcome};
}

DeuterosAmigaTitlePreDispatchResult
DeuterosAmigaTitleHitSelectionEonCompatibilityService::advance_pre_dispatch(
    const std::uint64_t sequence,
    const DeuterosAmigaTitleHitSelectionOutcome& selection,
    const DeuterosAmigaTitleActionDispatchProfile& profile,
    const std::span<const std::uint8_t> original_stage_bytes,
    const std::uint32_t stage_destination, NativeRuntimeMemory& memory,
    DeuterosAmigaGraphicsEonCompatibilityService* graphics) {
    const auto reject = [](std::string message) {
        return DeuterosAmigaTitlePreDispatchResult{false, std::move(message), std::nullopt};
    };
    constexpr std::string_view expected_stage_sha =
        "48d65260e9b5f5cbf8d8b3675a178c81b8764810b61a6a2539a56dcb40a8de03";
    constexpr std::string_view expected_caller_prefix_sha =
        "e543ac987121ca17ae7f082cfe31199278534bdf34558a50d4c9baec16d7f59d";
    constexpr std::string_view expected_action_service_sha =
        "3a0c36ae7e9faf679fe471c56653bff3ed5fab8891f30c11106ab08c0e4bf2d0";
    constexpr std::string_view expected_descriptor_routine_sha =
        "a2301bf08c6c1c5615368687c620f17293d3f148e19934092854762ca91507b2";
    constexpr std::string_view expected_post_descriptor_sha =
        "4d13cb27a54d8550032f29b1a2ff608b085b36522498c890fcc2c944f1487bea";
    constexpr std::string_view expected_action_table_sha =
        "f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e";
    constexpr std::array<std::uint32_t, 2> row_addresses{0x3f912, 0x3f93c};
    constexpr std::array<std::string_view, 2> row_hashes{
        "700466801210b7bc0f52f676f6a7103b53bf47bb562f54782639fe8614ab242f",
        "3bda88ddb810ba4b51b9882e91c6ffcd078ecd304d880f91bacf25d99c2fcf19"};

    const bool personnel_entry = selection.selector_index == 17 && selection.selector_identity == 18
        && selection.branch == DeuterosAmigaTitleHitMapBranch::lower
        && selection.dispatch_target == 0x3249e
        && stage_span_matches(original_stage_bytes, 0x212f4, 4,
            "85c75f28909362a7ce6add3cbe091496d0be6d63c10b8cd5f91b2eb1b64975b6")
        && stage_memory_matches(original_stage_bytes, 0x212f4, 4, memory);
    const bool earth_secondary_entry = selection.selector_index == 0x56 && selection.selector_identity == 0xf4
        && selection.branch == DeuterosAmigaTitleHitMapBranch::lower && selection.dispatch_target == 0x332f4
        && stage_span_matches(original_stage_bytes, 0x21408, 4,
            "58b1c52534e68d00d89a8b36363d6ae00cee84cfb26223aad0a7d5fad3a1058f")
        && stage_memory_matches(original_stage_bytes, 0x21408, 4, memory)
        && read_long(memory, 0x222b2) == std::optional<std::uint32_t>{0x216ec}
        && read_long(memory, 0x222b6) == std::optional<std::uint32_t>{0x21850};
    const bool extended_entry = personnel_entry || earth_secondary_entry;
    if (selection.selector_index >= profile.target_addresses.size() && !extended_entry)
        return reject("Deuteros extended dispatch is unowned: index="
            + std::to_string(selection.selector_index) + " identity="
            + std::to_string(selection.selector_identity) + " target="
            + (selection.dispatch_target ? std::to_string(*selection.dispatch_target) : "unowned")
            + " live=" + (read_long(memory, 0x212f4)
                ? std::to_string(*read_long(memory, 0x212f4)) : "unowned"));
    if (sequence == 0 || sequence != selection.sequence
        || sequence != last_sequence_ || sequence <= last_pre_dispatch_sequence_
        || !last_selection_outcome_ || *last_selection_outcome_ != selection
        || selection.selector_entry_address != 0x223f0
        || selection.caller_indirect_call_address != 0x2238e
        || !selection.map_slot_valid || selection.selector_identity == 0
        || selection.selector_index == 0
        || (!extended_entry && selection.selector_index >= profile.target_addresses.size())
        || !selection.dispatch_target
        || profile.dispatch_call_address != 0x2238e
        || profile.caller_sha256
            != "ab8f55945d7b8474064f58cd67151273d6510f6f124f9cbc8f164994af01659c"
        || profile.dispatch_table_sha256
            != "f71930214971967fe53fa011505e94150ff1f6a733fa73c751cbb366e25fd98e"
        || profile.dispatch_table_address != 0x212b0
        || !stage_span_matches(original_stage_bytes, 0x212b0, 64,
            expected_action_table_sha)
        || (!extended_entry && profile.target_addresses[selection.selector_index] != *selection.dispatch_target)
        || stage_destination != stage_base || original_stage_bytes.size() != stage_size
        || to_hex(sha256(original_stage_bytes)) != expected_stage_sha
        || !stage_span_matches(original_stage_bytes, action_caller_address,
            action_caller_prefix_size, expected_caller_prefix_sha)
        || !stage_span_matches(original_stage_bytes, action_service_address, 38,
            expected_action_service_sha)
        || !stage_span_matches(original_stage_bytes, descriptor_routine_address,
            descriptor_routine_size, expected_descriptor_routine_sha)
        || !stage_span_matches(original_stage_bytes, post_descriptor_address,
            post_descriptor_size, expected_post_descriptor_sha)) {
        return reject("Unsupported or detached Deuteros title pre-dispatch prefix");
    }

    const auto earth_mode = read_word(memory, 0x3f77c);
    if (earth_secondary_entry && (!earth_mode || *earth_mode > 4
        || read_word(memory, 0x3f77e) != earth_mode))
        return reject("Deuteros Earth City descriptor mode is outside the owned rows");
    const auto expected_mode = earth_secondary_entry ? *earth_mode
        : selection.branch == DeuterosAmigaTitleHitMapBranch::upper ? std::uint16_t{4} : std::uint16_t{1};
    const auto identity = read_selector_identity(memory);
    const auto index = read_word(memory, selector_index_address);
    const auto state_gate = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, 0x222be});
    const auto mode = read_word(memory, 0x3f77c);
    const auto descriptor_gate = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, descriptor_flag_gate_address});
    const auto wait_gate = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, descriptor_enabled_gate_address});
    const auto sprite_gate = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, sprite_change_gate_address});
    const auto transition_flag = memory.read_byte({NativeRuntimeAddressSpace::linear,
        std::nullopt, selection_transition_flag_address});
    const auto flags = read_word(memory, descriptor_flags_address);
    if (!identity || !index || !state_gate || !mode || !descriptor_gate
        || !wait_gate || !sprite_gate || !transition_flag || !flags
        || *identity != selection.selector_identity || *index != selection.selector_index
        || *state_gate != 0 || *mode != expected_mode || *descriptor_gate != 0
        || *wait_gate != 0) {
        const auto describe = [](const auto& value) {
            return value ? std::to_string(static_cast<std::uint32_t>(*value)) : std::string("unowned");
        };
        return reject("Deuteros title pre-dispatch runtime gates: identity=" + describe(identity)
            + " index=" + describe(index) + " state=" + describe(state_gate)
            + " mode=" + describe(mode) + " descriptor=" + describe(descriptor_gate)
            + " wait=" + describe(wait_gate) + " sprite=" + describe(sprite_gate)
            + " transition=" + describe(transition_flag) + " flags=" + describe(flags));
    }

    const auto d0 = static_cast<std::uint16_t>(0x13U + expected_mode);
    const auto row_address = descriptor_table_address
        + static_cast<std::uint32_t>(d0) * descriptor_row_stride;
    const auto row_index = expected_mode == 1 ? std::size_t{0} : std::size_t{1};
    constexpr std::array<std::string_view, 5> earth_row_hashes{
        "", row_hashes[0], "01e3a2b4bb1c50cceeef248a84b09977202dff0e7da72ffc39240c0caec0e347",
        "9a4586f6b61bd4372ea219295c1e748f3aadf649f538538af162dfe5f1bffe28", row_hashes[1]};
    const auto row_hash = earth_secondary_entry ? earth_row_hashes[expected_mode] : row_hashes[row_index];
    const bool no_row = earth_secondary_entry && expected_mode == 0;
    if (!no_row && (row_address != (earth_secondary_entry
            ? 0x3f7faU + (0x13U + expected_mode) * 14U : row_addresses[row_index])
        || !stage_span_matches(original_stage_bytes, row_address, 14, row_hash)
        || !stage_memory_matches(original_stage_bytes, row_address, 14, memory))) {
        return reject("Deuteros selected descriptor row is not the active hash-bound row");
    }
    // $3f780 returns immediately for D0=0.
    const auto row = no_row ? std::span<const std::uint8_t>{} : stage_span(original_stage_bytes, row_address, 14);
    const auto table_entry = stage_span(original_stage_bytes,
        0x212b0U + static_cast<std::uint32_t>(selection.selector_index) * 4U, 4);
    const auto source_action_target =
        (static_cast<std::uint32_t>(table_entry[0]) << 24U)
        | (static_cast<std::uint32_t>(table_entry[1]) << 16U)
        | (static_cast<std::uint32_t>(table_entry[2]) << 8U)
        | table_entry[3];
    if (source_action_target != *selection.dispatch_target)
        return reject("Deuteros selected action target does not match the title table bytes");
    const std::uint32_t row_pointer = no_row ? 0U :
        (static_cast<std::uint32_t>(row[0]) << 24U)
        | (static_cast<std::uint32_t>(row[1]) << 16U)
        | (static_cast<std::uint32_t>(row[2]) << 8U)
        | row[3];
    if ((row_pointer & 0x80000000U) != 0)
        return reject("Deuteros selected descriptor row takes an unresolved pointer branch");

    const auto flags_after = static_cast<std::uint16_t>(*flags | (no_row ? 0U : 0x000cU));
    NativeRuntimeEffectBatch effects{
        "deuteros-amiga-title-pre-dispatch-eon-"
            + std::to_string(generation_) + "-" + std::to_string(sequence),
        true, {}};
    effects.effects.reserve(31);
    if (!no_row) effects.effects.push_back({1,
        {NativeRuntimeAddressSpace::linear, std::nullopt, descriptor_flags_address},
        MemoryTransferElementWidth::word, NativeRuntimeByteOrder::big_endian,
        flags_after});
    std::size_t order = effects.effects.size() + 1U;
    for (const auto destination : {descriptor_row_destination_one,
             descriptor_row_destination_two}) {
        for (std::size_t index_in_row = 0; index_in_row < row.size(); ++index_in_row) {
            effects.effects.push_back({order++,
                {NativeRuntimeAddressSpace::linear, std::nullopt,
                    destination + index_in_row},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                row[index_in_row]});
        }
    }
    effects.effects.push_back({order,
        {NativeRuntimeAddressSpace::linear, std::nullopt, selection_transition_flag_address},
        MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 1});
    auto next_memory = memory;
    const auto applied = next_memory.apply(effects);
    if (!applied.accepted) return reject(applied.error);

    // $20258 clears the pending sprite flag and selects the empty image
    // before $200fa calls ChangeSprite. Its return is Eon's graphics subset.
    if (*sprite_gate != 0) {
        const auto library = read_long(next_memory, 0x12fec);
        if (!graphics || !library
            || !stage_memory_matches(original_stage_bytes, 0x20258, 30, next_memory)
            || !stage_span_matches(original_stage_bytes, 0x20258, 30,
                "98ec05a7bd2fa7ca0f9d02ac74b3f7cee701915b09c795eef47af2d108328dea")
            || !stage_memory_matches(original_stage_bytes, 0x200fa, 28, next_memory)
            || !stage_span_matches(original_stage_bytes, 0x200fa, 28,
                "898e793ace4fa4176884cfc4ae475326874b51de2cb4f802534b223847137f40")
            || !stage_memory_matches(original_stage_bytes, 0x2021e, 12, next_memory)
            || !stage_span_matches(original_stage_bytes, 0x2021e, 12,
                "87fc038aef3f6ba811dfa5517c5e681031db7919d869bc11573092f756e0ef6a"))
            return reject("Deuteros sprite clear lacks owned code or graphics service");
        auto next_graphics = *graphics;
        const auto cleared = next_memory.apply({"deuteros-title-sprite-clear-"
            + std::to_string(generation_) + "-" + std::to_string(sequence), true, {
            {1, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x1ffd8},
                MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian, 0},
            {2, {NativeRuntimeAddressSpace::linear, std::nullopt, 0x2008e},
                MemoryTransferElementWidth::longword, NativeRuntimeByteOrder::big_endian, 0x2001e},
        }});
        if (!cleared.accepted) return reject(cleared.error);
        if (!next_graphics.hide_title_sprite_eon(0x1ffda, 0x2001e, *library, next_memory))
            return reject("Deuteros sprite clear is outside the owned ChangeSprite subset");
        *graphics = std::move(next_graphics);
    }

    const DeuterosAmigaTitlePreDispatchOutcome outcome{
        sequence, selection.selector_index, selection.selector_identity, no_row ? 0U : row_address,
        expected_mode, *flags, flags_after, *selection.dispatch_target, 0x2238e, false};
    memory = std::move(next_memory);
    last_pre_dispatch_sequence_ = sequence;
    return {true, {}, outcome};
}

} // namespace eon
