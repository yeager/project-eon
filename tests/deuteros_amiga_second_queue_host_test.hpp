#pragma once
#include "engine/runtime_host.hpp"
#include <algorithm>
#include <stdexcept>

namespace eon::test {
inline void check_second_training_queue(RuntimeHost& host) {
    using Kind = DeuterosAmigaInputDeviceEonHostEventKind;
    const auto send = [&](Kind kind, std::uint16_t x, std::uint16_t y) {
        const auto r = host.observe_deuteros_amiga_sdl_input_event({kind, 0,
            static_cast<std::uint8_t>(kind == Kind::mouse_motion ? 0 : 1),
            static_cast<std::uint16_t>(kind == Kind::mouse_button_down ? 0x4000 : 0), x, y, false});
        if (!r.accepted || r.title_hit_selection_boundary)
            throw std::runtime_error("Second Training input " + std::to_string(static_cast<unsigned>(kind))
                + " at " + std::to_string(x) + "," + std::to_string(y) + ": "
                + r.title_hit_selection_boundary.value_or(r.error));
    };
    const auto word = [&](std::uint32_t at) {
        const auto snap = host.native_runtime_memory_checkpoint();
        if (!snap) throw std::runtime_error("Second Training memory unavailable");
        const auto byte = [&](std::uint32_t address) {
            const NativeRuntimeLocation loc{NativeRuntimeAddressSpace::linear, std::nullopt, address};
            const auto it = std::lower_bound(snap->initialized_bytes.begin(), snap->initialized_bytes.end(), loc,
                [](const auto& cell, const auto& key) { return cell.location < key; });
            if (it == snap->initialized_bytes.end() || it->location != loc)
                throw std::runtime_error("Second Training byte unavailable");
            return static_cast<unsigned>(it->value);
        };
        return byte(at) * 256U + byte(at + 1U);
    };
    send(Kind::mouse_motion, 32, 136);
    send(Kind::mouse_button_down, 32, 136);
    const auto training = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!training || !training->native_training_entry)
        throw std::runtime_error("Second Training entry unavailable");
    const auto generation = training->native_training_entry->generation;
    send(Kind::mouse_button_up, 32, 136);
    const auto first = word(0x19d5a), second = word(0x19d5c);
    send(Kind::mouse_motion, 215, 122);
    send(Kind::mouse_button_down, 215, 122);
    send(Kind::mouse_button_up, 215, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second + 1U)
        throw std::runtime_error("Second Training input changed the wrong queue");
    send(Kind::mouse_motion, 198, 122);
    send(Kind::mouse_button_down, 198, 122);
    send(Kind::mouse_button_up, 198, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second)
        throw std::runtime_error("Second Training decrement changed the wrong queue");
    send(Kind::mouse_motion, 215, 122);
    send(Kind::mouse_button_down, 215, 122);
    send(Kind::mouse_button_up, 215, 122);
    if (word(0x19d5a) != first || word(0x19d5c) != second + 1U)
        throw std::runtime_error("Second Training increment did not restore the queue");
    send(Kind::mouse_motion, 32, 72);
    send(Kind::mouse_button_down, 32, 72);
    send(Kind::mouse_button_up, 32, 72);
    {
        const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        if (!state || !state->native_earth_city_input_gate || !state->native_earth_city_released_selector)
            throw std::runtime_error("Second Training City released gate unavailable");
    }
    send(Kind::mouse_motion, 32, 24);
    send(Kind::mouse_button_down, 32, 24);
    send(Kind::mouse_button_up, 32, 24);
    for (unsigned turn = 0; turn < 64 && !word(0x19dc6); ++turn) {
        for (unsigned pulse = 0; pulse < 64; ++pulse) {
            const auto tick = host.tick_deuteros_amiga_vblank(generation);
            if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
                throw std::runtime_error("Second Training VBL: " + tick.error);
        }
        if (!word(0x19dc6)) {
            send(Kind::mouse_motion, 32, 24);
            send(Kind::mouse_button_down, 32, 24);
            send(Kind::mouse_button_up, 32, 24);
        }
    }
    if (!word(0x19dc6) || word(0x19dfc))
        throw std::runtime_error("Second Training did not allocate its selected team");
    const auto team = word(0x19dc6);
    for (unsigned click = 0; click < 2; ++click) {
        send(Kind::mouse_motion, 8, 64);
        send(Kind::mouse_button_down, 8, 64);
        send(Kind::mouse_button_up, 8, 64);
    }
    send(Kind::mouse_motion, 32, 96);
    send(Kind::mouse_button_down, 32, 96);
    send(Kind::mouse_button_up, 32, 96);
    {
        const auto state = host.deuteros_amiga_title_dependency_chain_checkpoint();
        const auto layout = state ? state->native_production_status_layout_return : std::nullopt;
        if (!state || !state->native_production_entry || !state->native_earth_city_input_gate || !layout)
            throw std::runtime_error("Production entry team=" + std::to_string(team)
            + " record=" + std::to_string(word(0x197c2))
            + " next=" + std::to_string(word(0x197c4))
            + " table1=" + std::to_string(word(0x1c484))
            + " mode=" + std::to_string(word(0x22d34))
            + " ptrlo=" + std::to_string(word(0x19d20))
            + " descriptorlo=" + std::to_string(word(0x222b4))
            + " entry=" + std::to_string(state && state->native_production_entry.has_value())
            + " third=" + std::to_string(state && state->native_production_third_view.has_value())
            + " layout=" + (layout ? std::to_string(static_cast<unsigned>(layout->branch)) : "missing")
            + " status=" + (layout ? std::to_string(layout->status_word) : "missing")
            + " descriptor=" + (layout ? std::to_string(layout->descriptor) : "missing"));
        const auto translator = Translator::from_language("sv");
        const auto surface = host.deuteros_amiga_localized_initializer_title_surface("sv", translator);
        if (!surface || !std::ranges::any_of(surface->text_overlays, [&](const auto& overlay) {
            return overlay.utf8 == translator.translate("Apprentice");
        })) throw std::runtime_error("Production apprentice localization missing");
        const bool german_source = word(0x1c5da) == 0x0d22;
        const auto other_language = german_source ? "en" : "de";
        const auto other_translator = Translator::from_language(other_language);
        const auto other_surface = host.deuteros_amiga_localized_initializer_title_surface(other_language, other_translator);
        const auto other_label = german_source ? "Apprentice" : "Lehrling";
        if (!other_surface || !std::ranges::any_of(other_surface->text_overlays, [&](const auto& overlay) {
            return overlay.utf8 == other_label;
        })) throw std::runtime_error("Production apprentice cross-language localization missing");
    }
    send(Kind::mouse_motion, 170, 165);
    const auto click = host.observe_deuteros_amiga_sdl_input_event({Kind::mouse_button_down, 0, 1, 0x4000, 170, 165, false});
    const auto bays = (word(0x19d2c) << 16U) | word(0x19d2e);
    if (!click.accepted || click.title_hit_selection_boundary
        || word(0x19dc6) || word(bays) != team)
        throw std::runtime_error("Production team transfer failed: "
            + click.title_hit_selection_boundary.value_or(click.error)
            + " bays=" + std::to_string(bays));
    const auto redrawn = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!redrawn || !redrawn->native_production_status_layout_return
        || redrawn->native_production_status_layout_return->branch
            != DeuterosAmigaProductionStatusLayoutBranchEon::empty
        || !redrawn->native_earth_city_input_gate)
        throw std::runtime_error("Production transfer failed to redraw and resume");
    send(Kind::mouse_button_up, 170, 165);
    send(Kind::mouse_motion, 32, 24);
    const auto motion = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!motion || !motion->native_earth_city_hover
        || motion->native_earth_city_hover->selection.dispatch_target != 0x23f60)
        throw std::runtime_error("Production transfer to Time hover unavailable");
    send(Kind::mouse_button_down, 32, 24);
    const auto time = host.deuteros_amiga_title_dependency_chain_checkpoint();
    if (!time || !time->native_callback_action_wait || time->native_production_entry)
        throw std::runtime_error("Production transfer to Time unavailable");
    send(Kind::mouse_button_up, 32, 24);
    const auto tick = host.tick_deuteros_amiga_vblank(generation);
    if (tick.status != DeuterosAmigaVblankTickStatus::tick_applied)
        throw std::runtime_error("Production transfer to Time VBL: " + tick.error);
}
}
