#include "engine/deuteros_atari_state0_service.hpp"

#include "data/sha256.hpp"

#include <algorithm>
#include <stdexcept>

namespace eon {

std::optional<DeuterosAtariState0Transition>
advance_deuteros_atari_state0(const std::span<const std::uint8_t> image,
    const DeuterosAtariState0Policy& policy, const std::uint64_t generation,
    const std::uint64_t previous_sequence) {
    if (!generation || policy.generation!=generation || policy.sequence<=previous_sequence
        || !policy.preserve_selector_across_supexec || !policy.allow_direct_verified_reads
        || image.size()!=DeuterosAtariDisk::standard_size
        || to_hex(sha256(image))!="aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee")
        return std::nullopt;
    try {
        const DeuterosAtariDisk disk(image);
        const auto& boot=disk.boot_profile();
        const auto first=disk.read_sectors(boot.first_stage_track,boot.first_stage_side,
            boot.first_stage_sector,boot.first_stage_sector_count);
        const auto stage1=parse_deuteros_atari_first_stage(first);
        if (!execute_deuteros_atari_first_stage_checksum_branch(first,stage1).matched) return std::nullopt;
        const auto second=disk.read_sectors(stage1.next_track,stage1.next_side,
            stage1.next_sector,stage1.next_sector_count);
        const auto stage2=parse_deuteros_atari_second_stage(second);
        const auto copy=execute_deuteros_atari_first_stage_copy_prefix(second,stage1,stage2);
        const auto dispatch=parse_deuteros_atari_dispatch(second);
        const auto selection=parse_deuteros_atari_state_selection_layout(second,stage2,dispatch);
        const auto callback=parse_deuteros_atari_supervisor_callback(second,stage2);
        const auto callback_return=parse_deuteros_atari_supervisor_callback_continuation(second,stage2,callback);
        const auto callees=parse_deuteros_atari_post_callback_callee_profiles(second,stage2,callback_return);
        const auto wrapper=parse_deuteros_atari_raw_reader_wrapper(second,stage2,callees);
        const auto continuation=parse_deuteros_atari_state_selection_continuation(
            second,stage2,selection,wrapper);
        if (copy.destination_address!=0x1e00 || selection.source_longword_address!=0x25fc
            || selection.state_word_address!=0x1eaa || selection.table_base_address!=0x1eac
            || continuation.d1_stack_save_opcode!=0x2f01
            || continuation.return_opcode!=0x4e75 || dispatch.vector_addresses[0]!=0x1f1a)
            return std::nullopt;
        // $25fc is inside the copied stage. Its low word is the source
        // selector when the explicit Supexec-preservation policy is used.
        constexpr std::size_t selector_offset=0x25fc-0x1e00;
        const auto word=static_cast<std::uint16_t>((second[selector_offset+2]<<8U)
            | second[selector_offset+3]);
        if (word!=0) return std::nullopt;
        const auto plan=build_deuteros_atari_state0_raw_load_plan(stage2,dispatch);
        std::vector<std::uint8_t> loaded;
        loaded.reserve(plan.byte_count);
        for (const auto& request:plan.requests) {
            if (request.source_offset!=plan.source_offset+loaded.size()) return std::nullopt;
            const auto part=disk.read_sectors(request.track,request.side,request.first_sector,
                request.sector_count);
            loaded.insert(loaded.end(),part.begin(),part.end());
        }
        if (loaded.size()!=plan.byte_count
            || to_hex(sha256(loaded))!="88afae4bd5182d916183b01bf688ab524d739749e84a092eda1435e386b57b58")
            return std::nullopt;
        const auto duplicate=parse_deuteros_atari_state0_duplicate_stage_prefix(loaded,second);
        if (duplicate.direct_entry_offset!=0 || duplicate.dispatcher_offset!=0xc4
            || stage2.application_stack!=0x2478 || stage2.direct_entry!=0x1ec4)
            return std::nullopt;
        // The dispatcher saves D1 before BSR. The successful wrapper
        // restores its own call frame, then RTS at $1f18 consumes that D1
        // longword as the return PC. The duplicate jumps to the copied entry.
        return DeuterosAtariState0Transition{generation,policy.sequence,word,dispatch.vector_addresses[0],
            plan.destination,plan.byte_count,plan.destination,stage2.application_stack,
            stage2.direct_entry,plan.requests.size()};
    } catch (const std::runtime_error&) {
        return std::nullopt;
    }
}

} // namespace eon
