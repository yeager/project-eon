#pragma once

#include "engine/runtime_host.hpp"
#include "i18n.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace eon::test {

// Continue the genuine Amiga session after the continuous Research test.
inline void check_deuteros_amiga_research_completion_host(RuntimeHost& host, bool research_reentry = false) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!state || !state->native_callback_action_wait)
        throw std::runtime_error("Deuteros completion lacks the Time input wait");
    const auto generation = state->native_callback_action_wait->generation;
    const auto word_at = [&host](std::uint32_t address) {
        const auto snapshot = host.native_runtime_memory_checkpoint();
        if (!snapshot) throw std::runtime_error("Deuteros completion memory unavailable");
        const auto byte = [&](std::uint32_t at) {
            const NativeRuntimeLocation location{NativeRuntimeAddressSpace::linear, std::nullopt, at};
            const auto& cells = snapshot->initialized_bytes;
            const auto found = std::lower_bound(cells.begin(), cells.end(), location,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (found == cells.end() || found->location != location)
                throw std::runtime_error("Deuteros completion memory word is unowned");
            return static_cast<unsigned>(found->value);
        };
        return (byte(address) << 8U) | byte(address + 1U);
    };
    const auto translator = Translator::from_language("sv");
    bool near_completion = false, localized_completion = false;
    const auto check_localization = [&] {
        if (!near_completion || localized_completion) return;
        const auto current = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!current || !current->native_research_descriptor_service) return;
        const auto& descriptor = *current->native_research_descriptor_service;
        if (!descriptor.accepted || !descriptor.localized.id.starts_with(
                "deuteros.amiga.research.completed-hydrogen-methanol-fuel")) return;
        if ((descriptor.stop_before_address != 0x25410 && descriptor.stop_before_address != 0x25178
                && descriptor.stop_before_address != 0x252c6) || !current->native_research_named_team_status
            || !current->native_research_named_team_status->accepted)
            throw std::runtime_error("Deuteros completed Research receipts unavailable");
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        if (!surface) throw std::runtime_error("Deuteros completed Research surface unavailable");
        for (const auto label : {"Hydrogen Methanol Fuel", "Hydrogen", "Methane"}) {
            const auto translated = translator.translate(label);
            if (!std::ranges::any_of(surface->text_overlays, [&](const auto& overlay) {
                    return overlay.utf8 == translated;
                }))
                throw std::runtime_error(std::string("Deuteros completed Research translation missing: ") + label);
        }
        localized_completion = true;
    };
    const auto send = [&](Kind kind, std::uint16_t x, std::uint16_t y) {
        const auto result = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!result.accepted || result.title_hit_selection_boundary)
            throw std::runtime_error("Deuteros completion input " + std::to_string(static_cast<unsigned>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + result.title_hit_selection_boundary.value_or(result.error));
        check_localization();
    };
    const auto initial_stock = word_at(0x19da2);
    unsigned turn = 0;
    for (; turn < 700; ++turn) {
        const auto progress = word_at(0x19ef6) >> 8U;
        if (progress >= 100U) break;
        near_completion |= progress >= 89U;
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        send(Kind::mouse_button_up, 32, 24);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Deuteros completion VBL: " + tick.error);
        }
        check_localization();
    }
    // Release Time, then open the completed project to check its displayed
    // detail and localized labels.
    send(Kind::mouse_button_up, 32, 24);
    check_localization();
    if (!localized_completion) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        send(Kind::mouse_button_up, 64, 136);
        send(Kind::mouse_motion, 266, 52);
        send(Kind::mouse_button_down, 266, 52);
        check_localization();
        send(Kind::mouse_button_up, 266, 52);
    }
    if (turn == 700 || (word_at(0x19ef6) >> 8U) < 100U || word_at(0x19da2) <= initial_stock
        || word_at(0x416ec) != 0x52 || !localized_completion)
        throw std::runtime_error("Deuteros Research completion unavailable: turns=" + std::to_string(turn)
            + " progress=" + std::to_string(word_at(0x19ef6) >> 8U)
            + " stock=" + std::to_string(initial_stock) + "/" + std::to_string(word_at(0x19da2))
            + " sprite=" + std::to_string(word_at(0x416ec))
            + " localized=" + std::to_string(localized_completion));
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    const auto production = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!production || !production->native_production_entry)
        throw std::runtime_error("Deuteros Production after Research completion unavailable");
    send(Kind::mouse_button_up, 32, 96);
    const auto check_overlay = [&](const std::string& expected) {
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& text) {
            return text.utf8 == expected;
        })) throw std::runtime_error("Deuteros Production translation missing: " + expected);
    };
    send(Kind::mouse_motion, 160, 157);
    check_overlay("Skicka team till dockan");
    send(Kind::mouse_button_down, 160, 157);
    if (word_at(0x19dc6) != 0 || word_at(0x19e0a) != 2 || word_at(0x19e4a) != 0)
        throw std::runtime_error("Deuteros Production did not transfer team 2 to the first free bay");
    const auto clicked = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!clicked || !clicked->native_earth_city_input_gate
        || clicked->native_earth_city_input_gate->boundary != DeuterosAmigaEarthCityInputBoundary::waiting_for_release
        || word_at(0x1ffd8) >> 8U != 0)
        throw std::runtime_error("Deuteros Production click did not reach its release wait");
    send(Kind::mouse_button_up, 160, 157);
    if (!research_reentry) {
        send(Kind::mouse_motion, 32, 24);
        const auto motion = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!motion || !motion->native_earth_city_dispatch || !motion->native_earth_city_hover
            || motion->native_earth_city_hover->selection.dispatch_target != 0x23f60)
            throw std::runtime_error("Deuteros Production navigation did not select Time");
        send(Kind::mouse_button_down, 32, 24);
        const auto time = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!time || !time->native_callback_action_wait || time->native_production_entry)
            throw std::runtime_error("Deuteros Production to Time navigation unavailable");
        send(Kind::mouse_button_up, 32, 24);
        const auto tick = host.tick_deuteros_amiga_vblank(generation);
        if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
            throw std::runtime_error("Deuteros Production to Time VBL unavailable: " + tick.error);
        return;
    }
    send(Kind::mouse_motion, 64, 136);
    const auto motion = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!motion || !motion->native_earth_city_dispatch || !motion->native_earth_city_hover)
        throw std::runtime_error(std::string("Production navigation motion: dispatch=")
            + (motion && motion->native_earth_city_dispatch ? "yes" : "no") + " hover="
            + (motion && motion->native_earth_city_hover ? "yes" : "no"));
    if (motion->native_earth_city_hover->selection.selector_index != 16)
        throw std::runtime_error("Deuteros Production navigation did not select Research");
    send(Kind::mouse_button_down, 64, 136);
    const auto research = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!research || !research->native_research_entry || !research->native_research_input_wait
        || !research->native_research_action_return || !research->native_research_named_team_status
        || research->native_production_entry || word_at(0x1c5da) != 0x0d22)
        throw std::runtime_error(std::string("Deuteros completed Research reentry: entry=")
            + (research && research->native_research_entry ? "yes" : "no") + " wait="
            + (research && research->native_research_input_wait ? "yes" : "no") + " action="
            + (research && research->native_research_action_return ? "yes" : "no") + " named="
            + (research && research->native_research_named_team_status ? "yes" : "no") + " production="
            + (research && research->native_production_entry ? "yes" : "no"));
    check_overlay(std::string(translator.translate("Hydrogen")));
    check_overlay(std::string(translator.translate("Methane")));
    send(Kind::mouse_button_up, 64, 136);
    send(Kind::mouse_motion, 266, 68);
    const auto grid = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!grid || !grid->native_research_descriptor_motion || grid->native_research_descriptor_motion->hit.cell != 6)
        throw std::runtime_error("Deuteros completed Research reentry grid unavailable");
    // Both shuttle components are initially available. Select and advance
    // them through the same live controls used by the player.
    for (unsigned item : {3U, 4U}) {
        const auto y = static_cast<std::uint16_t>(20U + (item - 1U) * 8U);
        send(Kind::mouse_motion, 266, y);
        auto selection = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!selection || !selection->native_research_descriptor_motion
            || selection->native_research_descriptor_motion->hit.cell != item - 1U)
            throw std::runtime_error("Deuteros shuttle Research grid differs");
        send(Kind::mouse_button_down, 266, y);
        selection = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!selection || !selection->native_research_descriptor_service
            || !selection->native_research_descriptor_service->accepted)
            throw std::runtime_error("Deuteros shuttle Research selection unavailable: "
                + (selection && selection->native_research_descriptor_service
                    ? selection->native_research_descriptor_service->error : std::string("no receipt")));
        send(Kind::mouse_button_up, 266, y);
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
        send(Kind::mouse_motion, 32, 24);
        send(Kind::mouse_button_down, 32, 24);
        selection = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!selection || !selection->native_callback_action_wait)
            throw std::runtime_error("Deuteros shuttle Research Time unavailable");
        unsigned turns = 0;
        const auto progress_address = 0x19e56U + (item - 1U) * 0x28U;
        for (; turns < 700 && (word_at(progress_address) >> 8U) < 100U; ++turns) {
            for (unsigned pulse = 0; pulse < 64; ++pulse) {
                const auto tick = host.tick_deuteros_amiga_vblank(generation);
                if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                    throw std::runtime_error("Deuteros shuttle Research VBL: " + tick.error);
            }
            if ((word_at(progress_address) >> 8U) >= 100U) break;
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
        }
        if ((word_at(progress_address) >> 8U) < 100U)
            throw std::runtime_error("Deuteros shuttle Research did not complete: " + std::to_string(item));
        send(Kind::mouse_button_up, 32, 24);
        for (unsigned click = 0; click < 2; ++click) {
            send(Kind::mouse_motion, 8, 64);
            send(Kind::mouse_button_down, 8, 64);
            send(Kind::mouse_button_up, 8, 64);
        }
        send(Kind::mouse_motion, 64, 136);
        send(Kind::mouse_button_down, 64, 136);
        selection = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!selection || !selection->native_research_entry)
            throw std::runtime_error("Deuteros shuttle Research reentry unavailable");
        send(Kind::mouse_button_up, 64, 136);
    }
    // Both completed shuttle components must be available on the actual
    // Production grid. Hover each cell and verify the localized label.
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    auto production_entry = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!production_entry || !production_entry->native_production_entry)
        throw std::runtime_error("Deuteros shuttle Production entry unavailable");
    send(Kind::mouse_button_up, 32, 96);
    for (unsigned item : {3U, 4U}) {
        unsigned cell = 0;
        for (; cell < 32U && word_at(0x19e12U + cell * 2U) != item; ++cell) {}
        if (cell == 32U) throw std::runtime_error("Deuteros shuttle Production cell unavailable");
        const auto x = static_cast<std::uint16_t>(266U + (cell / 16U) * 16U);
        const auto y = static_cast<std::uint16_t>(12U + (cell % 16U) * 8U);
        send(Kind::mouse_motion, x, y);
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        const auto expected = translator.translate(item == 3U ? "Shuttle Chassis" : "Shuttle Drive Unit");
        if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& overlay) {
                return overlay.utf8 == expected;
            }))
            throw std::runtime_error("Deuteros shuttle Production label unavailable: " + std::to_string(item));
    }
}

} // namespace eon::test
