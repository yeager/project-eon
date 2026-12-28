
#pragma once

#include "engine/release_runtime.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// Original media is read in place. Only host input and virtual retrace/audio
// completion are supplied; no game memory, registers or pixels are injected.
#if defined(_MSC_VER)
__declspec(noinline)
#elif defined(__GNUC__)
__attribute__((noinline))
#endif
static void check_millennium_dos_mcga_map_live(
    const std::filesystem::path& root, bool verify_moon_dac = false) {
    using namespace eon;
    const auto releases=find_release_archives(root);
    const auto release=std::ranges::find_if(releases,[](const auto& r) {
        return r.sha256=="e6e7044b25877fdf8b10d16d2f395886d9957953144ae15ca630cda9cab2a123";
    });
    assert(release!=releases.end());
    ResolvedLaunchRequest launch;
    launch.release=*release; launch.request.game=Game::millennium; launch.request.platform=Platform::dos;
    launch.request.release_language="en"; launch.request.release_sha256=release->sha256;
    launch.request.dos_video_profile=MillenniumDosVideoProfilePreference::mcga;
    launch.request.dos_video_profile_explicit=true;
    ReleaseRuntimeCoordinator runtime;
    assert(runtime.acquire(launch));
    assert(runtime.observe_input(RuntimeInputObservation::ascii('0'))==RuntimeInputDisposition::boundary_reached);
    assert(runtime.tick_millennium_dos_compatibility_runner());
    assert(runtime.drive_millennium_dos_session(256).accepted);
    const auto title=runtime.millennium_dos_title_compatibility_checkpoint(); assert(title);
    for (unsigned tick=1;tick<=5;++tick) assert(runtime.tick_millennium_dos_title_mcga_retrace(title->generation,tick).accepted);
    assert(runtime.observe_input(RuntimeInputObservation::available_character())==RuntimeInputDisposition::boundary_reached);
    for (unsigned tick=6;tick<=10;++tick) assert(runtime.tick_millennium_dos_title_mcga_retrace(title->generation,tick).accepted);
    const auto glyphs=runtime.advance_millennium_dos_title_mcga_loading_string();
    if (!glyphs.accepted) throw std::runtime_error(glyphs.error);
    const auto restore=runtime.advance_millennium_dos_title_keyboard_vector_restore();
    if (!restore.accepted) throw std::runtime_error(restore.error);
    std::uint64_t retrace_tick=11;
    unsigned dac_updates=0;
    bool moon_status_drawn=false;
    const auto drive=[&]() {
        if (runtime.millennium_dos_sibm_sample_playback_active()) {
            const auto samples=runtime.render_millennium_dos_sibm_sample_audio(10000);
            assert(samples);
        }
        const auto before=runtime.millennium_dos_native_process_checkpoint();
        if (before && before->post_gx_sequence
            && before->post_gx_sequence->next_instruction==0x7750
            && before->post_gx_sequence->next_target==0x7d60)
            moon_status_drawn=true;
        if (before && before->state==MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_pending) {
            std::optional<MillenniumDosMcgaPresentationState> previous;
            unsigned count=0;
            const auto workspace=before->post_gx_mcga_workspace;
            if (verify_moon_dac) {
                assert(workspace);
                const auto memory=runtime.native_runtime_memory_checkpoint();
                previous=runtime.millennium_dos_mcga_presentation_state();
                assert(memory && previous);
                std::optional<unsigned> lo,hi;
                for (const auto& cell:memory->initialized_bytes) {
                    if (cell.location.address_space!=NativeRuntimeAddressSpace::dos_segmented
                        || cell.location.segment!=workspace->driver_segment) continue;
                    if (cell.location.offset==0xb5c) lo=cell.value;
                    if (cell.location.offset==0xb5d) hi=cell.value;
                }
                assert(lo && hi);
                count=*lo|(*hi<<8U);
                assert(count && count<=256);
            }
            const auto tick=runtime.tick_millennium_dos_title_mcga_retrace(title->generation,retrace_tick++);
            if (!tick.accepted) throw std::runtime_error(tick.error);
            if (verify_moon_dac) {
                const auto palette=runtime.millennium_dos_mcga_presentation_state();
                assert(palette && palette->native_dac_active);
                ++dac_updates;
                for (unsigned i=0;i<256;++i) {
                    const auto index=static_cast<std::uint8_t>(workspace->bx+i);
                    if (i<count) {
                        const auto color=palette->palette[index];
                        assert(color && !color->red && !color->green && !color->blue);
                    } else assert(palette->palette[index]==previous->palette[index]);
                }
            }
            return;
        }
        const auto result=runtime.drive_active_native_session(1);
        if (!result.accepted() || !result.error.empty()) throw std::runtime_error(
            "at "+std::to_string(before && before->post_gx_sequence?before->post_gx_sequence->next_instruction:0)+" "+result.error);
    };
    runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,0});
    unsigned polls=0; bool idle=false;
    for (unsigned i=0;i<8192 && !idle;++i) {
        const auto cp=runtime.millennium_dos_native_process_checkpoint();
        if (cp && cp->post_gx_sequence) {
            const auto ip=cp->post_gx_sequence->next_instruction;
            if (ip==0x760f && cp->post_gx_sequence->next_target==0x7610) { idle=true; break; }
            if (ip==0x7782 || ip==0x6fa2) {
                ++polls;
                if (polls<=2) assert(runtime.observe_millennium_dos_game_sdl_scan_code(0x39,polls==1).accepted);
                runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,static_cast<std::uint16_t>(polls==1?1:0)});
            }
        }
        drive();
    }
    if (!idle) {
        const auto stop=runtime.millennium_dos_native_process_checkpoint();
        const auto s=stop && stop->post_gx_sequence ? &*stop->post_gx_sequence : nullptr;
        throw std::runtime_error("No idle map: state="+std::to_string(stop?static_cast<int>(stop->state):-1)
            +" ip="+std::to_string(s?s->next_instruction:0)+" target="+std::to_string(s?s->next_target:0)
            +" phase="+std::to_string(s?s->status_panel_init_phase:0)+" polls="+std::to_string(polls));
    }
    const auto cp=runtime.millennium_dos_native_process_checkpoint();
    const auto memory=runtime.native_runtime_memory_checkpoint(); assert(cp && cp->post_gx_sequence && memory);
    const auto cs=cp->post_gx_sequence->game_segment;
    std::array<std::optional<std::uint8_t>,65536> bytes{};
    for (const auto& c:memory->initialized_bytes)
        if (c.location.address_space==NativeRuntimeAddressSpace::dos_segmented && c.location.segment==cs
            && c.location.offset<bytes.size()) bytes[c.location.offset]=c.value;
    const auto word=[&](unsigned at)->std::optional<unsigned> {
        if (at+1>=bytes.size() || !bytes[at] || !bytes[at+1]) return std::nullopt;
        return *bytes[at] | (static_cast<unsigned>(*bytes[at+1])<<8U);
    };
    std::vector<unsigned> rects;
    const auto add=[&](unsigned base,unsigned count) { for(unsigned i=0;i<count;++i) rects.push_back(base+8*i); };
    if (bytes[0xda3a]==0) add(0x2fbf,10);
    if (auto base=word(0x75a6)) add(*base,bytes[0x75a8].value_or(0));
    if (auto base=word(0x75ac)) add(*base,bytes[0x75ae].value_or(0));
    const auto contains=[&](unsigned a,unsigned x,unsigned y) {
        return a+7<bytes.size() && bytes[a] && bytes[a+1] && bytes[a+2] && bytes[a+3]
            && x>=*bytes[a] && x<*bytes[a+1] && y>=*bytes[a+2] && y<*bytes[a+3];
    };
    if (verify_moon_dac) {
        // Select the global Moon Base icon through the owned mouse bounds.
        // The position is a host coordinate, not a game-memory write.
        const auto refresh=[&]() {
            const auto memory=runtime.native_runtime_memory_checkpoint(); assert(memory);
            bytes.fill(std::nullopt);
            for (const auto& cell:memory->initialized_bytes)
                if (cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment==cs && cell.location.offset<bytes.size())
                    bytes[cell.location.offset]=cell.value;
        };
        MillenniumDosMouseState base{16,18,0};
        runtime.set_millennium_dos_mouse_state(base);
        bool hovered=false;
        for (unsigned i=0;i<4096 && !hovered;++i) {
            drive();
            const auto current=runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence
                || current->post_gx_sequence->next_instruction!=0x760f) continue;
            refresh();
            hovered=word(0x07da)==base.x/2U && word(0x07dc)==base.y && bytes[0x75a9]==0x30;
        }
        if (!hovered) throw std::runtime_error("Moon Base hover not reached");
        base.buttons=1; runtime.set_millennium_dos_mouse_state(base);
        bool selected=false,released=false,returned=false;
        for (unsigned i=0;i<4096 && !returned;++i) {
            drive();
            const auto current=runtime.millennium_dos_native_process_checkpoint();
            if (!current || !current->post_gx_sequence) continue;
            const auto& q=*current->post_gx_sequence;
            moon_status_drawn |= selected && q.next_instruction==0x7750 && q.next_target==0x7d60;
            selected |= q.next_instruction==0x76e8 && q.next_target==0x6f9a;
            if (selected && q.next_instruction==0x7782) {
                base.buttons=0; runtime.set_millennium_dos_mouse_state(base); released=true;
            }
            returned=released && q.next_instruction==0xd3d8;
        }
        if (!returned || !moon_status_drawn || !dac_updates)
            throw std::runtime_error("Moon Base return/status/DAC not reached");
        refresh();
        if (word(0x75a6)!=0x300f || bytes[0x75a8]!=7)
            throw std::runtime_error("Moon Base hit table not installed");
        return;
    }
    std::optional<MillenniumDosMouseState> point;
    for (auto at:rects) if (word(at+6)==0x79fa) {
        for(unsigned y=8;y<=0xbc && !point;++y) for(unsigned x=0;x<80 && !point;++x) {
            if (x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)
                || !contains(at,x,y)) continue;
            const auto first=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
            if(first!=rects.end() && *first==at) point=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8),static_cast<std::uint16_t>(y),0};
        }
    }
    if (!point) {
        std::cerr<<"map rectangles "<<rects.size()<<"\n";
        for (auto at:rects) std::cerr<<std::hex<<at<<":"<<word(at+6).value_or(0)<<" ";
        std::cerr<<std::dec<<"\n";
        throw std::runtime_error("Map hit rectangle not reachable");
    }
    runtime.set_millennium_dos_mouse_state(*point);
    bool hovered=false,selected=false,returned=false;
    for(unsigned i=0;i<1024 && !returned;++i) {
        drive();
        const auto current=runtime.millennium_dos_native_process_checkpoint();
        if (!current || !current->post_gx_sequence) continue;
        const auto& s=*current->post_gx_sequence;
        if (!hovered && s.next_instruction==0x760f) {
            const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
            unsigned action=0;
            for(const auto& c:m->initialized_bytes) {
                if(c.location.address_space==NativeRuntimeAddressSpace::dos_segmented && c.location.segment==cs) {
                    if(c.location.offset==0x75aa) action=(action&0xff00)|c.value;
                    else if(c.location.offset==0x75ab) action=(action&255)|(c.value<<8);
                }
            }
            if (action==0x79fa) { hovered=true; point->buttons=1; runtime.set_millennium_dos_mouse_state(*point); }
        }
        if (hovered && s.next_instruction==0x76e8 && s.next_target==0x79fa) {
            selected=true; point->buttons=0; runtime.set_millennium_dos_mouse_state(*point);
        }
        returned=selected && s.next_instruction==0x760f && s.next_target==0x7610;
    }
    if (!returned) {
        const auto stop=runtime.millennium_dos_native_process_checkpoint();
        const auto s=stop && stop->post_gx_sequence ? &*stop->post_gx_sequence : nullptr;
        throw std::runtime_error("Object did not return: hovered="+std::to_string(hovered)
            +" selected="+std::to_string(selected)+" ip="+std::to_string(s?s->next_instruction:0)
            +" target="+std::to_string(s?s->next_target:0)+" cx="+std::to_string(s?s->cx:0));
    }
}
