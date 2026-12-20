#include "engine/deuteros_atari_intro_restore.hpp"
#include "engine/deuteros_atari_intro_dispatch.hpp"
#include "engine/deuteros_atari_intro_copy_service.hpp"
#include "engine/deuteros_atari_intro_entry_service.hpp"
#include "data/zip_archive.hpp"

#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    eon::DeuterosAtariRawRangeLoadPlan plan;
    plan.source_offset = 0x55800;
    plan.destination = 0xb000;
    plan.byte_count = 0x5e400;
    const auto bytes = std::span<const std::uint8_t>(*disk).subspan(plan.source_offset, plan.byte_count);
    const auto source = eon::parse_deuteros_atari_state1_display_service_boundary(bytes, plan);
    eon::DeuterosAtariIntroRestoreState state;
    auto& display = state.display;
    // Controlled virtual display and explicit OS-return policy.
    display.generation = 4;
    display.sequence = 7;
    display.logical_screen = display.physical_screen = 0x78000;
    display.palette[0] = 0x123;
    display.palette[15] = 0x456;
    display.screen.resize(32000);
    assert(eon::advance_deuteros_atari_virtual_display(bytes, plan, source, {4, 8, 0}, display));
    const auto screen = display.screen;
    eon::DeuterosAtariIntroKeyReturn key{4, 9, 7, false};
    assert(!eon::restore_deuteros_atari_intro_palette(bytes, plan, key, state));
    key.returned = true;
    key.selector = 8;
    assert(!eon::restore_deuteros_atari_intro_palette(bytes, plan, key, state));
    key.selector = 7;
    assert(!eon::restore_deuteros_atari_intro_palette(bytes, plan, {5, 9, 7, true}, state));
    assert(!eon::restore_deuteros_atari_intro_palette(bytes, plan, {4, 8, 7, true}, state));
    auto damaged = std::vector<std::uint8_t>(bytes.begin(), bytes.end());
    damaged[0x48006] ^= 1;
    assert(!eon::restore_deuteros_atari_intro_palette(damaged, plan, key, state));
    damaged[0x48006] ^= 1;
    damaged[0x48a46] ^= 1;
    assert(!eon::restore_deuteros_atari_intro_palette(damaged, plan, key, state));
    assert(!state.restored && display.sequence == 8 && display.palette[0] == 0x777);
    const auto restored = eon::restore_deuteros_atari_intro_palette(bytes, plan, key, state);
    assert(restored && restored->stop_before_relative_offset == 0x48a52
        && restored->eon_policy && !restored->original_execution_observed);
    assert(state.restored && display.sequence == 9 && display.palette[0] == 0x123
        && display.palette[15] == 0x456 && display.screen == screen);
    assert(!eon::restore_deuteros_atari_intro_palette(bytes, plan, {4, 10, 7, true}, state));
    // Controlled vector and return receipts. No firmware is invoked.
    eon::DeuterosAtariIntroCallReturn call{4, 10, 11, 0x47a, 0x1234, 0x1234,
        0x48a54, true, true};
    const auto setup = eon::project_deuteros_atari_intro_read_setup(bytes, plan, *restored, call);
    assert(setup && setup->d5 == 0 && setup->d6 == 2 && setup->d7 == 0
        && setup->a6 == 0x70000 && setup->stop_before_relative_offset == 0x48a74
        && !setup->original_execution_observed);
    auto invalid = call;
    invalid.returned = false;
    assert(!eon::project_deuteros_atari_intro_read_setup(bytes, plan, *restored, invalid));
    invalid = call;
    invalid.called_target += 2;
    assert(!eon::project_deuteros_atari_intro_read_setup(bytes, plan, *restored, invalid));
    invalid = call;
    invalid.vector_sequence = restored->sequence;
    assert(!eon::project_deuteros_atari_intro_read_setup(bytes, plan, *restored, invalid));
    damaged.assign(bytes.begin(), bytes.end());
    damaged[0x48a6e] ^= 1;
    assert(!eon::project_deuteros_atari_intro_read_setup(damaged, plan, *restored, call));
    const eon::DeuterosAtariIntroStackRange stack{4, 12, 0x90000, 0x8ff00, 0x90000, true};
    const auto trap = eon::project_deuteros_atari_intro_trap_setup(bytes, plan, *setup, stack);
    assert(trap && trap->sp == 0x90000 - 24 && trap->trap == 14 && trap->selector == 8
        && trap->stop_before_relative_offset == 0x48ab2);
    assert(trap->writes[0].address == 0x90000 - 4 && trap->writes[0].value == 0x70000);
    assert(trap->writes[1].value == 0xb000 + 0x48a9c);
    assert(trap->writes[7].address == 0x90000 - 32);
    assert(trap->writes[8].address == 0x90000 - 6 && trap->writes[8].value == 9);
    assert(trap->writes[10].value == 2 && trap->writes[14].value == 0x70000);
    assert(trap->writes[15].address == trap->sp && trap->writes[15].value == 8
        && trap->writes[15].width == 2);
    auto invalid_stack = stack;
    invalid_stack.writable_begin = stack.sp - 31;
    assert(!eon::project_deuteros_atari_intro_trap_setup(bytes, plan, *setup, invalid_stack));
    invalid_stack = stack;
    invalid_stack.sp--;
    assert(!eon::project_deuteros_atari_intro_trap_setup(bytes, plan, *setup, invalid_stack));
    damaged.assign(bytes.begin(), bytes.end());
    damaged[0x48ab0] ^= 1;
    assert(!eon::project_deuteros_atari_intro_trap_setup(damaged, plan, *setup, stack));
    eon::DeuterosAtariIntroTrapReturn returned{4, 13, 14, 8, 0, trap->sp, 0x70000, 0, 2, true};
    const auto success = eon::project_deuteros_atari_intro_read_branch(bytes, plan, *trap, returned);
    assert(success && !success->error_branch && success->sp == stack.sp - 4
        && success->a6 == 0x71200 && success->d5 == 0xffff && success->d6 == 3
        && success->next_relative_offset == 0x48ac8);
    std::array<std::uint8_t, 0x1200> destination{};
    eon::DeuterosAtariIntroCopyStack copy_stack{4, 14, success->sp, 0x70000,
        0x1e00, true, true};
    auto invalid_copy = copy_stack;
    invalid_copy.destination_owned = false;
    assert(!eon::copy_deuteros_atari_intro_stage(*disk, bytes, plan, *success, invalid_copy, destination));
    invalid_copy = copy_stack;
    invalid_copy.source++;
    assert(!eon::copy_deuteros_atari_intro_stage(*disk, bytes, plan, *success, invalid_copy, destination));
    assert(std::all_of(destination.begin(), destination.end(), [](auto value) { return value == 0; }));
    const auto copied = eon::copy_deuteros_atari_intro_stage(*disk, bytes, plan, *success, copy_stack, destination);
    assert(copied && copied->sp == success->sp + 4 && copied->a0 == 0x71200
        && copied->a1 == 0x3000 && copied->d0 == 0xffff && copied->next_address == 0x1e00);
    assert(eon::to_hex(eon::sha256(destination)) ==
        "2489256511e857a4a1b20d413b4f869edaae1f4df7f62ce869e324cad40e81d7");
    eon::DeuterosAtariIntroEntryCpu cpu{4, 15, 0x2700, 0x78000};
    const auto supervisor = eon::advance_deuteros_atari_intro_entry(destination, *copied, cpu, 14);
    assert(supervisor && supervisor->sr == 0x0700 && supervisor->d0_low == 0x0700
        && supervisor->user_sp == 0x2478 && supervisor->supervisor_sp == 0x7b000
        && supervisor->next_address == 0x1ec4);
    cpu.sr = 0x0010;
    const auto user = eon::advance_deuteros_atari_intro_entry(destination, *copied, cpu, 14);
    assert(user && user->sr == 0x0014 && user->d0_low == 0x0010
        && user->user_sp == 0x2478 && user->supervisor_sp == 0x78000);
    assert(!eon::advance_deuteros_atari_intro_entry(destination, *copied, cpu, 15));
    cpu.generation++;
    assert(!eon::advance_deuteros_atari_intro_entry(destination, *copied, cpu, 14));
    cpu.generation--;
    destination[0] ^= 1;
    assert(!eon::advance_deuteros_atari_intro_entry(destination, *copied, cpu, 14));
    destination[0] ^= 1;
    returned.result_word = 0xffff;
    const auto error = eon::project_deuteros_atari_intro_read_branch(bytes, plan, *trap, returned);
    assert(error && error->error_branch && error->sp == stack.sp - 4
        && error->a6 == 0x70000 && error->next_relative_offset == 0x48ade);
    returned.returned = false;
    assert(!eon::project_deuteros_atari_intro_read_branch(bytes, plan, *trap, returned));
    returned.returned = true;
    returned.selector = 9;
    assert(!eon::project_deuteros_atari_intro_read_branch(bytes, plan, *trap, returned));
    returned.selector = 8;
    returned.d6++;
    assert(!eon::project_deuteros_atari_intro_read_branch(bytes, plan, *trap, returned));
    returned.d6--;
    damaged.assign(bytes.begin(), bytes.end());
    damaged[0x48ac0] ^= 1;
    assert(!eon::project_deuteros_atari_intro_read_branch(damaged, plan, *trap, returned));
}
