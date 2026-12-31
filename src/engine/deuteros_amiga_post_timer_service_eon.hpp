#pragma once

#include "engine/deuteros_amiga_turn_post_timer_streams_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_ship_status_nested_eon.hpp"
#include "engine/deuteros_amiga_turn_post_timer_ship_status_return_eon.hpp"
#include "engine/deuteros_amiga_post_timer_empty_bitmap_draw_return_eon.hpp"
#include "engine/deuteros_amiga_post_timer_disk_identity_eon.hpp"
#include "engine/deuteros_amiga_post_timer_vblank_register_eon.hpp"
#include "engine/deuteros_amiga_post_timer_view_restore_copy_eon.hpp"
#include "engine/deuteros_amiga_post_timer_view_input_send_eon.hpp"
#include "engine/deuteros_amiga_post_timer_view_exec_cleanup_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_handoff_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_reset_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_superstate_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_userstate_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_add_port_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_open_device_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_dispatch_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_request_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_request_return_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_profile_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_load_request_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_load_return_eon.hpp"
#include "engine/deuteros_amiga_post_timer_bootstrap_main_handoff_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_entry_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_userstate_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_graphics_open_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_graphics_setup_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_load_view_eon.hpp"
#include "engine/deuteros_amiga_post_timer_main_display_prefix_eon.hpp"

namespace eon {

// Advance only the source-bound services for each saved timer index.
// Unhandled services retain their exact stopping address.
[[nodiscard]] inline DeuterosPostTimerEon advance_deuteros_post_timer_services(
    DeuterosPostTimerEon timer, const DeuterosAmigaGraphicsEonCheckpoint* display,
    NativeRuntimeMemory& memory, const DeuterosResearchMountedDiskEon* mounted = nullptr,
    DeuterosPostTimerVblankRegisterEon* registration = nullptr) {
    for (unsigned step = 0; step < 9 && timer.accepted
        && (timer.stop_before_address == 0x38d16 || timer.stop_before_address == 0x38e18); ++step) {
        if (timer.stop_before_address == 0x38e18) {
            const auto active = advance_deuteros_post_timer_active(timer, memory);
            if (!active.accepted) return timer;
            timer = active;
            if (timer.stop_before_address == 0x38e20) {
                if (!display) return timer;
                const auto rendered = render_deuteros_post_timer_streams(timer, *display, memory);
                if (!rendered.accepted) return timer;
                timer = resume_deuteros_post_timer_rendered(rendered, memory);
                continue;
            }
        }
        auto expired = timer.stop_before_address == 0x38e4a
            ? advance_deuteros_post_timer_active_empty_expiry(timer, memory)
            : advance_deuteros_post_timer_empty_expiry(timer, memory);
        if (!expired.accepted) expired = advance_deuteros_post_timer_ship_expiry(timer, memory);
        if (!expired.accepted) expired = advance_deuteros_post_timer_ship_gate(timer, memory);
        if (!expired.accepted) return timer;
        if (expired.stop_before_address == 0x3601a) {
            timer = expired;
            const auto prefix = advance_deuteros_post_ship_dispatch_prefix(expired, memory);
            if (!prefix.accepted) return timer;
            timer.stop_before_address = prefix.stop_before_address;
            auto group = advance_deuteros_post_ship_group(prefix, memory);
            if (!group.accepted) return timer;
            timer.stop_before_address = group.stop_before_address;
            if (group.stop_before_address == 0x36064) {
                auto counted = advance_deuteros_post_ship_counter(group, memory);
                if (!counted.accepted) return timer;
                timer.stop_before_address = counted.stop_before_address;
                if (counted.stop_before_address == 0x35c5c) {
                    counted = advance_deuteros_post_ship_group_reset(counted, memory);
                    if (!counted.accepted) return timer;
                    timer.stop_before_address = counted.stop_before_address;
                }
                if (counted.stop_before_address == 0x36078) {
                    const auto mapped = advance_deuteros_post_ship_mapping(counted, memory);
                    if (!mapped.accepted) return timer;
                    timer.stop_before_address = mapped.stop_before_address;
                    if (mapped.stop_before_address == 0x36210) {
                        const auto removed = advance_deuteros_post_ship_remove_prefix(mapped, memory);
                        if (!removed.accepted) return timer;
                        timer.stop_before_address = removed.stop_before_address;
                        const auto queued = advance_deuteros_post_ship_remove_queue(removed, memory);
                        if (queued.accepted) {
                            timer.stop_before_address = queued.stop_before_address;
                            const auto displayed = advance_deuteros_post_ship_remove_display(queued, memory);
                            if (displayed.accepted) {
                                timer.stop_before_address = displayed.stop_before_address;
                                const auto scan = advance_deuteros_post_ship_remove_scan(displayed, memory);
                                if (scan.accepted) {
                                    timer.stop_before_address = scan.stop_before_address;
                                    auto returned = scan;
                                    if (scan.stop_before_address == 0x36188) {
                                        returned = resume_deuteros_post_ship_remove_ignored(scan);
                                        if (!returned.accepted)
                                            returned = resume_deuteros_post_ship_remove_nested(scan, memory);
                                        if (returned.accepted) timer.stop_before_address = returned.stop_before_address;
                                    }
                                    if (returned.accepted && returned.stop_before_address == 0x36288) {
                                        const auto finished = finish_deuteros_post_ship_remove_scan(returned, memory);
                                        if (finished.accepted) {
                                            timer.stop_before_address = finished.stop_before_address;
                                            const auto resumed = return_deuteros_post_ship_remove(finished, memory);
                                            if (resumed.accepted) timer.stop_before_address = resumed.stop_before_address;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (timer.stop_before_address == 0x360fe) {
                auto ship = group;
                ship.stop_before_address = 0x360fe;
                auto scan = advance_deuteros_post_ship_status_scan(ship, memory);
                for (unsigned index = 0; scan.accepted && index <= 4; ++index) {
                    timer.stop_before_address = scan.stop_before_address;
                    if (scan.stop_before_address != 0x36188) break;
                    auto resumed = resume_deuteros_post_ship_status_scan_ignored(scan, memory);
                    if (!resumed.accepted)
                        resumed = resume_deuteros_post_ship_status_scan_nested(scan, memory);
                    if (!resumed.accepted) break;
                    scan = resumed;
                }
                if (scan.accepted && scan.stop_before_address == 0x36156) {
                    const auto finished = finish_deuteros_post_ship_status(scan, memory);
                    if (finished.accepted) {
                        timer.stop_before_address = finished.stop_before_address;
                        const auto returned = return_deuteros_post_ship_status(finished, memory);
                        if (returned.accepted) timer.stop_before_address = returned.stop_before_address;
                    }
                }
            }
            if (timer.stop_before_address == 0x38eb2) {
                const auto initialized = begin_deuteros_post_ship_reinitialize(timer, group, memory);
                if (initialized.accepted) {
                    timer.stop_before_address = initialized.stop_before_address;
                    const auto fields = finish_deuteros_post_ship_reinitialize_fields(initialized, memory);
                    if (fields.accepted) {
                        timer.stop_before_address = fields.stop_before_address;
                        const auto returned = return_deuteros_post_ship_reinitialize(fields, memory);
                        if (returned.accepted) {
                            timer = returned;
                            auto outer = fields;
                            outer.timer = returned; outer.stop_before_address = returned.stop_before_address;
                            const auto resumed = resume_deuteros_post_ship_reinitialize(outer, memory);
                            if (resumed.accepted) {
                                timer = resumed;
                                const auto initialized_timer = initialize_deuteros_post_ship_timer(timer, memory);
                                if (initialized_timer.accepted) {
                                    timer = initialized_timer;
                                    if (timer.stop_before_address == 0x38062) {
                                        const auto ui = advance_deuteros_post_timer_empty_bitmap_ui(timer, memory);
                                        if (ui.accepted) {
                                            timer = ui;
                                            const auto draw = draw_deuteros_post_timer_empty_bitmap(ui, memory);
                                            if (draw.accepted) {
                                                timer.stop_before_address = draw.stop_before_address;
                                                if (display) {
                                                    const auto image = draw_deuteros_post_timer_empty_bitmap_image(
                                                        draw, *display, memory);
                                                    if (image.accepted) {
                                                        const auto returned = return_deuteros_post_timer_empty_bitmap_draw(
                                                            image, memory);
                                                        if (returned.accepted) timer = returned;
                                                        else timer.stop_before_address = image.stop_before_address;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    const auto scan = resume_deuteros_post_ship_timer_scan(timer, memory);
                                    if (scan.accepted) {
                                        timer = scan;
                                        if (timer.stop_before_address == 0x38d16
                                            || timer.stop_before_address == 0x38e18) continue;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (timer.stop_before_address == 0x38062 && mounted) {
                const auto identity = advance_deuteros_post_timer_disk_identity(timer, *mounted, memory);
                if (identity.accepted) {
                    timer.stop_before_address = identity.stop_before_address;
                    if (identity.matched && display && registration
                        && registration->generation == display->generation) {
                        const auto registered = register_deuteros_post_timer_vblank(
                            identity, registration->generation, *display, memory);
                        if (registered.accepted) {
                            *registration = registered;
                            timer.stop_before_address = registered.stop_before_address;
                            const auto view = inspect_deuteros_post_timer_view_restore(registered, *display, memory);
                            if (view.accepted) {
                                timer.stop_before_address = view.stop_before_address;
                                if (view.restoration_required) {
                                    const auto copied = restore_deuteros_post_timer_view_copy(view, *mounted, memory);
                                    if (copied.accepted) {
                                        timer.stop_before_address = copied.stop_before_address;
                                        const auto restored_identity = identify_deuteros_restored_view_disk(
                                            copied, *mounted, memory);
                                        if (restored_identity.accepted) {
                                            timer.stop_before_address = restored_identity.stop_before_address;
                                            if (restored_identity.matched) {
                                                const auto restored_registration = register_deuteros_restored_view_vblank(
                                                    restored_identity, registration->generation, *display, memory);
                                                if (restored_registration.accepted) {
                                                    *registration = restored_registration;
                                                    timer.stop_before_address = restored_registration.stop_before_address;
                                                    const auto tail = copy_deuteros_restored_view_tail(
                                                        restored_registration, memory);
                                                    if (tail.accepted) {
                                                        timer.stop_before_address = tail.stop_before_address;
                                                        const auto block = read_deuteros_restored_view_disk_block(
                                                            tail, *mounted, memory);
                                                        if (block.accepted) {
                                                            timer.stop_before_address = block.stop_before_address;
                                                            const auto input = begin_deuteros_restored_view_input_remove(
                                                                block, memory);
                                                            if (input.accepted) {
                                                                timer.stop_before_address = input.stop_before_address;
                                                                const auto removed = resume_deuteros_restored_view_input_remove(
                                                                    input, registration->generation, memory);
                                                                if (removed.accepted) {
                                                                    registration->eon_input_remove_requested = true;
                                                                    timer.stop_before_address = removed.stop_before_address;
                                                                    const auto cleanup = cleanup_deuteros_restored_view_exec(
                                                                        removed, registration->generation, memory);
                                                                    if (cleanup.accepted) {
                                                                        registration->eon_view_cleanup_applied = true;
                                                                        timer.stop_before_address = cleanup.stop_before_address;
                                                                        // Continue through $38032/$38038 and $3803e.
                                                                        const auto checked = advance_deuteros_post_timer_disk_identity(
                                                                            timer, *mounted, memory, 0x38032);
                                                                        if (checked.accepted) {
                                                                            timer.stop_before_address = checked.stop_before_address;
                                                                            if (checked.matched) {
                                                                                const auto registered_again =
                                                                                    register_deuteros_post_timer_vblank(checked,
                                                                                        registration->generation, *display, memory);
                                                                                if (registered_again.accepted) {
                                                                                    *registration = registered_again;
                                                                                    registration->eon_input_remove_requested = true;
                                                                                    registration->eon_view_cleanup_applied = true;
                                                                                    timer.stop_before_address =
                                                                                        registered_again.stop_before_address;
                                                                                    const auto next_view =
                                                                                        inspect_deuteros_registered_view_restore(
                                                                                            registered_again, *display, memory);
                                                                                    if (next_view.accepted) {
                                                                                        timer.stop_before_address =
                                                                                            next_view.stop_before_address;
                                                                                        if (next_view.restoration_required) {
                                                                                            const auto next_copy =
                                                                                                restore_deuteros_post_timer_view_copy(
                                                                                                    next_view, *mounted, memory);
                                                                                            if (next_copy.accepted) {
                                                                                                timer.stop_before_address = next_copy.stop_before_address;
                                                                                                const auto next_identity = identify_deuteros_restored_view_disk(
                                                                                                    next_copy, *mounted, memory);
                                                                                                if (next_identity.accepted) {
                                                                                                    timer.stop_before_address = next_identity.stop_before_address;
                                                                                                    if (next_identity.matched) {
                                                                                                        const auto next_registration = register_deuteros_restored_view_vblank(
                                                                                                            next_identity, registration->generation, *display, memory);
                                                                                                        if (next_registration.accepted) {
                                                                                                            *registration = next_registration;
                                                                                                            timer.stop_before_address = next_registration.stop_before_address;
                                                                                                            const auto next_tail = copy_deuteros_restored_view_tail(next_registration, memory);
                                                                                                            if (next_tail.accepted) timer.stop_before_address = next_tail.stop_before_address;
                                                                                                        }
                                                                                                    }
                                                                                                }
                                                                                            }
                                                                                        } else {
                                                                                            const auto reload =
                                                                                                read_deuteros_restored_view_disk_block(
                                                                                                    tail, *mounted, memory, &next_view);
                                                                                            if (reload.accepted) {
                                                                                                timer.stop_before_address = reload.stop_before_address;
                                                                                                const auto next_input =
                                                                                                    begin_deuteros_restored_view_input_remove(reload, memory);
                                                                                                if (next_input.accepted) {
                                                                                                    timer.stop_before_address = next_input.stop_before_address;
                                                                                                    const auto next_removed = resume_deuteros_restored_view_input_remove(
                                                                                                        next_input, registration->generation, memory);
                                                                                                    if (next_removed.accepted) {
                                                                                                        timer.stop_before_address = next_removed.stop_before_address;
                                                                                                        const auto next_cleanup = cleanup_deuteros_restored_view_exec(
                                                                                                            next_removed, registration->generation, memory);
                                                                                                        if (next_cleanup.accepted) {
                                                                                                            timer.stop_before_address = next_cleanup.stop_before_address;
                                                                                                            const auto handoff = handoff_deuteros_restored_view_bootstrap(
                                                                                                                next_view, next_cleanup, registration->generation, memory);
                                                                                                            if (handoff.accepted) {
                                                                                                                timer.stop_before_address = handoff.stop_before_address;
                                                                                                                if (begin_deuteros_post_timer_bootstrap_reset(handoff, memory)) {
                                                                                                                    timer.stop_before_address = 0x1280a;
                                                                                                                    const auto super = advance_deuteros_post_timer_bootstrap_superstate(handoff, memory);
                                                                                                                    if (super.accepted) {
                                                                                                                        timer.stop_before_address = super.stop_before_address;
                                                                                                                        const auto user = advance_deuteros_post_timer_bootstrap_userstate(
                                                                                                                            handoff, super, memory);
                                                                                                                        if (user.accepted) {
                                                                                                                            timer.stop_before_address = user.stop_before_address;
                                                                                                                            const auto task = advance_deuteros_post_timer_bootstrap_find_task(handoff, user, memory);
                                                                                                                            if (task.accepted) {
                                                                                                                                timer.stop_before_address = task.stop_before_address;
                                                                                                                                const auto port = advance_deuteros_post_timer_bootstrap_add_port(handoff, task, memory);
                                                                                                                                if (port.accepted) {
                                                                                                                                    timer.stop_before_address = port.stop_before_address;
                                                                                                                                    const auto opened = advance_deuteros_post_timer_bootstrap_open_device(handoff, port, memory);
                                                                                                                                    if (opened.accepted) {
                                                                                                                                        timer.stop_before_address = opened.stop_before_address;
                                                                                                                                        const auto dispatch = advance_deuteros_post_timer_bootstrap_dispatch(handoff, opened, memory);
                                                                                                                                        if (dispatch.accepted) {
                                                                                                                                            timer.stop_before_address = dispatch.call;
                                                                                                                                            if (dispatch.target == 0x12932) {
                                                                                                                                                const auto request = prepare_deuteros_post_timer_bootstrap_request(handoff, dispatch, memory);
                                                                                                                                                if (request.accepted) {
                                                                                                                                                    timer.stop_before_address = request.stop_before_address;
                                                                                                                                                    const auto returned = resume_deuteros_post_timer_bootstrap_request(handoff, request, memory);
                                                                                                                                                    if (returned.accepted) {
                                                                                                                                                        timer.stop_before_address = returned.stop_before_address;
                                                                                                                                                        const auto profile = advance_deuteros_post_timer_bootstrap_profile(handoff, returned, memory);
                                                                                                                                                        if (profile.accepted) {
                                                                                                                                                            timer.stop_before_address = profile.stop_before_address;
                                                                                                                                                            const auto load = prepare_deuteros_post_timer_bootstrap_load(handoff, profile, memory);
                                                                                                                                                            if (load.accepted) {
                                                                                                                                                                timer.stop_before_address = load.stop_before_address;
                                                                                                                                                                const auto completed = complete_deuteros_post_timer_bootstrap_main_load(
                                                                                                                                                                    handoff, load, *mounted, memory);
                                                                                                                                                                if (completed.accepted) {
                                                                                                                                                                    timer.stop_before_address = completed.stop_before_address;
                                                                                                                                                                    const auto cleanup = advance_deuteros_post_timer_bootstrap_main_cleanup(handoff, completed, memory);
                                                                                                                                                                    if (cleanup.accepted) {
                                                                                                                                                                        timer.stop_before_address = cleanup.stop_before_address;
                                                                                                                                                                        const auto next = finish_deuteros_post_timer_bootstrap_main_cleanup(handoff, cleanup, memory);
                                                                                                                                                                        if (next.accepted) {
                                                                                                                                                                            timer.stop_before_address = next.stop_before_address;
                                                                                                                                                                            const auto entry = enter_deuteros_post_timer_main_stage(next, memory);
                                                                                                                                                                            if (entry.accepted) {
                                                                                                                                                                                timer.stop_before_address = entry.stop_before_address;
                                                                                                                                                                                const auto super = advance_deuteros_post_timer_main_superstate(entry, memory);
                                                                                                                                                                                if (super.accepted) {
                                                                                                                                                                                    timer.stop_before_address = super.stop_before_address;
                                                                                                                                                                                    const auto user = advance_deuteros_post_timer_main_userstate(entry, super, memory);
                                                                                                                                                                                    if (user.accepted) {
                                                                                                                                                                                        timer.stop_before_address = user.stop_before_address;
                                                                                                                                                                                        if (display) {
                                                                                                                                                                                            const auto graphics = advance_deuteros_post_timer_main_graphics_open(entry, user, *display, memory);
                                                                                                                                                                                            if (graphics.accepted) {
                                                                                                                                                                                                const auto setup = advance_deuteros_post_timer_main_graphics_setup(graphics, memory);
                                                                                                                                                                                                if (setup.accepted) {
                                                                                                                                                                                                    timer.stop_before_address = setup.stop_before_address;
                                                                                                                                                                                                    const auto view = advance_deuteros_post_timer_main_load_view(graphics, setup, *display, memory);
                                                                                                                                                                                                    if (view.accepted) timer.stop_before_address = view.stop_before_address;
                                                                                                                                                                                                                                                                                                                                                                                                        if (view.accepted) {
                                                                                                                                                                                                                                                                                                                                                                                                            const auto sound = advance_deuteros_post_timer_main_sound_stage(view, memory);
                                                                                                                                                                                                                                                                                                                                                                                                            if (sound.accepted) {
                                                                                                                                                                                                                                                                                                                                                                                                                timer.stop_before_address = sound.stop_before_address;
                                                                                                                                                                                                                                                                                                                                                                                                                const auto prefix = advance_deuteros_post_timer_main_display_prefix(sound, memory);
                                                                                                                                                                                                                                                                                                                                                                                                                if (prefix.accepted) timer.stop_before_address = prefix.stop_before_address;
                                                                                                                                                                                                                                                                                                                                                                                                            }
                                                                                                                                                                                                                                                                                                                                                                                                        }
                                                                                                                                                                                                }
                                                                                                                                                                                            }
                                                                                                                                                                                        }
                                                                                                                                                                                    }
                                                                                                                                                                                }
                                                                                                                                                                            }
                                                                                                                                                                        }
                                                                                                                                                                    }
                                                                                                                                                                }
                                                                                                                                                            }
                                                                                                                                                        }
                                                                                                                                                    }
                                                                                                                                                }
                                                                                                                                            }
                                                                                                                                        }
                                                                                                                                    }
                                                                                                                                }
                                                                                                                            }
                                                                                                                        }
                                                                                                                    }
                                                                                                                }
                                                                                                            }
                                                                                                        }
                                                                                                    }
                                                                                                }
                                                                                            }
                                                                                        }
                                                                                    }
                                                                                }
                                                                            }
                                                                        }
                                                                    }
                                                                }
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            return timer;
        }
        const auto resumed = resume_deuteros_post_timer_empty_expiry(expired, memory);
        if (!resumed.accepted) return expired;
        timer = resumed;
    }
    return timer;
}

} // namespace eon
