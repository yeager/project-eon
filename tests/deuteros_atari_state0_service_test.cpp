#include "engine/deuteros_atari_state0_service.hpp"
#include "engine/deuteros_atari_state0_game_entry.hpp"
#include "engine/deuteros_atari_state0_initial_dispatch.hpp"
#include "engine/deuteros_atari_state0_interrupt_service.hpp"
#include "engine/deuteros_atari_state0_initial_sprites.hpp"
#include "engine/deuteros_atari_physical_raw_reader.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc!=2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    const auto game = eon::read_deuteros_atari_physical_raw_range(*disk, 0x4800, 0x4800);
    assert(game);
    const auto entry = eon::project_deuteros_atari_state0_game_entry(*game, 9, 0x4800, 0x2478);
    assert(entry && entry->entry == 0x13200 && entry->target == 0x1387e
        && entry->word_address == 0x137ac && entry->saved_d0_word == 0x4800
        && entry->call_return == 0x1388a && entry->callback == 0x134b4
        && entry->xbios_selector == 0x26 && entry->stack_before_trap == 0x246e
        && entry->trap_address == 0x1346a);
    assert(!eon::project_deuteros_atari_state0_game_entry(*game, 0, 0, 0x2478));
    assert(!eon::project_deuteros_atari_state0_game_entry(*game, 9, 0, 0x2477));
    auto changed_game = *game;
    changed_game[0x67e] ^= 1;
    assert(!eon::project_deuteros_atari_state0_game_entry(changed_game, 9, 0, 0x2478));
    std::array<std::uint8_t, 16> vectors{};
    eon::DeuterosAtariState0SupexecPolicy service{9, false, 0x2700, 0x12345678};
    assert(!eon::advance_deuteros_atari_state0_supexec(*game, *entry, service, vectors));
    service.allow_virtual_supexec = true;
    service.generation = 8;
    assert(!eon::advance_deuteros_atari_state0_supexec(*game, *entry, service, vectors));
    service.generation = 9;
    const auto line_a = eon::advance_deuteros_atari_state0_supexec(*game, *entry, service, vectors);
    assert(line_a && line_a->stop_before_address == 0x137f6
        && line_a->application_stack == 0x13fb2 && line_a->stack_before_line_a == 0x13fae
        && line_a->saved_stack == 0x2478 && line_a->saved_low_memory_value == 0x12345678
        && line_a->switched_to_user_stack && line_a->resulting_sr == 0x0700);
    assert(std::equal(vectors.begin(), vectors.end(), game->begin() + 0x240));
    service.returned_sr = 0x0700;
    const auto user_line_a = eon::advance_deuteros_atari_state0_supexec(*game, *entry, service, vectors);
    assert(user_line_a && !user_line_a->switched_to_user_stack);
    std::array<std::uint8_t, 16> linea_memory{};
    linea_memory[11] = 8;
    linea_memory[15] = 12;
    eon::DeuterosAtariState0LineAReturn linea_return{9, false, linea_memory};
    assert(!eon::advance_deuteros_atari_state0_line_a(*game, *line_a, linea_return));
    linea_return.line_a_completed = true;
    const auto clock = eon::advance_deuteros_atari_state0_line_a(*game, *line_a, linea_return);
    assert(clock && clock->line_a_value_8 == 8 && clock->line_a_value_12 == 12
        && clock->clock_callback == 0x17538 && clock->stop_before_address == 0x1754e);
    assert(!eon::advance_deuteros_atari_state0_clock(*game, *clock, 9, false, 42));
    const auto interrupt = eon::advance_deuteros_atari_state0_clock(*game, *clock, 9, true, 42);
    assert(interrupt && interrupt->clock_value == 42 && interrupt->clock_destination == 0x16eea
        && interrupt->interrupt_callback == 0x13758 && interrupt->stop_before_address == 0x13732);
    eon::DeuterosAtariVirtualInterruptMemory interrupt_memory;
    interrupt_memory.generation = 9;
    interrupt_memory.sequence = 4;
    interrupt_memory.vector_118 = 0x1234;
    assert(!eon::advance_deuteros_atari_state0_interrupt_service(
        *game, *interrupt, interrupt_memory, true, {true, false}));
    assert(interrupt_memory.sequence == 4 && interrupt_memory.vector_118 == 0x1234);
    const auto installed = eon::advance_deuteros_atari_state0_interrupt_service(
        *game, *interrupt, interrupt_memory, true, {true, true});
    assert(installed && installed->sequence == 5 && installed->installed_vector == 0x135a6
        && interrupt_memory.saved_vector_13556 == 0x1234 && interrupt_memory.mode_13562 == 3
        && interrupt_memory.active_13560 == 0xff && interrupt_memory.callback_sr == 0x2700
        && interrupt_memory.keyboard_commands[0] == 0x80 && interrupt_memory.keyboard_commands[1] == 1);
    assert(!eon::advance_deuteros_atari_state0_initial_dispatch(
        *game, *disk, *entry, *interrupt, *installed, 0));
    assert(!eon::advance_deuteros_atari_state0_initial_dispatch(*game, *disk, *entry, *interrupt, true, 0));
    auto selection_entry = *entry;
    for (std::uint16_t selection = 0; selection < 5; ++selection) {
        selection_entry.saved_d0_word = selection;
        const auto dispatch = eon::advance_deuteros_atari_state0_initial_dispatch(
            *game, *disk, selection_entry, *interrupt, *installed, 0);
        assert(dispatch && dispatch->selection == selection && dispatch->stop_before_address == 0x138ea);
        assert(!eon::advance_deuteros_atari_state0_first_input(*game, *dispatch, 9, false, 2, false, 0));
        const auto poll = eon::advance_deuteros_atari_state0_first_input(*game, *dispatch, 9, true, 2, false, 0);
        assert(poll && poll->first_latch && poll->stop_before_address == 0x13944);
        const auto idle = eon::advance_deuteros_atari_state0_first_input(*game, *dispatch, 9, true, 0, false, 0);
        assert(idle && !idle->first_latch && idle->stop_before_address == 0x1394a);
        const auto waiting = eon::advance_deuteros_atari_state0_initial_dispatch(
            *game, *disk, selection_entry, *interrupt, true, 2);
        assert(waiting && waiting->stop_before_address == 0x13a80);
        std::array<std::uint8_t, 0x358> workspace{};
        std::copy_n(game->begin() + (0x16ee4 - 0x13200), workspace.size(), workspace.begin());
        const auto sprites = eon::advance_deuteros_atari_state0_initial_sprites(*game, *dispatch, workspace);
        assert(sprites && sprites->saved_d7 == 0xff && sprites->copied_descriptors == 6
            && sprites->stop_before_address == 0x138f0);
        assert(workspace[0] == 0 && workspace[1] == 0xff);
        assert(workspace[0xa] == 0 && workspace[0xb] == 1
            && workspace[0xc] == 0x6f && workspace[0xd] == 0x0a);
    }
    // The copied second stage owns $25fc at entry. The static source is
    // zero; this does not establish a later transition to selector 1.
    constexpr std::size_t second_stage_offset = 0x4800;
    constexpr std::size_t selector_offset = second_stage_offset + (0x25fc - 0x1e00);
    assert(disk->size() >= selector_offset + 4);
    assert((*disk)[selector_offset] == 0 && (*disk)[selector_offset + 1] == 0
        && (*disk)[selector_offset + 2] == 0 && (*disk)[selector_offset + 3] == 0);
    eon::DeuterosAtariState0Policy policy{9,14,true,true};
    const auto result=eon::advance_deuteros_atari_state0(*disk,policy,9,13);
    assert(result && result->selected_word==0 && result->vector_address==0x1f1a
        && result->destination==0x13200 && result->byte_count==0x4800
        && result->return_target==0x13200 && result->reentry_stack==0x2478
        && result->reentry_dispatcher==0x1ec4 && result->completed_reads==4);
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,8,13));
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,14));
    policy.preserve_selector_across_supexec=false;
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,13));
    policy.preserve_selector_across_supexec=true;
    policy.allow_direct_verified_reads=false;
    assert(!eon::advance_deuteros_atari_state0(*disk,policy,9,13));
    policy.allow_direct_verified_reads=true;
    auto modified=*disk;
    modified[0x4800]^=1;
    assert(!eon::advance_deuteros_atari_state0(modified,policy,9,13));
}
