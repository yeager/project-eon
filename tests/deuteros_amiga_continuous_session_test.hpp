#pragma once

#include "engine/runtime_host.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace eon::test {

// Invoke after the genuine English Amiga Earth City input gate has opened.
inline void check_deuteros_amiga_continuous_session(
    RuntimeHost& host, bool orbital_last = false, bool full_training = false) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto send = [&host](Kind kind, std::uint16_t x, std::uint16_t y) {
        auto result = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!result.accepted || result.title_hit_selection_boundary) {
            std::string diagnostic = " count=" + std::to_string(result.checkpoint.host_event_count)
                + " generation=" + std::to_string(result.checkpoint.generation);
            if (const auto snapshot = host.native_runtime_memory_checkpoint()) {
                for (const std::uint32_t address : {0x19dfcU, 0x19dffU, 0x1f98cU, 0x1f98eU,
                         0x1f97cU, 0x1c582U, 0x1f974U, 0x19dfeU, 0x19e01U}) {
                    unsigned value = 0;
                    const unsigned count = address == 0x19dfcU ? 2U
                        : (address == 0x1f97cU || address == 0x1f974U) ? 4U
                        : address == 0x1c582U ? 2U : 1U;
                    bool owned = true;
                    for (unsigned i = 0; i < count; ++i) {
                        const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, address + i};
                        const auto& cells = snapshot->initialized_bytes;
                        const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                            [](const auto& cell, const auto& key) { return cell.location < key; });
                        if (found == cells.end() || found->location != location) { owned = false; break; }
                        value = (value << 8U) | found->value;
                    }
                    diagnostic += " " + std::to_string(address) + "=" + (owned ? std::to_string(value) : "unowned");
                }
            }
            throw std::runtime_error("Deuteros continuous input " + std::to_string(static_cast<int>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + result.title_hit_selection_boundary.value_or(result.error) + diagnostic);
        }
        return result;
    };
    send(Kind::mouse_motion, 32, 136);
    send(Kind::mouse_button_down, 32, 136);
    auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_training_entry)
        throw std::runtime_error("Deuteros continuous Training entry unavailable");
    send(Kind::mouse_button_up, 32, 136);
    send(Kind::mouse_motion, 310, 128);
    send(Kind::mouse_button_down, 310, 128);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_training_adjustment || !state->native_training_adjustment->changed)
        throw std::runtime_error("Deuteros continuous Training recruitment unavailable");
    // A single trainee leaves the original research increment rounded to zero.
    // Recruit through the actual input path so the named team's value changes.
    for (unsigned i = 1; i < (full_training ? 100U : 32U); ++i) {
        send(Kind::mouse_button_up, 310, 128);
        send(Kind::mouse_button_down, 310, 128);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_training_adjustment || !state->native_training_adjustment->changed)
            throw std::runtime_error("Deuteros continuous Training recruitment stopped");
    }
    send(Kind::mouse_button_up, 310, 128);
    send(Kind::mouse_motion, 215, 122);
    send(Kind::mouse_button_down, 215, 122);
    send(Kind::mouse_button_up, 215, 122);
    // The second queue's first trainee establishes the team name. Allocate
    // further trainees so the resulting team's productivity byte is nonzero.
    // $22f28 adds the remaining count to record +2, capped at 200.
    for (unsigned i = 1; (orbital_last || full_training) && i < (full_training ? 100U : 64U); ++i) {
        send(Kind::mouse_button_down, 215, 122);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_training_adjustment || !state->native_training_adjustment->changed)
            throw std::runtime_error("Deuteros second team recruitment stopped");
        send(Kind::mouse_button_up, 215, 122);
    }
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_callback_action_wait)
        throw std::runtime_error("Deuteros continuous Time wait unavailable");
    const auto generation = state->native_callback_action_wait->generation;
    const auto live_word = [&host](std::uint32_t address) {
        const auto snapshot = host.native_runtime_memory_checkpoint();
        if (!snapshot) throw std::runtime_error("Deuteros continuous memory unavailable");
        const auto byte = [&](std::uint32_t at) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
            const auto& cells = snapshot->initialized_bytes;
            const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (found == cells.end() || found->location != location)
                throw std::runtime_error("Deuteros continuous memory word unowned");
            return found->value;
        };
        return static_cast<unsigned>(byte(address)) * 256U + byte(address + 1U);
    };
    bool clock_advanced = false, team_allocated = false;
    for (unsigned turn = 0; turn < 32; ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros continuous Time VBL: " + tick.error);
            clock_advanced |= tick.title_clock_status_applied;
        }
        if (live_word(0x19dfc)) { team_allocated = true; break; }
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
    }
    if (!clock_advanced) throw std::runtime_error("Deuteros continuous Time clock unavailable");
    if (!team_allocated) throw std::runtime_error("Deuteros continuous Training team allocation unavailable");
    send(Kind::mouse_button_up, 32, 24);
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_entry) {
        // The first press may resume the Time action's input wait. A new
        // selection requires a separate click after that press is released.
        send(Kind::mouse_button_up, 64, 136);
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    }
    if (!state || !state->native_research_entry)
        throw std::runtime_error("Deuteros continuous Research entry unavailable");
    // The title disk picker must not accept gameplay selections when no
    // Research disk prompt is pending. Exercise the public controller with
    // both real disk choices without supplying any emulated input.
    const auto disk_boundary_memory = host.native_runtime_memory_checkpoint();
    if (!disk_boundary_memory || state->native_research_disk_prompt)
        throw std::runtime_error("Deuteros continuous unexpected Research disk prompt");
    for (const auto disk : {AmigaDiskKind::dos, AmigaDiskKind::deuteros_data}) {
        const auto choice = host.select_deuteros_amiga_inserted_disk(disk);
        const auto after = host.native_runtime_memory_checkpoint();
        const auto current = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (choice.accepted || !after || after->applied_batch_count != disk_boundary_memory->applied_batch_count
            || after->checksum != disk_boundary_memory->checksum || !current || current->native_research_disk_prompt)
            throw std::runtime_error("Deuteros continuous disk choice escaped the gameplay prompt boundary");
    }
    const auto research_generation = state->native_research_entry->generation;
    send(Kind::mouse_button_up, 64, 136);
    const auto first_y = static_cast<std::uint16_t>(orbital_last ? 52 : 60);
    const auto second_y = static_cast<std::uint16_t>(orbital_last ? 60 : 52);
    send(Kind::mouse_motion, 266, first_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_motion
        || state->native_research_descriptor_motion->hit.cell != (orbital_last ? 4 : 5))
        throw std::runtime_error("Deuteros continuous Research first grid selection unavailable");
    send(Kind::mouse_button_down, 266, first_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_service)
        throw std::runtime_error("Deuteros continuous Research first grid action unavailable");
    send(Kind::mouse_button_up, 266, first_y);
    send(Kind::mouse_motion, 266, second_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_motion
        || state->native_research_descriptor_motion->hit.cell != (orbital_last ? 5 : 4))
        throw std::runtime_error("Deuteros continuous Research second grid selection unavailable");
    const auto second_click = send(Kind::mouse_button_down, 266, second_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_service
        || state->native_research_descriptor_service->selection_sequence != second_click.checkpoint.host_event_count)
        throw std::runtime_error("Deuteros continuous Research second grid action unavailable");
    send(Kind::mouse_button_up, 266, second_y);
    bool clock_status_applied = false;
    for (unsigned pulse = 0; pulse < 52; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(research_generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros continuous Research VBL: " + tick.error);
        clock_status_applied |= tick.title_clock_status_applied;
    }
    if (!clock_status_applied)
        throw std::runtime_error("Deuteros continuous Research clock status unavailable");
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_tail
        || state->native_research_descriptor_tail->text[0].localized.id != "deuteros.amiga.research.status-jackson"
        || state->native_research_descriptor_tail->text[1].localized.id != "deuteros.amiga.research.status-technician-german"
        || state->native_research_descriptor_tail->comparison.stop_before_address != 0x25374
        || !state->native_research_action_return
        || !state->native_research_action_return->accepted)
        throw std::runtime_error("Deuteros continuous named Research return unavailable");
    // Re-enter Earth City from Research, then resume its selector with a
    // separate motion before selecting Time again.
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_earth_city_input_gate)
        throw std::runtime_error("Deuteros continuous Earth City reentry unavailable");
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    const auto time_click = send(Kind::mouse_button_down, 32, 24);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_callback_action_wait
        || state->native_callback_action_wait->phase != DeuterosAmigaActionButtonPhase::waiting_release
        || state->native_callback_action_wait->host_event_count != time_click.checkpoint.host_event_count
        || live_word(0x2027e) != 0x003c)
        throw std::runtime_error("Deuteros continuous returned Time wait unavailable");
    const auto effort_before = live_word(orbital_last ? 0x19f40U : 0x19f18U);
    for (unsigned pulse = 0; pulse < 64; ++pulse) {
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros continuous research progress VBL: " + tick.error);
    }
    const auto effort_after = live_word(orbital_last ? 0x19f40U : 0x19f18U);
    if ((effort_before >> 8U) != 0x40U || (effort_after >> 8U) != 0x40U
        || (effort_after & 0xffU) <= (effort_before & 0xffU))
        throw std::runtime_error("Deuteros continuous research effort did not advance: "
            + std::to_string(effort_before) + " -> " + std::to_string(effort_after));
    // Each completed Time action waits for another click. Continue through
    // the original byte carry and status transition using those input events.
    bool research_advanced = false, named_projection_observed = false;
    for (unsigned turn = 1; turn < 60; ++turn) {
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (state && state->native_research_named_team_status) {
            const auto& named = *state->native_research_named_team_status;
            if (!named.accepted || named.localized[0].id != "deuteros.amiga.research.status-jackson"
                || !state->native_research_marker_first_text || !state->native_research_marker_second_text
                || !state->native_research_marker_suffix_text
                || !state->native_research_marker_first_text->accepted
                || !state->native_research_marker_second_text->accepted
                || !state->native_research_marker_suffix_text->accepted
                || state->native_research_marker_first_text->selection_sequence != named.selection_sequence
                || state->native_research_marker_second_text->selection_sequence != named.selection_sequence
                || state->native_research_marker_suffix_text->selection_sequence != named.selection_sequence)
                throw std::runtime_error("Deuteros continuous named Research localization receipts unavailable");
            named_projection_observed = true;
        }
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros continuous research carry VBL: " + tick.error);
        }
        if ((live_word(orbital_last ? 0x19f1eU : 0x19ef6U) >> 8U) == 12U) {
            research_advanced = true;
            break;
        }
    }
    if (!research_advanced)
        throw std::runtime_error("Deuteros continuous research progress carry unavailable");
    if (!named_projection_observed)
        throw std::runtime_error("Deuteros continuous named Research localization was not observed");
    // Time was entered from Earth City. Re-enter Research through the
    // department menu before selecting another grid project.
    const auto previous_research_entry = state->native_research_entry->host_event_count;
    send(Kind::mouse_button_up, 32, 24);
    // Outside the Research descriptor, the title hit map can clear the
    // previous identity. This takes the zero-stream path before reentry.
    send(Kind::mouse_motion, 266, 60);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || state->native_callback_hover_highlight)
        throw std::runtime_error("Deuteros continued blank hover retained a department");
    send(Kind::mouse_button_down, 266, 60);
    send(Kind::mouse_button_up, 266, 60);
    send(Kind::mouse_motion, 64, 136);
    send(Kind::mouse_button_down, 64, 136);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_entry
        || state->native_research_entry->host_event_count <= previous_research_entry) {
        send(Kind::mouse_button_up, 64, 136);
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    }
    if (!state || !state->native_research_entry
        || state->native_research_entry->host_event_count <= previous_research_entry)
        throw std::runtime_error("Deuteros continued Research department entry unavailable");
    if (!state->native_research_action_return || !state->native_research_action_return->accepted
        || state->native_research_action_return->host_event_count != state->native_research_entry->host_event_count
        || !state->native_research_input_wait || !state->native_research_input_wait->accepted)
        throw std::runtime_error("Deuteros continued Research dispatcher return unavailable");
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, first_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_motion
        || state->native_research_descriptor_motion->hit.cell != (orbital_last ? 4 : 5))
        throw std::runtime_error("Deuteros continued Research selector unavailable");
    const auto next_click = send(Kind::mouse_button_down, 266, first_y);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_research_descriptor_service
        || state->native_research_descriptor_service->selection_sequence != next_click.checkpoint.host_event_count
        || state->native_research_descriptor_service->record != 0x19e54U + (orbital_last ? 4U : 5U) * 0x28U)
        throw std::runtime_error("Deuteros continued Research project selection unavailable");
    send(Kind::mouse_button_up, 266, first_y);
    // Restore the original final selection before Time. The completion
    // exercise uses cell 4 and the Production exercise uses cell 5.
    {
        send(Kind::mouse_motion, 266, second_y);
        send(Kind::mouse_button_down, 266, second_y);
        send(Kind::mouse_button_up, 266, second_y);
        state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_research_descriptor_service
            || state->native_research_descriptor_service->record != 0x19e54U + (orbital_last ? 5U : 4U) * 0x28U)
            throw std::runtime_error("Deuteros final Research project was not restored");
    }
    // The completion exercise starts in Time. Return through Earth City
    // and enter Time with a fresh press after the project selection.
    send(Kind::mouse_motion, 8, 64);
    send(Kind::mouse_button_down, 8, 64);
    send(Kind::mouse_button_up, 8, 64);
    send(Kind::mouse_motion, 32, 24);
    const auto completion_time = send(Kind::mouse_button_down, 32, 24);
    state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_callback_action_wait
        || state->native_callback_action_wait->host_event_count != completion_time.checkpoint.host_event_count
        || state->native_callback_action_wait->phase != DeuterosAmigaActionButtonPhase::waiting_release)
        throw std::runtime_error("Deuteros completion Time wait was not restored");
}

} // namespace eon::test
