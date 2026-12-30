
#pragma once

#include "engine/release_runtime.hpp"
#include "engine/standard_pc_int1c_delivery_clock.hpp"
#include "i18n.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdlib>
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
    const std::filesystem::path& root, bool verify_moon_dac = false, bool verify_research = false) {
    std::fprintf(stderr,"Entered map verify=%d\n",verify_research);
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
    bool hidden_cursor_move=false;
    unsigned dac_updates=0;
    bool moon_status_drawn=false;
    const auto drive=[&]() {
        if (runtime.millennium_dos_sibm_sample_playback_active()) {
            const auto samples=runtime.render_millennium_dos_sibm_sample_audio(10000);
            assert(samples);
        }
        const auto before=runtime.millennium_dos_native_process_checkpoint();
        if (verify_research && before && before->post_gx_sequence
            && before->post_gx_sequence->next_instruction==0x0ecd) {
            const auto segment=before->post_gx_sequence->game_segment;
            const auto cursor_visible=[&]() -> std::optional<unsigned> {
                const auto memory=runtime.native_runtime_memory_checkpoint(); assert(memory);
                for (const auto& cell:memory->initialized_bytes)
                    if (cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                        && cell.location.segment==segment && cell.location.offset==0x07d8) return cell.value;
                return std::nullopt;
            };
            const bool hidden=cursor_visible()==0;
            const auto step=runtime.drive_active_native_session(1);
            if (!step.accepted() || !step.error.empty()) throw std::runtime_error(step.error);
            if (hidden) {
                assert(cursor_visible()==0);
                const auto after=runtime.millennium_dos_native_process_checkpoint();
                assert(after && after->post_gx_sequence && after->post_gx_sequence->next_instruction==0xd3d2);
                hidden_cursor_move=true;
            }
            return;
        }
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
        if (!result.accepted() || !result.error.empty()) {
            if (before && before->post_gx_sequence) {
                const auto& q=*before->post_gx_sequence;
                std::cerr << "MCGA stop ip=" << std::hex << q.next_instruction << " target=" << q.next_target
                    << " cx=" << q.cx << " navigation=" << q.map_navigation << " video=" << q.status_action_video
                    << " owned=" << q.eon_owned << std::dec << '\n';
                const auto memory=runtime.native_runtime_memory_checkpoint();
                if (memory) for (const auto& cell:memory->initialized_bytes)
                    if (cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                        && cell.location.segment==q.game_segment
                        && (cell.location.offset==0x6e98 || cell.location.offset==0x6f98 || cell.location.offset==0x6f99
                            || cell.location.offset==0xda13 || cell.location.offset==0x07d8
                            || cell.location.offset==0x75aa || cell.location.offset==0x75ab
                            || cell.location.offset==0xda06 || cell.location.offset==0xda0a
                            || cell.location.offset==0xda09 || cell.location.offset==0xda39
                            || cell.location.offset==0xa19e || cell.location.offset==0xa19f
                            || cell.location.offset==0x6e2f || (cell.location.offset>=0xdb4b && cell.location.offset<=0xdb4e)))
                        std::cerr << "MCGA byte " << std::hex << cell.location.offset << "="
                            << unsigned(cell.value) << std::dec << '\n';
            }
            throw std::runtime_error(
                "at "+std::to_string(before && before->post_gx_sequence?before->post_gx_sequence->next_instruction:0)+" "+result.error);
        }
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
    if (verify_research) {
        const auto refresh=[&]() {
            const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
            bytes.fill(std::nullopt);
            for(const auto& c:m->initialized_bytes)
                if(c.location.address_space==NativeRuntimeAddressSpace::dos_segmented && c.location.segment==cs
                    && c.location.offset<bytes.size()) bytes[c.location.offset]=c.value;
            rects.clear();
            const auto add=[&](unsigned base,unsigned count) {
                for(unsigned i=0;i<count && base+8*i+7<bytes.size();++i) rects.push_back(base+8*i);
            };
            if(bytes[0xda3a]==0) add(0x2fbf,10);
            if(auto base=word(0x75a6)) add(*base,bytes[0x75a8].value_or(0));
            if(auto base=word(0x75ac)) add(*base,bytes[0x75ae].value_or(0));
        };
        const auto hover=[&](MillenniumDosMouseState p,unsigned action) {
            runtime.set_millennium_dos_mouse_state(p);
            for(unsigned i=0;i<128;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence || c->post_gx_sequence->next_instruction!=0x760f) continue;
                refresh();
                if(word(0x07da)==p.x/2U && word(0x07dc)==p.y && bytes[0x75a9]==action) return;
            }
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            const auto q=c && c->post_gx_sequence? &*c->post_gx_sequence:nullptr;
            throw std::runtime_error("MCGA hover not reached action="+std::to_string(action)
                +" pos="+std::to_string(p.x)+"/"+std::to_string(p.y)
                +" ip="+std::to_string(q?q->next_instruction:0)+" target="+std::to_string(q?q->next_target:0)
                +" drawn="+std::to_string(word(0x07da).value_or(0))+"/"+std::to_string(word(0x07dc).value_or(0))
                +" action="+std::to_string(bytes[0x75a9].value_or(0)));
        };
        const auto click=[&](MillenniumDosMouseState p,unsigned action,unsigned target,unsigned stop) {
            hover(p,action);
            p.buttons=1; runtime.set_millennium_dos_mouse_state(p);
            bool selected=false,released=false;
            for(unsigned i=0;i<8192;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                selected |= q.next_instruction==0x76e8 && q.next_target==target;
                if(selected && !released && ((target==0x7e42 && q.next_instruction==0x76e8)
                    || q.next_instruction==0x7782 || q.next_instruction==0x76e9)) {
                    p.buttons=0; runtime.set_millennium_dos_mouse_state(p); released=true;
                }
                if(selected && released && q.next_instruction==stop) return;
            }
            throw std::runtime_error("MCGA click did not reach caller");
        };
        if (std::getenv("EON_TEST_MCGA_INDUSTRY_PANEL") || std::getenv("EON_TEST_MCGA_COLONY")) {
            std::optional<MillenniumDosMouseState> point;
            unsigned action=0;
            for(unsigned y=8;y<188 && !point;++y) for(unsigned x=0;x<80 && !point;++x) {
                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                if(hit!=rects.end() && word(*hit+6)==0x7521) {
                    point=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                    action=bytes[*hit+4].value_or(0);
                }
            }
            if(!point || !action) throw std::runtime_error("MCGA industry input is unreachable");
            hover(*point,action);
            point->buttons=1; runtime.set_millennium_dos_mouse_state(*point);
            bool selected=false, saved=false, drawn=false;
            std::vector<std::optional<std::uint8_t>> before(0xbe00);
            for(unsigned i=0;i<8192 && !drawn;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                if(!selected && q.next_instruction==0x76e8 && q.next_target==0x7521) {
                    selected=true; point->buttons=0; runtime.set_millennium_dos_mouse_state(*point);
                }
                if(selected && q.next_instruction==0x752e && q.next_target==0x4d2c) {
                    const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
                    for(const auto& cell:m->initialized_bytes)
                        if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                            && cell.location.segment==0xa000 && cell.location.offset>=0x2d00
                            && cell.location.offset<0xeb00) before[cell.location.offset-0x2d00]=cell.value;
                    saved=true;
                }
                drawn=saved && q.next_instruction==0x7534 && q.next_target==0x073c;
            }
            if(!drawn) throw std::runtime_error("MCGA industry rectangle did not return");
            refresh();
            const auto offset=word(0x10a), segment=word(0x10c);
            const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
            if(!offset || !segment || *offset>0x4200) throw std::runtime_error("MCGA industry buffer detached");
            std::vector<std::optional<std::uint8_t>> buffer(0xbe00);
            bool changed=false;
            for(const auto& cell:m->initialized_bytes) {
                const auto& loc=cell.location;
                if(loc.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                if(loc.segment==*segment && loc.offset>=*offset && loc.offset<*offset+0xbe00)
                    buffer[loc.offset-*offset]=cell.value;
                if(loc.segment==0xa000 && loc.offset>=0x2d00 && loc.offset<0xeb00
                    && before[loc.offset-0x2d00] && *before[loc.offset-0x2d00]!=cell.value) changed=true;
            }
            if(!changed || buffer!=before || std::ranges::any_of(before,[](const auto& v){return !v;}))
                throw std::runtime_error("MCGA industry screen copy or rectangle differs");
            unsigned seen=0;
            bool waiting=false, released=false, restored=false, returned=false;
            for(unsigned i=0;i<8192 && !returned;++i) {
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(c && c->post_gx_sequence) {
                    const auto& q=*c->post_gx_sequence;
                    if(q.next_instruction==0x753a) seen|=1U;
                    if(q.next_instruction==0x754a) seen|=2U;
                    if(q.next_instruction==0x7550) seen|=4U;
                    if(q.next_instruction==0x7569) seen|=8U;
                    if(q.next_instruction==0x7572) seen|=16U;
                    if(q.next_instruction==0x7593) {
                        seen|=32U;
                        if(!waiting) { waiting=true; point->buttons=0; runtime.set_millennium_dos_mouse_state(*point); }
                        else if(!released) { released=true; point->buttons=1; runtime.set_millennium_dos_mouse_state(*point); }
                    }
                    restored |= q.next_instruction==0x7596;
                    if(restored && q.next_instruction==0x76e9 && q.next_target==0x0b76) {
                        const auto after=runtime.native_runtime_memory_checkpoint(); assert(after);
                        std::vector<std::optional<std::uint8_t>> screen(0xbe00);
                        for(const auto& cell:after->initialized_bytes) {
                            const auto& loc=cell.location;
                            if(loc.address_space==NativeRuntimeAddressSpace::dos_segmented && loc.segment==0xa000
                                && loc.offset>=0x2d00 && loc.offset<0xeb00) screen[loc.offset-0x2d00]=cell.value;
                        }
                        if(screen!=before) throw std::runtime_error("MCGA industry did not restore original map");
                        returned=true;
                        break;
                    }
                }
                drive();
            }
            if(!returned || seen!=63U) throw std::runtime_error("MCGA industry text/number/return incomplete seen="
                +std::to_string(seen)+" returned="+std::to_string(returned));
            point->buttons=0; runtime.set_millennium_dos_mouse_state(*point);
            if (std::getenv("EON_TEST_MCGA_COLONY")) {
                bool idle=false;
                for(unsigned i=0;i<256 && !idle;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    idle=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f;
                }
                if(!idle) throw std::runtime_error("MCGA industry did not return to map input");
                refresh();
                std::optional<MillenniumDosMouseState> colony;
                unsigned colony_action=0;
                for(unsigned y=8;y<188 && !colony;++y) for(unsigned x=0;x<80 && !colony;++x) {
                    if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                        || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                    const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                    if(hit!=rects.end() && word(*hit+6)==0x71ca && bytes[*hit+4]) {
                        colony=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),
                            static_cast<std::uint16_t>(y),0};
                        colony_action=*bytes[*hit+4];
                    }
                }
                if(!colony) throw std::runtime_error("MCGA colony callback is unreachable");
                hover(*colony,colony_action);
                colony->buttons=1; runtime.set_millennium_dos_mouse_state(*colony);
                bool selected=false, waiting=false, released_colony=false, returned_colony=false;
                unsigned last_ip=0,last_target=0;
                for(unsigned i=0;i<512 && !returned_colony;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if(!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    last_ip=q.next_instruction; last_target=q.next_target;
                    selected |= q.next_instruction==0x76e8 && q.next_target==0x71ca;
                    if(selected && q.next_instruction==0x71d9 && q.next_target==0x09fa) {
                        waiting=true; colony->buttons=0; runtime.set_millennium_dos_mouse_state(*colony);
                        released_colony=true;
                    }
                    returned_colony=selected && released_colony && q.next_instruction==0x76e9
                        && q.next_target==0x0b76;
                }
                if(!waiting || !returned_colony) throw std::runtime_error("MCGA initial colony return incomplete ip="
                    +std::to_string(last_ip)+" target="+std::to_string(last_target));
                colony->buttons=0; runtime.set_millennium_dos_mouse_state(*colony);
                idle=false;
                for(unsigned i=0;i<256 && !idle;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    idle=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f;
                }
                if(!idle) throw std::runtime_error("MCGA colony did not restore map input");
                hover(*point,action);
            }
            return;
        }
        if (std::getenv("EON_TEST_MCGA_FILE_PANEL_RETRACE") || std::getenv("EON_TEST_MCGA_FILE_PANEL_SCREEN")
            || std::getenv("EON_TEST_MCGA_FILE_PANEL_LIST") || std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION")) {
            std::optional<MillenniumDosMouseState> file;
            unsigned action=0;
            for(unsigned y=8;y<188 && !file;++y) for(unsigned x=0;x<80 && !file;++x) {
                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                if(hit!=rects.end() && word(*hit+6)==0x7415 && bytes[*hit+4]) {
                    file=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),
                        static_cast<std::uint16_t>(y),0};
                    action=*bytes[*hit+4];
                }
            }
            if(!file) throw std::runtime_error("MCGA file callback not reachable");
            hover(*file,action);
            file->buttons=1; runtime.set_millennium_dos_mouse_state(*file);
            bool selected=false,video=false,sound=false,returned=false;
            unsigned ip=0,target=0;
            for(unsigned i=0;i<8192 && !returned;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                ip=q.next_instruction; target=q.next_target;
                selected |= ip==0x76e8 && target==0x7415;
                video |= selected && q.cx==0x7415 && ip==0x0129 && target==0x91;
                sound |= video && q.cx==0x7415 && ip==0xcf98 && target==0x95;
                returned= sound && q.cx==0x7415 && ip==0x7422 && target==0;
            }
            file->buttons=0; runtime.set_millennium_dos_mouse_state(*file);
            if(!returned) throw std::runtime_error("MCGA file retrace did not return ip="
                +std::to_string(ip)+" target="+std::to_string(target)
                +" selected="+std::to_string(selected)+" video="+std::to_string(video)
                +" sound="+std::to_string(sound));
            if (std::getenv("EON_TEST_MCGA_FILE_PANEL_SCREEN") || std::getenv("EON_TEST_MCGA_FILE_PANEL_LIST")
                || std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION")) {
                bool saved=false,outline=false,first=false,second=false,clear=false,listed=false;
                for(unsigned i=0;i<8192 && !listed;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if(!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    ip=q.next_instruction; target=q.next_target;
                    saved |= q.cx==0x7415 && ip==0x4d33 && target==0 && q.ax==0x22;
                    outline |= saved && q.cx==0x7415 && ip==0x7428 && target==0;
                    first |= outline && q.cx==0x7415 && ip==0xc989 && target==0x4d36;
                    second |= first && q.cx==0x7415 && ip==0xc98f && target==0x4d36;
                    clear |= second && q.cx==0x7415 && ip==0xc995 && target==0x0666;
                    listed=clear && q.cx==0x7415 && ip==0xc9e8 && target==0;
                }
                if(!listed) throw std::runtime_error("MCGA file screen did not reach list ip="
                    +std::to_string(ip)+" target="+std::to_string(target)
                    +" saved="+std::to_string(saved)+" outline="+std::to_string(outline)
                    +" first="+std::to_string(first)+" second="+std::to_string(second)
                    +" clear="+std::to_string(clear));
                if (std::getenv("EON_TEST_MCGA_FILE_PANEL_LIST")
                    || std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION")) {
                    bool rendered=false;
                    for(unsigned i=0;i<8192 && !rendered;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        ip=q.next_instruction; target=q.next_target;
                        rendered=q.cx==0x7415 && ip==0xca37 && target==0
                            && q.si==0xc652 && q.ax==0x189;
                    }
                    if(!rendered) throw std::runtime_error("MCGA file list did not render ip="
                        +std::to_string(ip)+" target="+std::to_string(target));
                }
                if (std::getenv("EON_TEST_MCGA_FILE_PANEL_SELECTION")) {
                    bool idle=false;
                    for(unsigned i=0;i<8192 && !idle;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        idle=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f
                            && c->post_gx_sequence->next_target==0x7610;
                    }
                    if(!idle) throw std::runtime_error("MCGA file list did not accept input");
                    refresh();
                    std::optional<MillenniumDosMouseState> slot;
                    const bool restore=std::getenv("EON_TEST_MCGA_FILE_PANEL_RESTORE")!=nullptr;
                    unsigned action=0;
                    for(unsigned y=8;y<188 && !slot;++y) for(unsigned x=0;x<80 && !slot;++x) {
                        if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                            || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                        const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                        if(hit!=rects.end() && (restore ? word(*hit+6)==0x74c7
                            : word(*hit+6)==0x7519 && bytes[*hit+5]==1)) {
                            slot=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),
                                static_cast<std::uint16_t>(y),0};
                            action=bytes[*hit+4].value_or(0);
                        }
                    }
                    if(!slot || !action) throw std::runtime_error("MCGA file action is not reachable");
                    hover(*slot,action);
                    slot->buttons=1; runtime.set_millennium_dos_mouse_state(*slot);
                    bool selected_slot=false,restored=false,back=false,checked=false;
                    for(unsigned i=0;i<16384 && !back;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        ip=q.next_instruction; target=q.next_target;
                        if(!selected_slot && ip==0x76e8 && target==(restore ? 0x74c7U : 0x7519U)) {
                            selected_slot=true; slot->buttons=0; runtime.set_millennium_dos_mouse_state(*slot);
                        }
                        restored |= selected_slot && ip==(restore ? 0x74cdU : 0x7455U);
                        back=restored && ip==0x760f && target==0x7610;
                        if(restore && restored && !checked) {
                            const auto mem=runtime.native_runtime_memory_checkpoint();
                            if(!mem) throw std::runtime_error("MCGA restored screen lacks owned memory");
                            std::vector<std::optional<std::uint8_t>> aperture(65536), buffer(65536), code(65536);
                            for(const auto& cell:mem->initialized_bytes) {
                                const auto& loc=cell.location;
                                if(loc.address_space!=NativeRuntimeAddressSpace::dos_segmented || loc.offset>=65536) continue;
                                if(loc.segment==0xa000) aperture[loc.offset]=cell.value;
                                if(loc.segment==cs) code[loc.offset]=cell.value;
                            }
                            if(!code[0x10a] || !code[0x10b] || !code[0x10c] || !code[0x10d])
                                throw std::runtime_error("MCGA restored screen pointer is unowned");
                            const unsigned offset=*code[0x10a] | (unsigned(*code[0x10b])<<8U);
                            const unsigned segment=*code[0x10c] | (unsigned(*code[0x10d])<<8U);
                            for(const auto& cell:mem->initialized_bytes) {
                                const auto& loc=cell.location;
                                if(loc.address_space==NativeRuntimeAddressSpace::dos_segmented
                                    && loc.segment==segment && loc.offset<65536) buffer[loc.offset]=cell.value;
                            }
                            if(offset>0x4200) throw std::runtime_error("MCGA restored screen pointer is out of bounds");
                            for(unsigned p=0;p<0xbe00;++p)
                                if(!buffer[offset+p] || aperture[0x2d00+p]!=buffer[offset+p])
                                    throw std::runtime_error("MCGA restored aperture differs from saved screen");
                            checked=true;
                        }
                    }
                    if(!back) throw std::runtime_error("MCGA file action did not return ip="
                        +std::to_string(ip)+" target="+std::to_string(target)
                        +" selected="+std::to_string(selected_slot)+" restore="+std::to_string(restored));
                    std::fprintf(stderr,"File selection returned restore=%d queue=%d\n",restore,std::getenv("EON_TEST_MCGA_QUEUE")!=nullptr);
                    if (!restore && std::getenv("EON_TEST_MCGA_QUEUE")) {
                        refresh();
                        if (!word(0xda27).value_or(0)) throw std::runtime_error("Loaded slot produced no command queue entry");
                        std::optional<MillenniumDosMouseState> queue;
                        for(unsigned y=8;y<188 && !queue;++y) for(unsigned x=0;x<80 && !queue;++x) {
                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                            if(hit!=rects.end() && word(*hit+6)==0x6faa)
                                queue=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                        }
                        if (!queue) throw std::runtime_error("Loaded slot has no command queue map input");
                        const auto hit=std::ranges::find_if(rects,[&](auto r) {
                            return contains(r,queue->x/8U,queue->y);
                        });
                        assert(hit!=rects.end());
                        hover(*queue,bytes[*hit+4].value());
                        auto input=*queue; input.buttons=1; runtime.set_millennium_dos_mouse_state(input);
                        bool clicked=false, saved=false, list=false;
                        for(unsigned i=0;i<8192 && !list;++i) {
                            drive();
                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                            if(!c || !c->post_gx_sequence) continue;
                            const auto& q=*c->post_gx_sequence;
                            if(q.next_instruction==0x76e8 && q.next_target==0x6faa) {
                                clicked=true; input.buttons=0; runtime.set_millennium_dos_mouse_state(input);
                            }
                            saved |= clicked && q.next_instruction==0x6fd7 && q.next_target==0x4d2c;
                            list=saved && q.next_instruction==0x7041 && q.next_target==0x09fa;
                        }
                        if (!list) throw std::runtime_error("MCGA command queue did not reach list input");
                        std::fprintf(stderr,"MCGA command queue opened from loaded original slot\n");
                        if (std::getenv("EON_TEST_MCGA_QUEUE_PREVIEW")) {
                            MillenniumDosMouseState row{32,64,0};
                            runtime.set_millennium_dos_mouse_state(row);
                            bool started=false, preview=false;
                            for(unsigned i=0;i<8192 && !preview;++i) {
                                drive();
                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                if(!c || !c->post_gx_sequence) continue;
                                const auto& q=*c->post_gx_sequence;
                                started |= q.next_instruction==0x70a3 && q.next_target==0x05f7;
                                preview=started && q.next_instruction==0x7041 && q.next_target==0x09fa;
                            }
                            if (!preview) throw std::runtime_error("MCGA command queue preview did not return");
                            std::fprintf(stderr,"MCGA original command queue preview returned to input\n");
                            if (std::getenv("EON_TEST_MCGA_QUEUE_SELECTION")) {
                                row.buttons=1;
                                runtime.set_millennium_dos_mouse_state(row);
                                bool selected=false;
                                for(unsigned i=0;i<8192 && !selected;++i) {
                                    drive();
                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                    if(!c || !c->post_gx_sequence) continue;
                                    const auto& q=*c->post_gx_sequence;
                                    selected=q.next_instruction==0x7172 && q.next_target==0x4bf7;
                                }
                                if (!selected) throw std::runtime_error("MCGA command queue selection did not reach map restore");
                                row.buttons=0;
                                runtime.set_millennium_dos_mouse_state(row);
                                bool restored=false, bounds=false, redraw=false;
                                for(unsigned i=0;i<8192 && !restored;++i) {
                                    drive();
                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                    if(!c || !c->post_gx_sequence) continue;
                                    const auto& q=*c->post_gx_sequence;
                                    bounds |= q.next_instruction==0x7175 && q.next_target==0x0b0c;
                                    redraw |= bounds && q.next_instruction==0xaf6e && q.next_target==0x4e80;
                                    restored=redraw && q.next_instruction==0xaf71 && q.next_target==0xae3a;
                                }
                                if (!restored) throw std::runtime_error("MCGA command queue did not return to map redraw");
                                if (std::getenv("EON_TEST_MCGA_QUEUE_ICON")) {
                                    bool icon=false, called=false, category=false;
                                    for(unsigned i=0;i<8192 && !icon;++i) {
                                        drive();
                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                        if(!c || !c->post_gx_sequence) continue;
                                        const auto& q=*c->post_gx_sequence;
                                        called |= q.next_instruction==0xae40 && q.next_target==0x5b1f;
                                        category |= called && q.next_instruction==0xae75 && q.next_target==0x5b1f;
                                        icon=category && q.next_instruction==0xae84 && q.next_target==0x5b0f;
                                    }
                                    if (!icon) throw std::runtime_error("MCGA command map icon did not reach category return");
                                    if (std::getenv("EON_TEST_MCGA_QUEUE_CONVERT")) {
                                        bool converted=false;
                                        unsigned stop=0, target=0;
                                        for(unsigned i=0;i<8192 && !converted;++i) {
                                            drive();
                                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                                            if(!c || !c->post_gx_sequence) continue;
                                            const auto& q=*c->post_gx_sequence;
                                            stop=q.next_instruction; target=q.next_target;
                                            converted=q.command_icon_phase==5 && stop==0x5b82
                                                && target==0x124 && q.ax==0x1b;
                                        }
                                        if(!converted) throw std::runtime_error("MCGA command conversion stopped ip="
                                            +std::to_string(stop)+" target="+std::to_string(target));
                                        refresh();
                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                        if(!c || !c->post_gx_record_render)
                                            throw std::runtime_error("MCGA command conversion lost render");
                                        const auto descriptor=0x55b0U+6U*c->post_gx_record_render->index;
                                        if(bytes[0x4350]!=0 || word(0x435c)!=word(descriptor)
                                            || word(0x435a)!=word(descriptor+2U))
                                            throw std::runtime_error("MCGA command conversion descriptor differs");
                                        const auto x=word(0x435c).value(), y=word(0x435a).value();
                                        const auto width=c->post_gx_record_render->height;
                                        const auto height=c->post_gx_record_render->width;
                                        const auto segment=c->post_gx_record_render->decoded_segment;
                                        const auto before=runtime.native_runtime_memory_checkpoint(); assert(before);
                                        std::vector<int> sprite(65536,-1);
                                        for(const auto& cell:before->initialized_bytes)
                                            if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                && cell.location.segment==segment && cell.location.offset<sprite.size())
                                                sprite[cell.location.offset]=cell.value;
                                        bool blitted=false;
                                        for(unsigned i=0;i<8192 && !blitted;++i) {
                                            drive();
                                            const auto p=runtime.millennium_dos_native_process_checkpoint();
                                            blitted=p && p->post_gx_sequence
                                                && p->post_gx_sequence->command_icon_phase==6
                                                && p->post_gx_sequence->next_instruction==0xae87
                                                && p->post_gx_sequence->next_target==0xae28;
                                        }
                                        if(!blitted) throw std::runtime_error("MCGA command sprite did not return");
                                        const auto after=runtime.native_runtime_memory_checkpoint(); assert(after);
                                        std::vector<int> aperture(65536,-1);
                                        for(const auto& cell:after->initialized_bytes)
                                            if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                && cell.location.segment==0xa000 && cell.location.offset<aperture.size())
                                                aperture[cell.location.offset]=cell.value;
                                        unsigned checked_pixels=0;
                                        for(unsigned r=0;r<height;++r) for(unsigned col=0;col<width && x+col<320;++col) {
                                            const auto value=sprite[r*width+col];
                                            if(value<=0) continue;
                                            assert(aperture[(y+r)*320U+x+col]==value);
                                            ++checked_pixels;
                                        }
                                        assert(checked_pixels);
                                        if(std::getenv("EON_TEST_MCGA_QUEUE_MAP_RETURN")) {
                                            drive();
                                            const auto p=runtime.millennium_dos_native_process_checkpoint();
                                            if(!p || !p->post_gx_sequence || p->post_gx_sequence->command_icon_phase!=7
                                                || p->post_gx_sequence->next_instruction!=0xafbd
                                                || p->post_gx_sequence->next_target!=0x5b1f
                                                || p->post_gx_sequence->ax!=0x74)
                                                throw std::runtime_error("MCGA command map did not reach first icon");
                                            refresh();
                                            assert(word(0x07e2)==0 && word(0x07e4)==0x26e
                                                && word(0x07e6)==0x88 && word(0x07e8)==0xbc);
                                            assert(word(0x75a6)==0xadb5 && bytes[0x75a8]==3);
                                            assert(std::equal(bytes.begin()+0xadb5,bytes.begin()+0xadb5+24,
                                                bytes.begin()+0xade5));
                                            if(std::getenv("EON_TEST_MCGA_QUEUE_MAP_ICONS")) {
                                                drive();
                                                const auto icons=runtime.millennium_dos_native_process_checkpoint();
                                                if(!icons || !icons->post_gx_sequence
                                                    || icons->post_gx_sequence->command_icon_phase!=8
                                                    || icons->post_gx_sequence->next_instruction!=0xafc7
                                                    || icons->post_gx_sequence->next_target!=0xae89)
                                                    throw std::runtime_error("MCGA command icons did not reach annotation");
                                                refresh();
                                                assert(word(0x435c)==word(0x55b0+6U*0x76)
                                                    && word(0x435a)==word(0x55b2+6U*0x76));
                                                const auto screen=runtime.native_runtime_memory_checkpoint(); assert(screen);
                                                std::vector<int> source(65536,-1), pixels(65536,-1);
                                                const auto src=word(0x010c).value();
                                                for(const auto& cell:screen->initialized_bytes) {
                                                    const auto& at=cell.location;
                                                    if(at.address_space!=NativeRuntimeAddressSpace::dos_segmented
                                                        || at.offset>=65536) continue;
                                                    if(at.segment==src) source[at.offset]=cell.value;
                                                    if(at.segment==0xa000) pixels[at.offset]=cell.value;
                                                }
                                                const unsigned width=word(0x4364).value(), height=word(0x4362).value();
                                                const unsigned x=word(0x435c).value(), y=word(0x435a).value();
                                                assert(x+width<=320 && y+height<=200);
                                                unsigned checked=0;
                                                for(unsigned r=0;r<height;++r) for(unsigned col=0;col<width;++col) {
                                                    const auto pixel=source[r*width+col];
                                                    if(pixel<=0) continue;
                                                    assert(pixels[(y+r)*320U+x+col]==pixel);
                                                    ++checked;
                                                }
                                                assert(checked);
                                                std::fprintf(stderr,"Map icons reached\n");
                                                if(std::getenv("EON_TEST_MCGA_QUEUE_MAP_ANNOTATION")) {
                                                    drive();
                                                    const auto annotation=runtime.millennium_dos_native_process_checkpoint();
                                                    if(!annotation || !annotation->post_gx_sequence
                                                        || annotation->post_gx_sequence->command_icon_phase!=9
                                                        || annotation->post_gx_sequence->next_instruction!=0xafc7)
                                                        throw std::runtime_error("MCGA annotation did not return");
                                                    const auto view=runtime.millennium_dos_f4_label_presentation();
                                                    if(!view || view->selected_text.size()!=5)
                                                        throw std::runtime_error("MCGA annotation lacks localized text");
                                                    refresh();
                                                    assert(bytes[0xda39].value_or(0)==10);
                                                    drive();
                                                    const auto cursor=runtime.millennium_dos_native_process_checkpoint();
                                                    if(!cursor || !cursor->post_gx_sequence
                                                        || cursor->post_gx_sequence->command_icon_phase!=10)
                                                        throw std::runtime_error("MCGA annotation cursor did not return");
                                                    drive();
                                                    const auto returned=runtime.millennium_dos_native_process_checkpoint();
                                                    if(!returned || !returned->post_gx_sequence
                                                        || returned->post_gx_sequence->next_instruction!=0xd3d8
                                                        || returned->post_gx_sequence->next_target!=0x7bcb)
                                                        throw std::runtime_error("MCGA annotation did not resume dispatcher");
                                                    bool input_ready=false;
                                                    for(unsigned i=0;i<32 && !input_ready;++i) {
                                                        drive();
                                                        const auto cp=runtime.millennium_dos_native_process_checkpoint();
                                                        input_ready=cp && cp->post_gx_sequence
                                                            && cp->post_gx_sequence->next_instruction==0x760f
                                                            && cp->post_gx_sequence->next_target==0x7610;
                                                    }
                                                    if(!input_ready) throw std::runtime_error("MCGA annotation did not reach map input");
                                                    if(std::getenv("EON_TEST_MCGA_TARGET_PREVIEW")) {
                                                        refresh();
                                                        const auto first=word(0x75a6);
                                                        if(first!=0xadb5 || bytes[0x75a8]!=3 || word(*first+6)!=0xb01b)
                                                            throw std::runtime_error("Generated command map lacks research callback");
                                                        std::optional<MillenniumDosMouseState> point;
                                                        for(unsigned y=8;y<188 && !point;++y) for(unsigned x=0;x<80 && !point;++x) {
                                                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                            if(hit!=rects.end() && *hit==*first)
                                                                point=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                        }
                                                        if(!point) throw std::runtime_error("Research command rectangle unavailable");
                                                        hover(*point,bytes[*first+4].value());
                                                        point->buttons=1; runtime.set_millennium_dos_mouse_state(*point);
                                                        bool list=false; unsigned ip=0,target=0;
                                                        for(unsigned i=0;i<8192 && !list;++i) {
                                                            drive();
                                                            const auto cp=runtime.millennium_dos_native_process_checkpoint();
                                                            if(!cp || !cp->post_gx_sequence) continue;
                                                            const auto& q=*cp->post_gx_sequence;
                                                            ip=q.next_instruction; target=q.next_target;
                                                            if(ip==0x76e8 && target==0xb01b) {
                                                                point->buttons=0; runtime.set_millennium_dos_mouse_state(*point);
                                                            }
                                                            list=ip==0x760f && target==0xb06b;
                                                        }
                                                        if(!list) throw std::runtime_error("Target list stopped ip="+std::to_string(ip)+" target="+std::to_string(target));
                                                        refresh();
                                                        if(!word(0x972e).value_or(0)) throw std::runtime_error("Target list empty");
                                                        auto click=*point; click.buttons=0; click.x=64; click.y=64;
                                                        runtime.set_millennium_dos_mouse_state(click);
                                                        bool hovered_target=false;
                                                        for(unsigned i=0;i<4096 && !hovered_target;++i) {
                                                            drive(); refresh();
                                                            hovered_target=word(0x9726).value_or(0)!=0;
                                                        }
                                                        if(!hovered_target) throw std::runtime_error("Target row not selected");
                                                        click.buttons=1; runtime.set_millennium_dos_mouse_state(click);
                                                        bool preview=false, returned=false;
                                                        for(unsigned i=0;i<8192 && !preview;++i) {
                                                            drive();
                                                            const auto cp=runtime.millennium_dos_native_process_checkpoint();
                                                            if(!cp || !cp->post_gx_sequence) continue;
                                                            ip=cp->post_gx_sequence->next_instruction; target=cp->post_gx_sequence->next_target;
                                                            returned |= ip==0xb868;
                                                            preview=returned && ip==0xd3d8 && target==0x7bcb;
                                                            if(ip==0xb075) {click.buttons=0; runtime.set_millennium_dos_mouse_state(click);}
                                                        }
                                                        if(!preview) throw std::runtime_error("Target preview stopped ip="+std::to_string(ip)+" target="+std::to_string(target));
                                                        refresh();
                                                        const bool cancel=std::getenv("EON_TEST_MCGA_TARGET_CANCEL") != nullptr;
                                                        if(cancel) {
                                                            std::optional<MillenniumDosMouseState> other;
                                                            for(unsigned y=8;y<188 && !other;++y) for(unsigned x=0;x<80 && !other;++x) {
                                                                if(x*8U<word(0x07e2).value_or(0) || x*8U>word(0x07e4).value_or(0xffff)
                                                                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                                if(hit!=rects.end() && word(*hit+6)==0xb886)
                                                                    other=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                            }
                                                            if(!other) throw std::runtime_error("Target preview confirm button unavailable");
                                                            hover(*other,0xda);
                                                        }
                                                        const unsigned callback=cancel?0xb88a:0xb886;
                                                        std::optional<MillenniumDosMouseState> button;
                                                        for(unsigned y=8;y<188 && !button;++y) for(unsigned x=0;x<80 && !button;++x) {
                                                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                            if(hit!=rects.end() && word(*hit+6)==callback)
                                                                button=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                        }
                                                        if(!button) throw std::runtime_error("Target preview button unavailable");
                                                        const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,button->x/8U,button->y);});
                                                        if(hit==rects.end()) throw std::runtime_error("Target preview hit unavailable");
                                                        hover(*button,bytes[*hit+4].value());
                                                        auto press=*button; press.buttons=1; runtime.set_millennium_dos_mouse_state(press);
                                                        bool dispatched=false,finished=false;
                                                        const bool full_order=std::getenv("EON_TEST_MCGA_TARGET_ORDER_RETURN") != nullptr
                                                            || std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL_COLONY") != nullptr;
                                                        bool handoff=false;
                                                        bool reentered_map=false;
                                                        for(unsigned i=0;i<32768 && !finished;++i) {
                                                            drive();
                                                            const auto cp=runtime.millennium_dos_native_process_checkpoint();
                                                            if(!cp || !cp->post_gx_sequence) continue;
                                                            const auto& q=*cp->post_gx_sequence;
                                                            ip=q.next_instruction; target=q.next_target;
                                                            if((ip==0x76e8 || ip==0x0129) && q.cx==callback) {
                                                                dispatched=true; press.buttons=0; runtime.set_millennium_dos_mouse_state(press);
                                                            }
                                                            handoff |= ip==0xb0fe;
                                                            reentered_map |= handoff && ip==0x760f && target==0x7610;
                                                            finished=dispatched && (cancel ? q.target_order_map_resume && ip==0x76ef
                                                                : full_order ? reentered_map && ip==0xd3d8 && target==0x7bcb : ip==0xb0fe);
                                                        }
                                                        if(!finished) throw std::runtime_error("Target choice stopped ip="+std::to_string(ip)
                                                            +" target="+std::to_string(target)+" dispatched="+std::to_string(dispatched));
                                                        refresh();
                                                        if(word(0x75ac)!=word(0x7410) || bytes[0x75ae]!=bytes[0x740f]
                                                            || bytes[0x75a8]!=bytes[0x7412] || bytes[0xda1e]!=7)
                                                            throw std::runtime_error("Target choice did not restore the hit table");
                                                        if(!cancel) {
                                                            const auto mem=runtime.native_runtime_memory_checkpoint(); assert(mem);
                                                            const auto pool=word(0x114), object=word(0xda2a);
                                                            assert(pool && object);
                                                            const auto read=[&](unsigned at)->std::optional<unsigned> {
                                                                for(const auto& cell:mem->initialized_bytes)
                                                                    if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                        && cell.location.segment==*pool && cell.location.offset==at) return cell.value;
                                                                return std::nullopt;
                                                            };
                                                            if(read(*object+0x1a)!=3)
                                                                throw std::runtime_error("Target order did not enter state three");
                                                            if(full_order && read(*object)==1 && read(*object+1)=='P'
                                                                && read(*object+2)=='R' && read(*object+3)=='B') {
                                                                const auto view=runtime.millennium_dos_f4_label_presentation();
                                                                if(!view || !std::ranges::any_of(view->selected_text,
                                                                    [](const auto& cell) {
                                                                        return cell.text.id=="millennium.dos.probe-name-prefix"
                                                                            && cell.text.original_text=="PRB";
                                                                    }))
                                                                    throw std::runtime_error("Probe name prefix lacks presentation");
                                                            }
                                                        }
                                                        if(full_order) {
                                                            refresh();
                                                            std::optional<MillenniumDosMouseState> outside;
                                                            for(unsigned y=8;y<188 && !outside;++y) for(unsigned x=0;x<80 && !outside;++x) {
                                                                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                if(std::ranges::none_of(rects,[&](auto r){return contains(r,x,y);}))
                                                                    outside=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                            }
                                                            if(!outside) throw std::runtime_error("Target order lacks idle map point");
                                                            auto right=*outside; right.buttons=2; runtime.set_millennium_dos_mouse_state(right);
                                                            bool back=false, reset=false, global=false;
                                                            for(unsigned i=0;i<8192 && !global;++i) {
                                                                drive();
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                if(!c || !c->post_gx_sequence) continue;
                                                                const auto& q=*c->post_gx_sequence;
                                                                if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                                                                    back=true; right.buttons=0; runtime.set_millennium_dos_mouse_state(right);
                                                                }
                                                                reset |= back && q.next_instruction==0x7f8b && !q.next_target;
                                                                if(reset && (q.next_instruction==0xd3d8 || q.next_instruction==0x760f)) {
                                                                    refresh(); global=word(0x07e6)==8 && word(0x07e8)==0xbc;
                                                                }
                                                            }
                                                            if(!global) {
                                                                refresh();
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                throw std::runtime_error("Target global map back="+std::to_string(back)
                                                                    +" ip="+std::to_string(q?q->next_instruction:0)
                                                                    +" target="+std::to_string(q?q->next_target:0)
                                                                    +" alias="+std::to_string(q?q->target_order_map_alias:0)
                                                                    +" video="+std::to_string(bytes[0x0121].value_or(256))
                                                                    +" policy="+std::to_string(bytes[0x0122].value_or(256))
                                                                    +" selector="+std::to_string(word(0xd0c7).value_or(65536))
                                                                    +" cursor="+std::to_string(bytes[0x07d8].value_or(256)));
                                                            }
                                                            refresh();
                                                            std::optional<MillenniumDosMouseState> time;
                                                            unsigned time_action=0;
                                                            for(unsigned y=8;y<188 && !time;++y) for(unsigned x=0;x<80 && !time;++x) {
                                                                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                                if(hit!=rects.end() && word(*hit+6)==0x7384) {
                                                                    time=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                    time_action=bytes[*hit+4].value_or(0);
                                                                }
                                                            }
                                                            if(!time) throw std::runtime_error("Time unavailable after target reset");
                                                            hover(*time,time_action);
                                                            const auto generation=runtime.active_runtime_generation();
                                                            assert(runtime.initialize_millennium_dos_int1c_bios(generation,0).accepted);
                                                            time->buttons=1; runtime.set_millennium_dos_mouse_state(*time);
                                                            bool time_entered=false, ticked=false, time_returned=false;
                                                            std::uint64_t delivery=0;
                                                            for(unsigned i=0;i<8192 && !time_returned;++i) {
                                                                drive();
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                if(!c || !c->post_gx_sequence) continue;
                                                                const auto& q=*c->post_gx_sequence;
                                                                time_entered |= q.map_function_ten && q.next_instruction==0x73cc;
                                                                if(q.map_function_ten && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                                                                    const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                                                                    if(!tick.accepted) throw std::runtime_error(tick.error);
                                                                    ticked=true; time->buttons=0; runtime.set_millennium_dos_mouse_state(*time);
                                                                }
                                                                time_returned=time_entered && !q.map_function_ten && q.next_instruction==0x760f;
                                                            }
                                                            if(!ticked || !time_returned) {
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                refresh();
                                                                throw std::runtime_error("Time after target reset entered="+std::to_string(time_entered)
                                                                    +" ticked="+std::to_string(ticked)+" ip="+std::to_string(q?q->next_instruction:0)
                                                                    +" target="+std::to_string(q?q->next_target:0)+" cx="+std::to_string(q?q->cx:0)
                                                                    +" selector="+std::to_string(word(0xd0c7).value_or(65536))
                                                                    +" index="+std::to_string(bytes[0xda1e].value_or(256))
                                                                    +" action="+std::to_string(word(0x75aa).value_or(65536))
                                                                    +" bounds="+std::to_string(word(0x07e6).value_or(0))
                                                                    +"/"+std::to_string(word(0x07e8).value_or(0)));
                                                            }
                                                            {
                                                                refresh();
                                                                const auto pool=word(0x0114), object=word(0xda2a);
                                                                assert(pool && object);
                                                                std::optional<unsigned> target_row;
                                                                unsigned target_mode=256;
                                                                unsigned target_type=256;
                                                                const auto position=[&]() {
                                                                    const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
                                                                    std::array<unsigned,4> p{256,256,256,256};
                                                                    for(const auto& cell:m->initialized_bytes)
                                                                        if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                            && cell.location.segment==*pool
                                                                            && cell.location.offset>=*object+0x10U
                                                                            && cell.location.offset<*object+0x14U)
                                                                            p[cell.location.offset-*object-0x10U]=cell.value;
                                                                    return p;
                                                                };
                                                                const auto object_state=[&](unsigned offset=0x1aU) -> unsigned {
                                                                    const auto m=runtime.native_runtime_memory_checkpoint(); assert(m);
                                                                    for(const auto& cell:m->initialized_bytes)
                                                                        if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                            && cell.location.segment==*pool
                                                                            && cell.location.offset==*object+offset) return cell.value;
                                                                    return 256;
                                                                };
                                                                if (std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL_COLONY")) {
                                                                    const auto kind=object_state(0x0f);
                                                                    target_mode=kind;
                                                                    target_type=object_state(0);
                                                                    if (kind<8 || kind>=46)
                                                                        throw std::runtime_error("Target destination is unowned");
                                                                    target_row=word(0x5f9aU+2U*(kind-8U));
                                                                    if (!target_row)
                                                                        throw std::runtime_error("Target destination row is unavailable");
                                                                }
                                                                assert(object_state()==3);
                                                                std::optional<MillenniumDosMouseState> hour;
                                                                unsigned hour_action=0;
                                                                for(unsigned y=8;y<188 && !hour;++y) for(unsigned x=0;x<80 && !hour;++x) {
                                                                    if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                        || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                    const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                                    if(hit!=rects.end() && word(*hit+6)==0x7339) {
                                                                        hour=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                        hour_action=bytes[*hit+4].value_or(0);
                                                                    }
                                                                }
                                                                if(!hour) throw std::runtime_error("Hour unavailable after target order");
                                                                std::optional<MillenniumDosMouseState> blank;
                                                                for(unsigned y=8;y<188 && !blank;++y) for(unsigned x=0;x<80 && !blank;++x) {
                                                                    if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                        || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                    if(std::ranges::none_of(rects,[&](auto r){return contains(r,x,y);}))
                                                                        blank=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                }
                                                                if(!blank) throw std::runtime_error("Global map lacks idle point");
                                                                bool target_arrival_observed=false;
                                                                const auto observe_target_arrival=[&](const auto& q) {
                                                                    if(q.si!=*object) return;
                                                                    const bool removed=q.next_instruction==0xb2f8 && target_type==1
                                                                        && object_state(0)==0;
                                                                    const bool arrived=q.next_instruction==0xb38c && target_type!=1;
                                                                    if(!removed && !arrived) return;
                                                                    target_arrival_observed=true;
                                                                    if(removed) {
                                                                        refresh();
                                                                        const unsigned slot=(*object-4U)/0x50U;
                                                                        if(*object<4 || slot>=32 || bytes[0xdb18]!=1
                                                                            || !bytes[0x93bbU+slot/8U]
                                                                            || (*bytes[0x93bbU+slot/8U] & (0x80U>>(slot&7U))))
                                                                            throw std::runtime_error("Probe removal did not clear its allocation bit");
                                                                    }
                                                                };
                                                                const unsigned hour_limit=(std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL")
                                                                    || std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL_COLONY")) ? 1200U : 2U;
                                                                for(unsigned hour_index=0;hour_index<hour_limit && object_state(0)!=0 && object_state()==3;++hour_index) {
                                                                const auto before=position();
                                                                assert(std::ranges::all_of(before,[](unsigned v){return v<256;}));
                                                                hover(*blank,0);
                                                                hour->buttons=0;
                                                                hover(*hour,hour_action);
                                                                hour->buttons=1; runtime.set_millennium_dos_mouse_state(*hour);
                                                                bool entered_hour=false, hour_tick=false, hour_return=false;
                                                                for(unsigned i=0;i<8192 && !hour_return;++i) {
                                                                    if(object_state(0)==0) break;
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    if(!c || !c->post_gx_sequence) continue;
                                                                    const auto& q=*c->post_gx_sequence;
                                                                    observe_target_arrival(q);
                                                                    entered_hour |= q.map_function_nine && q.next_instruction==0x73cc;
                                                                    if(q.map_function_nine && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                                                                        const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                                                                        if(!tick.accepted) throw std::runtime_error(tick.error);
                                                                        hour_tick=tick.callback==0x4fc4; hour->buttons=0; runtime.set_millennium_dos_mouse_state(*hour);
                                                                    }
                                                                    if(q.next_instruction==0x73f4 && q.busy_bulletin_wait_phase==2 && !hour->buttons) {
                                                                        hour->buttons=1; runtime.set_millennium_dos_mouse_state(*hour);
                                                                    }
                                                                    if(q.next_instruction==0x73fe && hour->buttons) {
                                                                        hour->buttons=0; runtime.set_millennium_dos_mouse_state(*hour);
                                                                    }
                                                                    hour_return=entered_hour && !q.map_function_nine && q.next_instruction==0x760f;
                                                                }
                                                                const auto after=position();
                                                                if(!hour_tick || (!hour_return && object_state(0)!=0)
                                                                    || (before==after && object_state(0)!=0 && object_state()==3)) {
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                    refresh();
                                                                    throw std::runtime_error("Target hour stopped ip="+std::to_string(q?q->next_instruction:0)
                                                                        +" target="+std::to_string(q?q->next_target:0)
                                                                        +" phase="+std::to_string(q?q->research_timer_phase:0)
                                                                        +" cx="+std::to_string(q?q->cx:0)
                                                                        +" index="+std::to_string(bytes[0xda1e].value_or(256))
                                                                        +" action="+std::to_string(word(0x75aa).value_or(65536))
                                                                        +" label="+std::to_string(bytes[0x75a9].value_or(256))
                                                                        +" group="+std::to_string(bytes[0xda13].value_or(256))
                                                                        +" bounds="+std::to_string(word(0x07e6).value_or(0))
                                                                        +"/"+std::to_string(word(0x07e8).value_or(0)));
                                                                }
                                                                if(object_state(0)!=0 && object_state()==3) {
                                                                    const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                                                                    if(!tick.accepted) {
                                                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                        const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                        throw std::runtime_error(tick.error+" ip="+std::to_string(q?q->next_instruction:0)
                                                                            +" target="+std::to_string(q?q->next_target:0)
                                                                            +" nav="+std::to_string(q?q->map_navigation:0)
                                                                            +" delivery="+std::to_string(delivery));
                                                                    }
                                                                    bool settled=false;
                                                                    for(unsigned i=0;i<256 && !settled;++i) {
                                                                        drive(); refresh();
                                                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                        const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                        settled=q && q->next_instruction==0x760f && q->next_target==0x7610
                                                                            && bytes[0xda1b]==0 && bytes[0xda03]==0;
                                                                    }
                                                                    if(!settled) {
                                                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                        const auto q=c && c->post_gx_sequence ? &*c->post_gx_sequence : nullptr;
                                                                        throw std::runtime_error("Calendar update did not settle ip="+std::to_string(q?q->next_instruction:0)
                                                                            +" target="+std::to_string(q?q->next_target:0)
                                                                            +" pending="+std::to_string(bytes[0xda1b].value_or(256))
                                                                            +" clock="+std::to_string(bytes[0xda03].value_or(256))
                                                                            +" selector="+std::to_string(bytes[0xda1d].value_or(256))
                                                                            +" callback="+std::to_string(tick.callback));
                                                                    }
                                                                }
                                                                }
                                                                if(hour_limit>2 && object_state(0)!=0 && object_state()!=6 && object_state()!=12)
                                                                    throw std::runtime_error("Target did not arrive within the hour bound, state="+std::to_string(object_state()));
                                                                if(hour_limit>2 && (std::getenv("EON_TEST_MCGA_TARGET_CONTINUE")
                                                                    || std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL_COLONY"))) {
                                                                    bool returned=false, bulletin=false;
                                                                    for(unsigned i=0;i<8192 && !returned;++i) {
                                                                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                        if(c && c->post_gx_sequence) {
                                                                            const auto& q=*c->post_gx_sequence;
                                                                            observe_target_arrival(q);
                                                                            bulletin |= q.busy_bulletin_active;
                                                                            returned=i && q.next_instruction==0x760f
                                                                                && q.next_target==0x7610;
                                                                            if(q.next_instruction==0x73f4 && q.busy_bulletin_wait_phase==2) {
                                                                                hour->buttons=1; runtime.set_millennium_dos_mouse_state(*hour);
                                                                            }
                                                                            if(q.next_instruction==0x73fe) {
                                                                                hour->buttons=0; runtime.set_millennium_dos_mouse_state(*hour);
                                                                            }
                                                                            if(q.next_instruction==0xbf20) {
                                                                                const auto down=runtime.observe_millennium_dos_game_sdl_scan_code(0x39,true);
                                                                                const auto up=runtime.observe_millennium_dos_game_sdl_scan_code(0x39,false);
                                                                                if(!down.accepted || !up.accepted) throw std::runtime_error("Bulletin space rejected");
                                                                            }
                                                                        }
                                                                        if(!returned) drive();
                                                                    }
                                                                    if(!returned) throw std::runtime_error("Arrival did not return to the global map");
                                                                    std::cerr << "Target arrival returned to map, bulletin=" << bulletin << std::endl;
                                                                    if (std::getenv("EON_TEST_MCGA_TARGET_ARRIVAL_COLONY")) {
                                                                        refresh();
                                                                        if(!target_row || !bytes[*target_row+9])
                                                                            throw std::runtime_error("Target destination row is unavailable");
                                                                        const unsigned target_index=*bytes[*target_row+9];
                                                                        if(target_index>=38 || !bytes[*target_row+8]
                                                                            || !bytes[0x2aa6U+0x1cU*target_index+7U])
                                                                            throw std::runtime_error("Target destination flag is unowned");
                                                                        if(!target_arrival_observed || (target_type==1 || target_type==6 ? object_state(0)!=0
                                                                            : target_mode!=0x2e && (object_state(0x0e)!=target_mode
                                                                                || object_state(0x1a)!=6)))
                                                                            throw std::runtime_error("Target arrival did not complete its object path, type="
                                                                                +std::to_string(target_type)+" state="+std::to_string(object_state())
                                                                                +" kind="+std::to_string(object_state(0x0e))
                                                                                +" observed="+std::to_string(target_arrival_observed)
                                                                                +" type_after="+std::to_string(object_state(0)));
                                                                        const unsigned colony_count=bytes[0xda26].value_or(0);
                                                                        std::optional<unsigned> row_number;
                                                                        for(unsigned n=1;n<colony_count;++n) {
                                                                            const auto row=word(0x27c4U+2U*n);
                                                                            if(row && word(*row+2U)==target_mode && bytes[*row]==target_index)
                                                                                row_number=n;
                                                                        }
                                                                        std::optional<MillenniumDosMouseState> colony;
                                                                        unsigned action=0;
                                                                        for(unsigned y=8;y<188 && !colony;++y) for(unsigned x=0;x<80 && !colony;++x) {
                                                                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                                            if(hit!=rects.end() && word(*hit+6)==0x71ca && bytes[*hit+4]) {
                                                                                colony=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                                action=*bytes[*hit+4];
                                                                            }
                                                                        }
                                                                        if(!colony) throw std::runtime_error("Target arrival colony unavailable");
                                                                        hover(*colony,action);
                                                                        colony->buttons=1; runtime.set_millennium_dos_mouse_state(*colony);
                                                                        bool selected=false,body=false,released=false,opened=false;
                                                                        for(unsigned i=0;i<8192 && !opened;++i) {
                                                                            drive();
                                                                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                            if(!c || !c->post_gx_sequence) continue;
                                                                            const auto& q=*c->post_gx_sequence;
                                                                            selected |= q.next_instruction==0x76e8 && q.next_target==0x71ca;
                                                                            body |= selected && q.next_instruction==0x71f5 && q.next_target==0x4d36;
                                                                            if((selected && q.next_instruction==0x71d9 && q.next_target==0x09fa)
                                                                                || (body && q.next_instruction==0x7220 && q.next_target==0x0b76)) {
                                                                                released=true; colony->buttons=0; runtime.set_millennium_dos_mouse_state(*colony);
                                                                            }
                                                                            opened=released && q.next_instruction==0x760f;
                                                                        }
                                                                        if(!selected || !released || !opened)
                                                                            throw std::runtime_error("Target arrival colony panel did not open");
                                                                        refresh();
                                                                        if(colony_count>=2) {
                                                                            if(!body || word(0x6f98)!=0x7221)
                                                                                throw std::runtime_error("Target colony list was not installed");
                                                                            const auto list_index=row_number.value_or(1U)-1U;
                                                                            MillenniumDosMouseState row_mouse{
                                                                                static_cast<std::uint16_t>(4U+12U*(list_index/10U)),
                                                                                static_cast<std::uint16_t>(0x38U+8U*(list_index%10U)),0};
                                                                            bool hovered=false;
                                                                            for(unsigned i=0;i<8192 && !hovered;++i) {
                                                                                runtime.set_millennium_dos_mouse_state(row_mouse); drive();
                                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                                if(c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f) {
                                                                                    refresh(); hovered=bytes[0x6e93]==list_index;
                                                                                }
                                                                            }
                                                                            if(!hovered) throw std::runtime_error("Colony list row could not be hovered");
                                                                            row_mouse.buttons=1; runtime.set_millennium_dos_mouse_state(row_mouse);
                                                                            bool panel=false;
                                                                            for(unsigned i=0;i<8192 && !panel;++i) {
                                                                                drive();
                                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                                panel=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x7728;
                                                                            }
                                                                            row_mouse.buttons=0; runtime.set_millennium_dos_mouse_state(row_mouse);
                                                                            refresh();
                                                                            if(!panel || bytes[0xda1f]!=list_index+1U || word(0xda20)!=word(0x27c4U+2U*(list_index+1U)))
                                                                                throw std::runtime_error("Selected colony panel differs from the list row");
                                                                        }
                                                                        std::cerr << "Target arrival F2 returned, colony count=" << colony_count << std::endl;
                                                                    }
                                                                }
                                                            }
                                                        }
                                                        return;
                                                    }

                                                    if(std::getenv("EON_TEST_MCGA_HOME_LIVE")) {
                                                        refresh();
                                                        const auto pool=word(0x114), object=word(0xda2a);
                                                        if(!pool || !object) throw std::runtime_error("MCGA home lacks selected object");
                                                        const auto mem=runtime.native_runtime_memory_checkpoint(); assert(mem);
                                                        const auto read=[&](unsigned at)->std::optional<unsigned> {
                                                            for(const auto& cell:mem->initialized_bytes)
                                                                if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                    && cell.location.segment==*pool && cell.location.offset==at) return cell.value;
                                                            return std::nullopt;
                                                        };
                                                        if (read(*object) != 1 || read(*object+0x1a) != 6
                                                            || read(*object+0xe) != 10)
                                                            throw std::runtime_error("MCGA selected slot differs");
                                                        std::optional<MillenniumDosMouseState> home;
                                                        unsigned action=0;
                                                        for(unsigned y=8;y<188 && !home;++y) for(unsigned x=0;x<80 && !home;++x) {
                                                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                            if(hit!=rects.end() && word(*hit+6)==0xb145 && bytes[*hit+4]) {
                                                                home=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                action=*bytes[*hit+4];
                                                            }
                                                        }
                                                        if(!home) throw std::runtime_error("MCGA home command not reachable");
                                                        hover(*home,action);
                                                        home->buttons=1; runtime.set_millennium_dos_mouse_state(*home);
                                                        bool dispatched=false, initialized=false, returned=false;
                                                        unsigned ip=0,target=0;
                                                        for(unsigned i=0;i<32768 && !returned;++i) {
                                                            drive();
                                                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                            if(!c || !c->post_gx_sequence) continue;
                                                            const auto& q=*c->post_gx_sequence;
                                                            ip=q.next_instruction; target=q.next_target;
                                                            if(ip==0x76e8 && target==0xb145) {
                                                                dispatched=true; home->buttons=0; runtime.set_millennium_dos_mouse_state(*home);
                                                            }
                                                            initialized |= dispatched && (ip==0xb269 || ip==0xb26e);
                                                            returned=initialized && ip==0x760f;
                                                        }
                                                        if(!returned) throw std::runtime_error("MCGA home stopped ip="+std::to_string(ip)
                                                            +" target="+std::to_string(target)+" dispatched="+std::to_string(dispatched)
                                                            +" initialized="+std::to_string(initialized));
                                                        refresh();
                                                        const auto final_memory=runtime.native_runtime_memory_checkpoint();
                                                        const auto slot_byte=[&](unsigned at)->std::optional<unsigned> {
                                                            for(const auto& cell:final_memory->initialized_bytes)
                                                                if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                    && cell.location.segment==*pool && cell.location.offset==at) return cell.value;
                                                            return std::nullopt;
                                                        };
                                                        if (!final_memory || slot_byte(*object + 0x1a) != 14
                                                            || slot_byte(*object + 0x10) != 45)
                                                            throw std::runtime_error("MCGA home slot state differs after return");
                                                        if (std::getenv("EON_TEST_MCGA_PROBE_ARRIVAL")) {
                                                            refresh();
                                                            std::optional<MillenniumDosMouseState> outside;
                                                            for(unsigned y=8;y<188 && !outside;++y) for(unsigned x=0;x<80 && !outside;++x) {
                                                                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                if(std::ranges::none_of(rects,[&](auto r){return contains(r,x,y);}))
                                                                    outside=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                            }
                                                            if(!outside) throw std::runtime_error("No idle map point");
                                                            auto right=*outside; right.buttons=2; runtime.set_millennium_dos_mouse_state(right);
                                                            bool back_entered=false, global=false;
                                                            for(unsigned i=0;i<8192 && !global;++i) {
                                                                drive();
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                if(!c || !c->post_gx_sequence) continue;
                                                                const auto& q=*c->post_gx_sequence;
                                                                if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                                                                    back_entered=true; right.buttons=0; runtime.set_millennium_dos_mouse_state(right);
                                                                }
                                                                if(back_entered && (q.next_instruction==0xd3d8 || q.next_instruction==0x760f)) {
                                                                    refresh(); global=word(0x07e6)==8 && word(0x07e8)==0xbc;
                                                                }
                                                            }
                                                            if(!global) {
                                                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                const auto q=c && c->post_gx_sequence? &*c->post_gx_sequence:nullptr;
                                                                throw std::runtime_error("Global map unavailable entered="+std::to_string(back_entered)
                                                                    +" ip="+std::to_string(q?q->next_instruction:0)+" target="+std::to_string(q?q->next_target:0)
                                                                    +" ax="+std::to_string(q?q->ax:0)+" cx="+std::to_string(q?q->cx:0)
                                                                    +" rem="+std::to_string(q?q->remaining:0)+" depth="+std::to_string(q?q->stream_call_depth:0)
                                                                    +" helper="+std::to_string(q?q->helper_segment:0)+"/"+std::to_string(q?q->helper_offset:0)
                                                                    +" bounds="+std::to_string(word(0x07e6).value_or(0))+"/"+std::to_string(word(0x07e8).value_or(0)));
                                                            }
                                                            std::optional<MillenniumDosMouseState> hour;
                                                            unsigned hour_action=0;
                                                            for(unsigned y=8;y<188 && !hour;++y) for(unsigned x=0;x<80 && !hour;++x) {
                                                                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                                                                if(hit!=rects.end() && word(*hit+6)==0x7339) {
                                                                    hour=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                    hour_action=bytes[*hit+4].value_or(0);
                                                                }
                                                            }
                                                            if(!hour) throw std::runtime_error("Global hour unavailable");
                                                            hover(*outside,0); hover(*hour,hour_action);
                                                            const auto generation=runtime.active_runtime_generation();
                                                            assert(runtime.initialize_millennium_dos_int1c_bios(generation,0).accepted);
                                                            std::uint64_t delivery=0;
                                                            bool arrived=false, completed=false;
                                                            unsigned last=0;
                                                            for(unsigned h=0;h<32 && !completed;++h) {
                                                                auto click=*hour; click.buttons=1; runtime.set_millennium_dos_mouse_state(click);
                                                                bool entered=false, returned=false;
                                                                for(unsigned i=0;i<32768 && !returned;++i) {
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    if(!c || !c->post_gx_sequence) continue;
                                                                    const auto& q=*c->post_gx_sequence;
                                                                    if(q.map_function_nine && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                                                                        entered=true; click.buttons=0; runtime.set_millennium_dos_mouse_state(click);
                                                                        const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                                                                        if(!tick.accepted) throw std::runtime_error(tick.error);
                                                                    }
                                                                    if(q.next_instruction==0xb371 && q.si==*object) arrived=true;
                                                                    if(q.next_instruction==0xb38c && q.si==*object && arrived) completed=true;
                                                                    returned=entered && q.next_instruction==0x760f;
                                                                }
                                                                click.buttons=0; runtime.set_millennium_dos_mouse_state(click);
                                                                if(!returned && !completed) break;
                                                            }
                                                            const auto checkpoint=runtime.millennium_dos_native_process_checkpoint();
                                                            if(checkpoint && checkpoint->post_gx_sequence)
                                                                last=checkpoint->post_gx_sequence->next_instruction;
                                                            refresh();
                                                            std::fprintf(stderr,"Probe arrival: entered=%d complete=%d ticks=%llu last=%x\n",
                                                                arrived,completed,static_cast<unsigned long long>(delivery),last);
                                                            if(!completed) throw std::runtime_error("Probe arrival not reached");
                                                            const auto final=runtime.native_runtime_memory_checkpoint();
                                                            const auto read_final=[&](unsigned at)->std::optional<unsigned> {
                                                                for(const auto& cell:final->initialized_bytes)
                                                                    if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                                                                        && cell.location.segment==*pool && cell.location.offset==at) return cell.value;
                                                                return std::nullopt;
                                                            };
                                                            if(read_final(*object)!=0 || read_final(*object+0x10)!=0
                                                                || read_final(*object+0x12)!=0) throw std::runtime_error("Probe arrival state differs");
                                                            if (std::getenv("EON_TEST_MCGA_AFTER_ARRIVAL_COLONY")) {
                                                                const auto point_for=[&](auto predicate)->std::optional<MillenniumDosMouseState> {
                                                                    for(unsigned y=8;y<188;++y) for(unsigned x=0;x<80;++x) {
                                                                        if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                                                            || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                                                                        const auto it=std::ranges::find_if(rects,[&](auto at){return contains(at,x,y);});
                                                                        const std::optional<unsigned> hit=it==rects.end()?std::nullopt:std::optional<unsigned>(*it);
                                                                        if(predicate(hit)) return MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),static_cast<std::uint16_t>(y),0};
                                                                    }
                                                                    return std::nullopt;
                                                                };
                                                                bool idle=false;
                                                                for(unsigned i=0;i<8192 && !idle;++i) {
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    idle=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f;
                                                                }
                                                                if(!idle) throw std::runtime_error("Arrival did not resume input");
                                                                refresh();
                                                                const auto count=bytes[0xda26];
                                                                std::fprintf(stderr,"Arrival map count=%u bounds=%u/%u\n", count.value_or(255),
                                                                    word(0x07e6).value_or(65535),word(0x07e8).value_or(65535));
                                                                const auto blank=point_for([](auto hit){return !hit;});
                                                                assert(blank);
                                                                auto back=*blank; back.buttons=2; runtime.set_millennium_dos_mouse_state(back);
                                                                bool selected_back=false,global=false;
                                                                for(unsigned i=0;i<8192 && !global;++i) {
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    if(!c || !c->post_gx_sequence) continue;
                                                                    const auto& q=*c->post_gx_sequence;
                                                                    if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                                                                        selected_back=true; back.buttons=0; runtime.set_millennium_dos_mouse_state(back);
                                                                    }
                                                                    if(selected_back && q.next_instruction==0x760f) {
                                                                        refresh(); global=word(0x07e6)==8 && word(0x07e8)==0xbc;
                                                                    }
                                                                }
                                                                if(!global) throw std::runtime_error("Arrival map did not return to global");
                                                                const auto colony=point_for([&](auto hit){return hit && word(*hit+6)==0x71ca;});
                                                                if(!colony) throw std::runtime_error("Global colony unavailable");
                                                                const auto hit=std::ranges::find_if(rects,[&](auto at){return contains(at,colony->x/8U,colony->y);});
                                                                assert(hit!=rects.end()); hover(*colony,bytes[*hit+4].value());
                                                                auto press=*colony; press.buttons=1; runtime.set_millennium_dos_mouse_state(press);
                                                                bool selected=false,body=false,release=false;
                                                                unsigned ip=0,target=0;
                                                                for(unsigned i=0;i<8192 && !release;++i) {
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    if(!c || !c->post_gx_sequence) continue;
                                                                    const auto& q=*c->post_gx_sequence;
                                                                    ip=q.next_instruction; target=q.next_target;
                                                                    selected |= q.next_instruction==0x76e8 && q.next_target==0x71ca;
                                                                    body |= selected && q.next_instruction==0x71f5 && q.next_target==0x4d36;
                                                                    if((selected && q.next_instruction==0x71d9 && q.next_target==0x09fa)
                                                                        || (body && q.next_instruction==0x7220 && q.next_target==0x0b76)) {
                                                                        release=true; press.buttons=0; runtime.set_millennium_dos_mouse_state(press);
                                                                    }
                                                                }
                                                                if(!release) throw std::runtime_error("Live colony panel did not reach release selected="
                                                                    +std::to_string(selected)+" body="+std::to_string(body)
                                                                    +" ip="+std::to_string(ip)+" target="+std::to_string(target));
                                                                bool returned=false;
                                                                for(unsigned i=0;i<8192 && !returned;++i) {
                                                                    drive();
                                                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                                                    returned=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f;
                                                                }
                                                                if(!returned) throw std::runtime_error("Live colony did not restore map input");
                                                                std::fprintf(stderr,"Arrival colony panel body reached\n");
                                                            }
                                                        }
                                                        return;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                    std::fprintf(stderr,"MCGA command map icon reached category return\n");
                                }
                                std::fprintf(stderr,"MCGA original command queue selected map restore\n");
                            }
                        }
                        return;
                    }
                    if(restore) {
                        refresh();
                        if(!checked || word(0x75a6)!=0x74e4)
                            throw std::runtime_error("MCGA confirmation list was not installed");
                        const auto saved_map_list=word(0x7410);
                        const auto saved_map_count=bytes[0x740f];
                        std::optional<MillenniumDosMouseState> no;
                        unsigned no_action=0;
                        const bool yes=std::getenv("EON_TEST_MCGA_FILE_PANEL_YES")!=nullptr;
                        const unsigned choice=yes ? 0x74fcU : 0x7500U;
                        for(unsigned y=8;y<188 && !no;++y) for(unsigned x=0;x<80 && !no;++x) {
                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                            if(hit!=rects.end() && word(*hit+6)==choice) {
                                no=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),
                                    static_cast<std::uint16_t>(y),0};
                                no_action=bytes[*hit+4].value_or(0);
                            }
                        }
                        if(!no || !no_action) throw std::runtime_error("MCGA confirmation choice is unreachable");
                        hover(*no,no_action);
                        no->buttons=1; runtime.set_millennium_dos_mouse_state(*no);
                        bool chosen=false;
                        for(unsigned i=0;i<8192 && !chosen;++i) {
                            drive();
                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                            chosen=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x76dc
                                && c->post_gx_sequence->next_target==0x0bd7 && c->post_gx_sequence->cx==choice;
                        }
                        no->buttons=0; runtime.set_millennium_dos_mouse_state(*no);
                        if(!chosen) throw std::runtime_error("MCGA confirmation choice did not dispatch");
                        if(yes) {
                            bool bounds=false, exit_boundary=false;
                            for(unsigned i=0;i<8192 && !exit_boundary;++i) {
                                drive();
                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                if(!c || !c->post_gx_sequence) continue;
                                const auto& q=*c->post_gx_sequence;
                                bounds |= q.cx==0x74fc && q.next_instruction==0x7504
                                    && q.next_target==0x0b0c && q.ax==0;
                                exit_boundary=bounds && q.cx==0x74fc && q.next_instruction==0xd413
                                    && !q.next_target && q.ax==0;
                            }
                            if(!exit_boundary) throw std::runtime_error("MCGA Yes did not reach exit boundary");
                            refresh();
                            if(word(0x07e2)!=0 || word(0x07e4)!=624 || word(0x07e6)!=8 || word(0x07e8)!=188)
                                throw std::runtime_error("MCGA Yes did not restore mouse bounds");
                            return;
                        }
                        bool callback=false, redraw=false, returned=false;
                        unsigned stop=0, stop_target=0;
                        for(unsigned i=0;i<32768 && !returned;++i) {
                            drive();
                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                            if(!c || !c->post_gx_sequence) continue;
                            const auto& q=*c->post_gx_sequence;
                            stop=q.next_instruction; stop_target=q.next_target;
                            callback |= stop==0x7504 && stop_target==0x0b0c;
                            redraw |= callback && q.file_slot_redraw_phase==1;
                            returned=redraw && stop==0x760f && stop_target==0x7610;
                        }
                        if(!returned) throw std::runtime_error("MCGA No did not return to map ip="
                            +std::to_string(stop)+" target="+std::to_string(stop_target)
                            +" callback="+std::to_string(callback)+" redraw="+std::to_string(redraw));
                        refresh();
                        if(!saved_map_list || !saved_map_count || word(0x75ac)!=saved_map_list
                            || bytes[0x75ae]!=saved_map_count)
                            throw std::runtime_error("MCGA No did not restore map list saved="
                                +std::to_string(saved_map_list.value_or(0xffff))+"/"+std::to_string(saved_map_count.value_or(0xff))
                                +" actual="+std::to_string(word(0x75a6).value_or(0xffff))+"/"
                                +std::to_string(bytes[0x75ae].value_or(0xff)));
                        std::optional<MillenniumDosMouseState> map_file;
                        unsigned map_action=0;
                        for(unsigned y=8;y<188 && !map_file;++y) for(unsigned x=0;x<80 && !map_file;++x) {
                            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                            if(hit!=rects.end() && word(*hit+6)==0x7415) {
                                map_file=MillenniumDosMouseState{static_cast<std::uint16_t>(x*8U),
                                    static_cast<std::uint16_t>(y),0};
                                map_action=bytes[*hit+4].value_or(0);
                            }
                        }
                        if(!map_file || !map_action) throw std::runtime_error("MCGA No restored no File input");
                        hover(*map_file,map_action);
                    }
                }
            }
            return;
        }
        click(MillenniumDosMouseState{16,18,0},0x30,0x6f9a,0xd3d8);
        refresh();
        std::optional<MillenniumDosMouseState> research,empty;
        for(unsigned y=8;y<188;++y) for(unsigned x=0;x<80;++x) {
            if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
            const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
            MillenniumDosMouseState p{static_cast<std::uint16_t>(x*8),static_cast<std::uint16_t>(y),0};
            if(hit==rects.end()) { if (!empty) empty=p; }
            else if(word(*hit+6)==0x7e42 && !research) research=p;
        }
        assert(research && empty);
        const auto hit=std::ranges::find_if(rects,[&](auto r) {
            return contains(r,research->x/8U,research->y);
        });
        assert(hit!=rects.end() && bytes[*hit+4]);
        const auto action=*bytes[*hit+4];
        hover(*empty,0);
        click(*research,action,0x7e42,0x7f6a);
        assert(hidden_cursor_move);
        const auto panel=runtime.millennium_dos_native_process_checkpoint();
        const auto memory=runtime.native_runtime_memory_checkpoint();
        assert(panel && panel->post_gx_sequence && memory);
        const auto& q=*panel->post_gx_sequence;
        assert(q.map_analysis_panel && q.analysis_phase==8 && q.analysis_indices[0]==0xbf
            && q.analysis_drawn[0]==4);
        const auto presentation=runtime.millennium_dos_f4_label_presentation();
        assert(presentation);
        const auto none=std::ranges::find_if(presentation->selected_text, [](const auto& cell) {
            return cell.text.id=="millennium.dos.analysis.none";
        });
        assert(none!=presentation->selected_text.end() && none->complete
            && none->transparent_background && none->background_pixels.size()==64U*8U);
        const auto swedish=localize_admitted_game_text(
            Game::millennium,Platform::dos,none->text,"sv",Translator::from_language("sv"));
        assert(swedish.original_text=="None" && swedish.displayed_text=="Ingen");
        std::vector<std::optional<std::uint8_t>> driver_bytes(65536), bank_bytes(65536), screen(65536);
        std::optional<unsigned> vector_lo,vector_hi;
        for(const auto& cell:memory->initialized_bytes)
            if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented) {
                if(cell.location.segment==0 && cell.location.offset==0x24e) vector_lo=cell.value;
                if(cell.location.segment==0 && cell.location.offset==0x24f) vector_hi=cell.value;
            }
        assert(vector_lo && vector_hi);
        const unsigned driver_segment=*vector_lo|(*vector_hi<<8U);
        for(const auto& cell:memory->initialized_bytes) {
            if(cell.location.address_space!=NativeRuntimeAddressSpace::dos_segmented || cell.location.offset>=65536) continue;
            if(cell.location.segment==driver_segment) driver_bytes[cell.location.offset]=cell.value;
            if(cell.location.segment==q.helper_segment) bank_bytes[cell.location.offset]=cell.value;
            if(cell.location.segment==0xa000) screen[cell.location.offset]=cell.value;
        }
        unsigned ink=0;
        for(unsigned n=0;n<q.analysis_drawn[0];++n) {
            const auto glyph=bank_bytes[q.analysis_offsets[0]+n];
            assert(glyph && *glyph>=0x20 && *glyph<0x80);
            for(unsigned row=0;row<8;++row) {
                const auto bits=driver_bytes[0x58+(*glyph-0x20)*8+row]; assert(bits);
                for(unsigned col=0;col<8;++col) if(*bits & (0x80U>>col)) {
                    assert(screen[96*320+128+n*8+row*320+col]==0);
                    ++ink;
                }
            }
        }
        assert(ink);
        // Return to the Moon Base map and select a real project from the
        // second hit table. No game memory is supplied by the test.
        bool returned=false;
        for(unsigned i=0;i<4096 && !returned;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            returned=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0xd3d8;
        }
        assert(returned);
        refresh();
        const auto point_for=[&](auto predicate)->std::optional<MillenniumDosMouseState> {
            for(unsigned y=8;y<188;++y) for(unsigned x=0;x<80;++x) {
                if(x*4U<word(0x07e2).value_or(0) || x*4U>word(0x07e4).value_or(0xffff)
                    || y<word(0x07e6).value_or(0) || y>word(0x07e8).value_or(0xffff)) continue;
                const auto hit=std::ranges::find_if(rects,[&](auto r){return contains(r,x,y);});
                if(predicate(hit==rects.end()?std::optional<unsigned>{}:std::optional<unsigned>{*hit}))
                    return MillenniumDosMouseState{static_cast<std::uint16_t>(x*8),static_cast<std::uint16_t>(y),0};
            }
            return std::nullopt;
        };
        const auto list=point_for([&](auto hit){return hit && word(*hit+6)==0x9dcb && bytes[*hit+5]==1;});
        const auto blank=point_for([](auto hit){return !hit;});
        assert(list && blank);
        const auto list_hit=std::ranges::find_if(rects,[&](auto a){return contains(a,list->x/8U,list->y);});
        assert(list_hit!=rects.end());
        hover(*blank,0); hover(*list,bytes[*list_hit+4].value());
        auto pressed=*list; pressed.buttons=1; runtime.set_millennium_dos_mouse_state(pressed);
        bool chose=false,list_open=false;
        for(unsigned i=0;i<8192 && !list_open;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence) continue;
            const auto& q=*c->post_gx_sequence;
            if(q.next_instruction==0x76e8 && q.next_target==0x9dcb) {
                chose=true; pressed.buttons=0; runtime.set_millennium_dos_mouse_state(pressed);
            }
            list_open=chose && q.map_research_list && q.next_instruction==0x760f;
        }
        assert(list_open);
        const bool kind_five_research = std::getenv("EON_TEST_MCGA_KIND_FIVE_RESEARCH");
        const unsigned project_record=kind_five_research ? 0x288cU : 0x2838U;
        const unsigned project_offset=project_record-0x281cU+1U;
        const auto first_progress=bytes[project_record+7];
        assert(first_progress && *first_progress<100);
        if(kind_five_research) assert(bytes[project_record]==5 && bytes[0x9cbd]==4);
        MillenniumDosMouseState project{112,static_cast<std::uint16_t>(kind_five_research?88:64),0};
        runtime.set_millennium_dos_mouse_state(project);
        bool project_hover=false;
        for(unsigned i=0;i<4096 && !project_hover;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence || c->post_gx_sequence->next_instruction!=0x760f
                || c->post_gx_sequence->next_target!=0x9ece) continue;
            refresh(); project_hover=word(0x9726)==(kind_five_research?5U:2U) && word(0x972c)==project_record;
        }
        assert(project_hover);
        project.buttons=1; runtime.set_millennium_dos_mouse_state(project);
        bool clicked=false,selected=false;
        for(unsigned i=0;i<8192 && !selected;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence) continue;
            const auto& q=*c->post_gx_sequence;
            if(q.next_instruction==0x9edb) {
                clicked=true; project.buttons=0; runtime.set_millennium_dos_mouse_state(project);
            }
            if(q.next_instruction==0x7e53) {
                refresh();
                selected=clicked && word(0x12fa)==project_offset && bytes[0x12ff]==bytes[project_record+7];
            }
        }
        assert(selected);
        bool analysis_drawn=false,analysis_returned=false;
        for(unsigned i=0;i<8192 && !analysis_returned;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence) continue;
            const auto& q=*c->post_gx_sequence;
            analysis_drawn |= q.map_analysis_panel && q.analysis_phase==8 && q.next_instruction==0x7f6a;
            analysis_returned=analysis_drawn && q.next_instruction==0x760f;
        }
        assert(analysis_returned);
        refresh();
        const auto back=point_for([](auto hit){return !hit;});
        assert(back);
        auto right=*back; right.buttons=2; runtime.set_millennium_dos_mouse_state(right);
        bool right_entered=false,global_returned=false;
        for(unsigned i=0;i<8192 && !global_returned;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence) continue;
            const auto& q=*c->post_gx_sequence;
            if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                right_entered=true; right.buttons=0; runtime.set_millennium_dos_mouse_state(right);
            }
            if(right_entered && q.next_instruction==0x760f) {
                refresh(); global_returned=word(0x07e6)==8 && word(0x07e8)==0xbc;
            }
        }
        assert(global_returned);
        refresh();
        const auto initial_progress=bytes[project_record+7];
        assert(initial_progress && *initial_progress<100 && word(0x12fa)==project_offset);
        if (std::getenv("EON_TEST_MCGA_TIME_COMPLETION")) {
            const auto time=point_for([&](auto hit){return hit && word(*hit+6)==0x7384;});
            const auto outside=point_for([](auto hit){return !hit;});
            assert(time && outside);
            const auto hit=std::ranges::find_if(rects,[&](auto at) {
                return contains(at,time->x/8U,time->y);
            });
            assert(hit!=rects.end());
            hover(*outside,0); hover(*time,bytes[*hit+4].value());
            const auto generation=runtime.active_runtime_generation();
            const auto init=runtime.initialize_millennium_dos_int1c_bios(generation,0);
            assert(init.accepted);
            auto time_click=*time; time_click.buttons=1; runtime.set_millennium_dos_mouse_state(time_click);
            bool entered=false,completion=false,finished=false;
            std::uint64_t delivery=0;
            for(unsigned i=0;i<8192 && !finished;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                entered |= q.map_function_ten && q.next_instruction==0x73cc;
                if(q.map_function_ten && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                    const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                    assert(tick.accepted);
                }
                completion |= q.next_instruction==0x8823 && q.next_target==0xbcf4;
                if(entered && completion && q.next_instruction!=0x8823) {
                    refresh();
                    finished=bytes[project_record+7]==100 && bytes[0x12ff]==100;
                }
            }
            time_click.buttons=0; runtime.set_millennium_dos_mouse_state(time_click);
            assert(entered && completion && finished && delivery);
            if (kind_five_research) {
                // The first event unlocks the separate production event.
                // It does not itself allocate a type-six command.
                bool bulletin=false, acknowledged=false, returned=false;
                for(unsigned i=0;i<8192 && !returned;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if(!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    if(q.next_instruction==0x73f4 && q.busy_bulletin_wait_phase==2) {
                        bulletin=true;
                        runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,1});
                    }
                    if(bulletin && q.next_instruction==0x73fe) {
                        acknowledged=true;
                        runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,0});
                    }
                    returned=acknowledged && q.next_instruction==0x760f;
                }
                assert(bulletin && acknowledged && returned);
                refresh();
                assert(bytes[project_record+7]==100 && bytes[project_record]==5
                    && word(0x12fa)==project_offset && bytes[project_record+6]==0);
                if (std::getenv("EON_TEST_MCGA_SECONDARY_LIST")) {
                    // The bulletin returns to the Research panel. Exit that
                    // panel before using the Moon Base map hit table.
                    const auto outside=point_for([](auto hit){return !hit;});
                    assert(outside);
                    auto back=*outside; back.buttons=2; runtime.set_millennium_dos_mouse_state(back);
                    bool exited=false,map=false;
                    for(unsigned i=0;i<8192 && !map;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                            exited=true; back.buttons=0; runtime.set_millennium_dos_mouse_state(back);
                        }
                        if(exited && q.next_instruction==0x760f) {
                            refresh(); map=word(0x07e6)==8 && word(0x07e8)==0xbc;
                        }
                    }
                    assert(map); refresh();
                    const auto research=point_for([&](auto hit){return hit && word(*hit+6)==0x7fb0;});
                    assert(research);
                    const auto research_hit=std::ranges::find_if(rects,[&](auto at) {
                        return contains(at,research->x/8U,research->y);
                    });
                    assert(research_hit!=rects.end());
                    hover(*research,bytes[*research_hit+4].value());
                    auto open_panel=*research; open_panel.buttons=1;
                    runtime.set_millennium_dos_mouse_state(open_panel);
                    // The panel is transient: $8142 clears map_research_panel
                    // before the map loop resumes at $760f. Observe its
                    // completed outline at $7fd9 while it still owns the panel.
                    bool panel_clicked=false,panel_ready=false;
                    for(unsigned i=0;i<8192 && !panel_ready;++i) {
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(c && c->post_gx_sequence) {
                            const auto& q=*c->post_gx_sequence;
                            if(q.next_instruction==0x76e8 && q.next_target==0x7fb0) {
                                panel_clicked=true; open_panel.buttons=0;
                                runtime.set_millennium_dos_mouse_state(open_panel);
                            }
                            panel_ready=panel_clicked && q.map_research_panel && q.next_instruction==0x7fd9
                                && q.next_target==0x4c89;
                        }
                        if(!panel_ready) drive();
                    }
                    assert(panel_ready); refresh();
                    bool panel_map=false;
                    for(unsigned i=0;i<8192 && !panel_map;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        panel_map=!q.map_research_panel && q.next_instruction==0x760f
                            && q.next_target==0x7610;
                    }
                    assert(panel_map); refresh();
                    // Select the actual completed S.I.O.S. row in the second list.
                    const auto blank=point_for([](auto hit){return !hit;});
                    const auto list_point=point_for([&](auto hit){return hit && word(*hit+6)==0x9d19;});
                    if (!blank || !list_point) {
                        const auto cp=runtime.millennium_dos_native_process_checkpoint();
                        const auto q=cp && cp->post_gx_sequence ? &*cp->post_gx_sequence : nullptr;
                        std::string detail="Secondary list hit absent: nav="+std::to_string(q?q->map_navigation:0)
                            +" ip="+std::to_string(q?q->next_instruction:0)
                            +" target="+std::to_string(q?q->next_target:0)
                            +" bounds="+std::to_string(word(0x07e6).value_or(0))+"/"+std::to_string(word(0x07e8).value_or(0));
                        for(auto r:rects) detail+=" "+std::to_string(r)+"="+std::to_string(word(r+6).value_or(0));
                        throw std::runtime_error(detail);
                    }
                    const auto hit=std::ranges::find_if(rects,[&](auto at) {
                        return contains(at,list_point->x/8U,list_point->y);
                    });
                    assert(hit!=rects.end());
                    hover(*blank,0); hover(*list_point,bytes[*hit+4].value());
                    auto click=*list_point; click.buttons=1; runtime.set_millennium_dos_mouse_state(click);
                    bool dispatch=false, opened=false;
                    for(unsigned i=0;i<8192 && !opened;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x9d19) {
                            dispatch=true; click.buttons=0; runtime.set_millennium_dos_mouse_state(click);
                        }
                        if(dispatch && q.next_instruction==0x760f && q.next_target==0x9f03) {
                            refresh(); opened=word(0x972a)==0x9a22;
                        }
                    }
                    assert(opened); refresh();
                    // The completed-project list is separate from the
                    // Research list. Selecting its S.I.O.S. row opens $9fcd.
                    std::optional<unsigned> completed_row;
                    for(unsigned n=0;n<23;++n)
                        if(bytes[0x9a22+28*n]==5 && bytes[0x9a28+28*n].has_value()) { completed_row=n; break; }
                    assert(completed_row);
                    MillenniumDosMouseState completed_mouse{static_cast<std::uint16_t>(48U+128U*(*completed_row/13U)),
                        static_cast<std::uint16_t>(72U+8U*(*completed_row%13U)),0};
                    runtime.set_millennium_dos_mouse_state(completed_mouse);
                    bool completed_hover=false;
                    for(unsigned i=0;i<8192 && !completed_hover;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f
                            && c->post_gx_sequence->next_target==0x9f03) {
                            refresh(); completed_hover=word(0x9726)==*completed_row+1U;
                        }
                    }
                    assert(completed_hover);
                    completed_mouse.buttons=1; runtime.set_millennium_dos_mouse_state(completed_mouse);
                    bool completed_click=false, secondary_open=false;
                    for(unsigned i=0;i<8192 && !secondary_open;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x9f1a && q.next_target==0x9ebc) {
                            completed_click=true;
                            // The next list starts at mouse x=64. Release
                            // inside its bounds before its first cursor poll.
                            runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{80,68,0});
                        }
                        secondary_open=completed_click && q.secondary_list_active
                            && q.next_instruction==0x760f && q.next_target==0x9fe1;
                    }
                    assert(secondary_open); refresh();
                    // This list contains destinations, indexed by graphics
                    // number, rather than the completed project itself.
                    std::optional<unsigned> row;
                    for(unsigned n=0;n<38;++n) {
                        const auto graphics=word(0x2aa8+28*n);
                        if(graphics && *graphics>=8 && *graphics<=45) { row=n; break; }
                    }
                    if(!row) {
                        std::string detail="No admitted destination in live secondary list";
                        for(unsigned n=0;n<3;++n) {
                            const unsigned at=0x2aa6+28*n;
                            detail+=" row="+std::to_string(n)+" category="+std::to_string(word(at+2).value_or(65535))
                                +" progress="+std::to_string(bytes[at+7].value_or(255))
                                +" kind="+std::to_string(bytes[at+1].value_or(255));
                        }
                        throw std::runtime_error(detail);
                    }
                    MillenniumDosMouseState row_mouse{static_cast<std::uint16_t>((8+20*(*row/13))*8+4),
                        static_cast<std::uint16_t>((8+*row%13)*8+4),0};
                    runtime.set_millennium_dos_mouse_state(row_mouse);
                    bool hovered=false;
                    for(unsigned i=0;i<8192 && !hovered;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f) {
                            refresh();
                            hovered=word(0x9726)==*row+1 && word(0x972c)==0x2aa6+28*(*row);
                        }
                    }
                    assert(hovered);
                    row_mouse.buttons=1; runtime.set_millennium_dos_mouse_state(row_mouse);
                    bool pressed=false, restored=false;
                    for(unsigned i=0;i<8192 && !restored;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x9fee) {
                            pressed=true; row_mouse.buttons=0; runtime.set_millennium_dos_mouse_state(row_mouse);
                        }
                        restored=pressed && q.next_instruction==0x9ff1;
                    }
                    assert(restored); refresh();
                    assert(bytes[0xda13]==6 && word(0x972c)==0x2aa6+28*(*row));
                    const auto category=word(0x2aa8+28*(*row));
                    assert(category);
                    const auto saved_dx=word(0xda2e), saved_db00=word(0xdb00), saved_db02=word(0xdb02);
                    bool warning=false, visible_warning=false, dismissed=false, returned=false;
                    for(unsigned i=0;i<8192 && !returned;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(c && c->post_gx_sequence) {
                            const auto& q=*c->post_gx_sequence;
                            warning |= q.secondary_assignment_warning_active && q.secondary_assignment_message==0x16b;
                            if(warning && q.next_instruction==0x8332) {
                                const auto view=runtime.millennium_dos_f4_label_presentation();
                                visible_warning=view && view->generation==q.generation
                                    && view->selected_text.size()==5
                                    && view->selected_text.front().text.id=="millennium.dos.assignment.insufficient-data"
                                    && view->selected_text.back().text.id=="millennium.dos.assignment.project-aborted";
                            }
                            if(warning && q.next_instruction==0x8332 && q.secondary_special_wait_released && !dismissed) {
                                dismissed=true; row_mouse.buttons=1; runtime.set_millennium_dos_mouse_state(row_mouse);
                            }
                            if(dismissed && q.next_instruction==0x8335) {
                                row_mouse.buttons=0; runtime.set_millennium_dos_mouse_state(row_mouse);
                            }
                            returned=warning && q.map_research_panel && !q.secondary_list_active
                                && q.next_instruction==0x7fd0 && q.next_target==0x0bd7;
                        }
                    }
                    assert(warning && visible_warning && dismissed && returned); refresh();
                    assert(word(0xda2e)==saved_dx && word(0xdb00)==saved_db00 && word(0xdb02)==saved_db02);
                    std::fprintf(stderr,"Kind-five incomplete destination warning returned via live input\n");
                }
                std::fprintf(stderr,"Kind-five primary Research completed via live input; secondary production remains separate\n");
                if (std::getenv("EON_TEST_MCGA_POST_RESEARCH_TIME")) {
                    // This route returns to the Research panel after the bulletin.
                    // The kind-five route terminates here, before REPEAT_RESEARCH.
                    refresh();
                    const auto blank=point_for([](auto hit){return !hit;});
                    if (!blank) throw std::runtime_error("No post-Research map return point");
                    auto back=*blank; back.buttons=2; runtime.set_millennium_dos_mouse_state(back);
                    bool exited=false,map=false;
                    for(unsigned i=0;i<8192 && !map;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                            exited=true; back.buttons=0; runtime.set_millennium_dos_mouse_state(back);
                        }
                        if(exited && q.next_instruction==0x760f) {
                            refresh(); map=word(0x07e6)==8 && word(0x07e8)==0xbc;
                        }
                    }
                    if(!map) throw std::runtime_error("Research did not return to the global map");
                    const auto time=point_for([&](auto hit){return hit && word(*hit+6)==0x7384;});
                    if(!time) throw std::runtime_error("No Time action after Research");
                    const auto hit=std::ranges::find_if(rects,[&](auto at) {
                        return contains(at,time->x/8U,time->y);
                    });
                    if(hit==rects.end()) throw std::runtime_error("Time action hit is detached");
                    hover(*blank,0); hover(*time,bytes[*hit+4].value());
                    auto click=*time; click.buttons=1; runtime.set_millennium_dos_mouse_state(click);
                    bool time_entered=false,status=false,returned_to_input=false,timed_status=false;
                    std::uint64_t time_ticks=0;
                    unsigned last_ip=0, last_target=0;
                    for(unsigned i=0;i<8192 && !returned_to_input;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        last_ip=q.next_instruction; last_target=q.next_target;
                        const bool time_wait = q.map_function_ten
                            && ((q.next_instruction==0x73cc && q.next_target==0x7bcb)
                                || (q.next_instruction==0x73cf && q.next_target==0xa2a0)
                                || (q.next_instruction==0x73d2 && q.next_target==0));
                        if(time_wait) {
                            const auto driver=runtime.millennium_dos_int1c_driver_state();
                            if(!driver || !driver->bios_initialized || !driver->delivery_ready)
                                throw std::runtime_error("Post-Research Time host clock is suspended");
                            time_entered=true;
                            const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                            if(!tick.accepted) throw std::runtime_error(tick.error);
                            ++time_ticks;
                            if(click.buttons) { click.buttons=0; runtime.set_millennium_dos_mouse_state(click); }
                        }
                        status |= time_entered && (q.next_instruction==0x7be1 || q.next_instruction==0x7be2
                            || q.next_instruction==0x7b75 || q.next_instruction==0x88a5
                            || (q.next_instruction==0x73cf && q.next_target==0xa2a0));
                        if(status && q.next_instruction==0xd3db) {
                            refresh(); timed_status |= bytes[0xa1a1]==0 && bytes[0x40fb]==1
                                && word(0xa19e).value_or(0)>0;
                        }
                        returned_to_input=time_entered && status && !q.map_function_ten && q.next_instruction==0x760f;
                    }
                    if(!time_entered || !time_ticks || !status || !returned_to_input)
                        throw std::runtime_error("Post-Research Time action did not return through status update entered="
                            + std::to_string(time_entered) + " status=" + std::to_string(status)
                            + " ticks=" + std::to_string(time_ticks) + " ip=" + std::to_string(last_ip)
                            + " target=" + std::to_string(last_target));
                    std::fprintf(stderr,"Post-Research MCGA Time returned after %llu ticks; timed animation=%d\n",
                        static_cast<unsigned long long>(time_ticks),timed_status);
                }
                return;
            }
            // The MCGA bulletin's linear screen save precedes rectangle
            // drawing. Stop at the owned $4d33 continuation.
            bool bulletin=false,screen_saved=false;
            for(unsigned i=0;i<8192 && !screen_saved;++i) {
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(c && c->post_gx_sequence && c->post_gx_sequence->busy_bulletin_active) {
                    const auto& q=*c->post_gx_sequence;
                    bulletin |= q.next_instruction==0xbe31 && q.next_target==0x4d2c;
                    screen_saved=bulletin && q.next_instruction==0x4d33 && !q.next_target;
                }
                if (screen_saved) break;
                drive();
            }
            assert(bulletin && screen_saved);
            refresh();
            const auto offset=word(0x010a),segment=word(0x010c);
            assert(offset && segment && *offset<=0x4200);
            const auto memory=runtime.native_runtime_memory_checkpoint(); assert(memory);
            unsigned driver_segment=0;
            for(const auto& cell:memory->initialized_bytes)
                if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented && cell.location.segment==0) {
                    if(cell.location.offset==0x246) driver_segment=(driver_segment&0xff00)|cell.value;
                    if(cell.location.offset==0x247) driver_segment=(driver_segment&0xff)|(cell.value<<8);
                }
            std::vector<std::optional<std::uint8_t>> source(0xbe00),saved(0xbe00);
            const auto display=runtime.native_runtime_display_cells(); assert(display);
            for(const auto& cell:*display) {
                const auto& at=cell.location;
                if(at.address_space!=NativeRuntimeAddressSpace::linear
                    && at.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                const auto physical=at.offset+(at.segment ? std::uint64_t(*at.segment)*16U : 0U);
                if(physical>=0xa2d00 && physical<0xaeb00) source[physical-0xa2d00]=cell.value;
            }
            for(const auto& cell:memory->initialized_bytes) {
                if(cell.location.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                const auto at=cell.location.offset;
                if(cell.location.segment==*segment && at>=*offset && at<*offset+0xbe00)
                    saved[at-*offset]=cell.value;
            }
            assert(std::ranges::all_of(source,[](auto v){return v.has_value();}) && source==saved);
            std::optional<std::uint8_t> fill;
            for(const auto& cell:memory->initialized_bytes)
                if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                    && cell.location.segment==driver_segment && cell.location.offset==0xb4) fill=cell.value;
            assert(fill);
            drive();
            const auto drawn=runtime.millennium_dos_native_process_checkpoint();
            assert(drawn && drawn->post_gx_sequence && drawn->post_gx_sequence->next_instruction==0xbe39
                && drawn->post_gx_sequence->next_target==0x0666);
            const auto pixels=runtime.native_runtime_display_cells(); assert(pixels);
            std::vector<std::optional<std::uint8_t>> screen(64000);
            for(const auto& cell:*pixels) {
                const auto& at=cell.location;
                if(at.address_space!=NativeRuntimeAddressSpace::linear
                    && at.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                const auto physical=at.offset+(at.segment ? std::uint64_t(*at.segment)*16U : 0U);
                if(physical>=0xa0000 && physical<0xafa00) screen[physical-0xa0000]=cell.value;
            }
            for(unsigned y=36;y<126;++y) for(unsigned x=4;x<316;++x) {
                std::optional<std::uint8_t> expected;
                if(y<40 || y>=122) {
                    const unsigned pattern=0x4cd9U+(y<40 ? y-36 : 125-y)*12U;
                    const unsigned col=x-4;
                    const unsigned index=col<4 ? col : col<306 ? 4+(col-4)%2 : 6+col-306;
                    expected=bytes[pattern+index];
                } else if(x<8) expected=bytes[0x4cd1+x-4];
                else if(x>=312) expected=bytes[0x4cd5+x-312];
                else expected=fill;
                assert(expected && screen[y*320+x]==expected);
            }
            bool heading=false, waiting=false, restoring=false, restored=false;
            for(unsigned i=0;i<512 && !restored;++i) {
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                assert(c && c->post_gx_sequence);
                const auto& q=*c->post_gx_sequence;
                heading |= q.next_instruction==0xbe3c;
                if(q.next_instruction==0x73f4 && q.busy_bulletin_wait_phase==2) {
                    waiting=true;
                    runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,1});
                }
                if(q.next_instruction==0x73fe) runtime.set_millennium_dos_mouse_state(MillenniumDosMouseState{320,100,0});
                restoring |= q.next_instruction==0x7401 && q.next_target==0x4bf7;
                restored=restoring && q.next_instruction==0x76e9 && q.next_target==0x0b76;
                if(!restored) drive();
            }
            assert(heading && waiting && restoring && restored);
            const auto restored_pixels=runtime.native_runtime_display_cells(); assert(restored_pixels);
            std::vector<std::optional<std::uint8_t>> restored_screen(0xbe00);
            for(const auto& cell:*restored_pixels) {
                const auto& at=cell.location;
                if(at.address_space!=NativeRuntimeAddressSpace::linear
                    && at.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                const auto physical=at.offset+(at.segment ? std::uint64_t(*at.segment)*16U : 0U);
                if(physical>=0xa2d00 && physical<0xaeb00) restored_screen[physical-0xa2d00]=cell.value;
            }
            assert(restored_screen==source);
            bool map_ready=false;
            for(unsigned i=0;i<8192 && !map_ready;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f) {
                    refresh(); map_ready=word(0x07e6)==8 && word(0x07e8)==0xbc;
                }
            }
            assert(map_ready);
            const auto time_again=point_for([&](auto hit){return hit && word(*hit+6)==0x7384;});
            const auto outside_again=point_for([](auto hit){return !hit;});
            assert(time_again && outside_again);
            const auto time_hit=std::ranges::find_if(rects,[&](auto at) {
                return contains(at,time_again->x/8U,time_again->y);
            });
            assert(time_hit!=rects.end());
            hover(*outside_again,0); hover(*time_again,bytes[*time_hit+4].value());
            auto second_click=*time_again; second_click.buttons=1;
            runtime.set_millennium_dos_mouse_state(second_click);
            bool second_entered=false,second_tick=false,second_return=false;
            for(unsigned i=0;i<8192 && !second_return;++i) {
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(c && c->post_gx_sequence) {
                    const auto& q=*c->post_gx_sequence;
                    second_entered |= q.map_function_ten && q.next_instruction==0x73cc;
                    if(q.map_function_ten && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                        assert(runtime.deliver_millennium_dos_int1c(generation,++delivery).accepted);
                        second_tick=true;
                        second_click.buttons=0; runtime.set_millennium_dos_mouse_state(second_click);
                    }
                    second_return=second_entered && !q.map_function_ten && q.next_instruction==0x760f;
                }
                if(!second_return) drive();
            }
            assert(second_entered && second_tick && second_return);
            refresh(); assert(bytes[0x283f]==100);
            click(MillenniumDosMouseState{16,18,0},0x30,0x6f9a,0xd3d8);
            refresh();
            const auto completed=point_for([&](auto hit){return hit && word(*hit+6)==0x7e42;});
            assert(completed);
            const auto completed_hit=std::ranges::find_if(rects,[&](auto at) {
                return contains(at,completed->x/8U,completed->y);
            });
            assert(completed_hit!=rects.end());
            hover(*completed,bytes[*completed_hit+4].value());
            click(*completed,bytes[*completed_hit+4].value(),0x7e42,0x7f5e);
            const auto full=runtime.millennium_dos_native_process_checkpoint();
            assert(full && full->post_gx_sequence && full->post_gx_sequence->analysis_research
                && full->post_gx_sequence->analysis_phase==8);
            const auto full_view=runtime.millennium_dos_f4_label_presentation();
            assert(full_view && !full_view->selected_text.empty());
            bool panel_return=false;
            for(unsigned i=0;i<4096 && !panel_return;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                panel_return=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0xd3d8;
            }
            assert(panel_return); refresh();
            const auto list=point_for([&](auto hit){return hit && word(*hit+6)==0x9dcb && bytes[*hit+5]==1;});
            const auto blank=point_for([](auto hit){return !hit;});
            assert(list && blank);
            const auto list_hit=std::ranges::find_if(rects,[&](auto at) {
                return contains(at,list->x/8U,list->y);
            });
            assert(list_hit!=rects.end());
            hover(*blank,0); hover(*list,bytes[*list_hit+4].value());
            auto list_click=*list; list_click.buttons=1; runtime.set_millennium_dos_mouse_state(list_click);
            bool list_open=false;
            for(unsigned i=0;i<8192 && !list_open;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                if(q.next_instruction==0x76e8 && q.next_target==0x9dcb) {
                    list_click.buttons=0; runtime.set_millennium_dos_mouse_state(list_click);
                }
                list_open=q.map_research_list && q.next_instruction==0x760f && q.next_target==0x9ece;
            }
            assert(list_open); refresh();
            unsigned index=5;
            for(unsigned n=0;n<5;++n) {
                const auto progress=bytes[0x281c+n*0x1c+7];
                const auto graphics=word(0x281c+n*0x1c+2);
                if(n!=1 && progress && *progress<100 && graphics && *graphics) { index=n; break; }
            }
            assert(index<5);
            const auto record=0x281c+index*0x1c;
            const auto progress=*bytes[record+7];
            const auto project_offset=record-0x281c+1;
            MillenniumDosMouseState next_project{112,static_cast<std::uint16_t>(56+index*8),0};
            runtime.set_millennium_dos_mouse_state(next_project);
            bool preview=false;
            for(unsigned i=0;i<4096 && !preview;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0x760f
                    && c->post_gx_sequence->next_target==0x9ece) {
                    refresh(); preview=word(0x9726)==index+1 && word(0x972c)==record;
                }
            }
            assert(preview);
            next_project.buttons=1; runtime.set_millennium_dos_mouse_state(next_project);
            bool picked=false,analysis=false;
            for(unsigned i=0;i<8192 && !analysis;++i) {
                drive();
                const auto c=runtime.millennium_dos_native_process_checkpoint();
                if(!c || !c->post_gx_sequence) continue;
                const auto& q=*c->post_gx_sequence;
                if(q.next_instruction==0x9edb) {
                    picked=true; next_project.buttons=0; runtime.set_millennium_dos_mouse_state(next_project);
                }
                if(picked && q.next_instruction==0x7f6a && q.map_analysis_panel) {
                    refresh(); analysis=word(0x12fa)==project_offset && bytes[0x12ff]==progress
                        && bytes[record+7]==progress;
                }
            }
            assert(picked && analysis);
            if (std::getenv("EON_TEST_MCGA_REPEAT_RESEARCH")) {
                bool analysis_done=false;
                for(unsigned i=0;i<8192 && !analysis_done;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    analysis_done=c && c->post_gx_sequence && c->post_gx_sequence->next_instruction==0xd3d8;
                }
                if (!analysis_done) throw std::runtime_error("Second analysis did not finish");
                refresh();
                const auto back=point_for([](auto hit){return !hit;});
                if (!back) throw std::runtime_error("No map return point");
                auto right=*back; right.buttons=2; runtime.set_millennium_dos_mouse_state(right);
                bool returning=false, map_ready=false;
                for(unsigned i=0;i<8192 && !map_ready;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if(!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                        returning=true; right.buttons=0; runtime.set_millennium_dos_mouse_state(right);
                    }
                    if(returning && q.next_instruction==0x760f) {
                        refresh(); map_ready=word(0x07e6)==8 && word(0x07e8)==0xbc;
                    }
                }
                if (!map_ready) throw std::runtime_error("Second analysis did not return to global map");
                refresh();
                if(bytes[record+7]!=progress || word(0x12fa)!=project_offset)
                    throw std::runtime_error("Second project was not retained");
                const auto time=point_for([&](auto hit){return hit && word(*hit+6)==0x7384;});
                const auto blank=point_for([](auto hit){return !hit;});
                if (!time || !blank) throw std::runtime_error("No Time action after second selection");
                const auto hit=std::ranges::find_if(rects,[&](auto at){return contains(at,time->x/8U,time->y);});
                if (hit==rects.end()) throw std::runtime_error("Time hit record is unowned");
                hover(*blank,0); hover(*time,bytes[*hit+4].value());
                auto press=*time; press.buttons=1; runtime.set_millennium_dos_mouse_state(press);
                bool entered=false, advanced=false;
                std::uint64_t ticks=0;
                for(unsigned i=0;i<8192 && !advanced;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if (!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    entered |= q.map_function_ten && q.next_instruction==0x73cc;
                    if(q.map_function_ten && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                        const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                        if (!tick.accepted) throw std::runtime_error(tick.error);
                        ++ticks;
                    }
                    if(entered && (q.research_timer_phase==2 || q.next_instruction==0x8823
                        || q.busy_bulletin_active)) {
                        refresh(); advanced=bytes[record+7] && *bytes[record+7]>progress
                            && bytes[0x12ff]==bytes[record+7] && word(0x12fa)==project_offset;
                        if (advanced) {
                            press.buttons=0; runtime.set_millennium_dos_mouse_state(press);
                        }
                    }
                }
                if (!advanced || !ticks) {
                    refresh();
                    const auto stop=runtime.millennium_dos_native_process_checkpoint();
                    const auto q=stop && stop->post_gx_sequence ? &*stop->post_gx_sequence : nullptr;
                    throw std::runtime_error("Second research did not advance: entered="+std::to_string(entered)
                        +" ticks="+std::to_string(ticks)+" ip="+std::to_string(q?q->next_instruction:0)
                        +" phase="+std::to_string(q?q->research_timer_phase:0)
                        +" progress="+std::to_string(bytes[record+7].value_or(255))
                        +" energy="+std::to_string(word(0x12dc).value_or(65535))
                        +" selected="+std::to_string(word(0x12fa).value_or(65535)));
                }
                bool bulletin=false, acknowledged=false, returned=false;
                for(unsigned i=0;i<8192 && !returned;++i) {
                    drive();
                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                    if(!c || !c->post_gx_sequence) continue;
                    const auto& q=*c->post_gx_sequence;
                    if(q.next_instruction==0x73f4 && q.busy_bulletin_wait_phase==2 && !press.buttons) {
                        bulletin=true; press.buttons=1; runtime.set_millennium_dos_mouse_state(press);
                    }
                    if(q.next_instruction==0x73fe && press.buttons) {
                        acknowledged=true; press.buttons=0; runtime.set_millennium_dos_mouse_state(press);
                    }
                    returned=bulletin && acknowledged && q.next_instruction==0x760f;
                }
                if (!returned) throw std::runtime_error("Second research bulletin did not return");
                std::cout<<"Second MCGA Research advanced from "<<unsigned(progress)
                    <<" to 100 and returned via "<<ticks<<" timer deliveries\n";
                if (std::getenv("EON_TEST_MCGA_POST_RESEARCH_TIME")) {
                    // Exit the still-open Research panel using the real right button.
                    refresh();
                    const auto blank=point_for([](auto hit){return !hit;});
                    if (!blank) throw std::runtime_error("No post-Research map return point");
                    auto back=*blank; back.buttons=2; runtime.set_millennium_dos_mouse_state(back);
                    bool exited=false, map=false;
                    for(unsigned i=0;i<8192 && !map;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                            exited=true; back.buttons=0; runtime.set_millennium_dos_mouse_state(back);
                        }
                        if(exited && q.next_instruction==0x760f) {
                            refresh(); map=word(0x07e6)==8 && word(0x07e8)==0xbc;
                        }
                    }
                    if(!map) throw std::runtime_error("Research did not return to the global map");
                    const auto time=point_for([&](auto hit){return hit && word(*hit+6)==0x7384;});
                    if(!time) throw std::runtime_error("No Time action after Research");
                    const auto hit=std::ranges::find_if(rects,[&](auto at) {
                        return contains(at,time->x/8U,time->y);
                    });
                    if(hit==rects.end()) throw std::runtime_error("Time action hit is detached");
                    hover(*blank,0); hover(*time,bytes[*hit+4].value());
                    auto click=*time; click.buttons=1; runtime.set_millennium_dos_mouse_state(click);
                    bool entered=false, status=false, returned_to_input=false;
                    bool timed_status=false;
                    std::uint64_t time_ticks=0;
                    unsigned last_ip=0, last_target=0;
                    // Exercise the same bounded host clock used by SDL while
                    // the native caller advances through the Time action.
                    StandardPcInt1cDeliveryClock host_clock;
                    host_clock.advance(0, generation, false, [](auto, auto) { return false; });
                    const auto previous_delivery=delivery;
                    for(unsigned i=0;i<8192 && !returned_to_input;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        last_ip=q.next_instruction; last_target=q.next_target;
                        const bool time_wait = q.map_function_ten
                            && ((q.next_instruction==0x73cc && q.next_target==0x7bcb)
                                || (q.next_instruction==0x73cf && q.next_target==0xa2a0)
                                || (q.next_instruction==0x73d2 && q.next_target==0));
                        const auto driver=runtime.millennium_dos_int1c_driver_state();
                        const bool ready=driver && driver->bios_initialized && driver->delivery_ready;
                        if(time_wait && !ready)
                            throw std::runtime_error("Post-Research Time host clock is suspended");
                        host_clock.advance((static_cast<std::uint64_t>(i)+1U)*55'000'000U,
                            generation, ready, [&](auto current_generation, auto sequence) {
                                const auto tick=runtime.deliver_millennium_dos_int1c(
                                    current_generation, previous_delivery+sequence);
                                if(!tick.accepted) throw std::runtime_error(tick.error);
                                delivery=previous_delivery+sequence;
                                if(time_wait) { entered=true; ++time_ticks; }
                                return true;
                            });
                        // The clock's sequence is relative to this test phase.
                        // Keep the offset fixed for the next frame.
                        if(time_ticks && click.buttons) {
                            click.buttons=0; runtime.set_millennium_dos_mouse_state(click);
                        }
                        status |= entered && (q.next_instruction==0x7be1 || q.next_instruction==0x7be2
                            || q.next_instruction==0x7b75 || q.next_instruction==0x88a5
                            || (q.next_instruction==0x73cf && q.next_target==0xa2a0));
                        if(status && q.next_instruction==0xd3db) {
                            refresh();
                            timed_status |= bytes[0xa1a1]==0 && bytes[0x40fb]==1
                                && word(0xa19e).value_or(0)>0;
                        }
                        returned_to_input=entered && status && !q.map_function_ten && q.next_instruction==0x760f;
                    }
                    if(!entered || !time_ticks || !status || !returned_to_input)
                        throw std::runtime_error("Post-Research Time action did not return through status update entered="
                            + std::to_string(entered) + " status=" + std::to_string(status)
                            + " ticks=" + std::to_string(time_ticks) + " ip=" + std::to_string(last_ip)
                            + " target=" + std::to_string(last_target));
                    std::cout<<"Post-Research MCGA Time action returned after "<<time_ticks
                        <<" timer deliveries; timed animation observed="<<timed_status<<'\n';
                }
                if (std::getenv("EON_TEST_MCGA_PRODUCTION_PREFIX")) {
                    refresh();
                    const auto blank=point_for([](auto hit){return !hit;});
                    assert(blank);
                    auto back=*blank; back.buttons=2; runtime.set_millennium_dos_mouse_state(back);
                    bool exited=false, map=false;
                    for(unsigned i=0;i<8192 && !map;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x7f75) {
                            exited=true; back.buttons=0; runtime.set_millennium_dos_mouse_state(back);
                        }
                        if(exited && q.next_instruction==0x760f) {
                            refresh(); map=word(0x07e6)==8 && word(0x07e8)==0xbc;
                        }
                    }
                    assert(map);
                    const auto production=point_for([&](auto hit){return hit && word(*hit+6)==0x7fb0;});
                    assert(production);
                    const auto hit=std::ranges::find_if(rects,[&](auto r) {
                        return contains(r,production->x/8U,production->y);
                    });
                    assert(hit!=rects.end());
                    hover(*production,bytes[*hit+4].value());
                    auto press=*production; press.buttons=1; runtime.set_millennium_dos_mouse_state(press);
                    bool entered=false, outline=false;
                    for(unsigned i=0;i<8192 && !outline;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        if(q.next_instruction==0x76e8 && q.next_target==0x7fb0) {
                            entered=true; press.buttons=0; runtime.set_millennium_dos_mouse_state(press);
                        }
                        outline=entered && q.map_research_panel && q.next_instruction==0x7fd9
                            && q.next_target==0x4c89;
                    }
                    refresh();
                    assert(outline && bytes[0x07d8]==0 && bytes[0x75a8]==2);
                    drive();
                    const auto drawn=runtime.millennium_dos_native_process_checkpoint();
                    assert(drawn && drawn->post_gx_sequence
                        && drawn->post_gx_sequence->next_instruction==0x7fea
                        && drawn->post_gx_sequence->next_target==0x06a6);
                    const auto aperture=runtime.native_runtime_memory_checkpoint();
                    assert(aperture);
                    std::optional<unsigned> vlo,vhi;
                    for(const auto& cell:aperture->initialized_bytes)
                        if(cell.location.address_space==NativeRuntimeAddressSpace::dos_segmented
                            && cell.location.segment==0) {
                            if(cell.location.offset==0x246) vlo=cell.value;
                            if(cell.location.offset==0x247) vhi=cell.value;
                        }
                    assert(vlo && vhi);
                    const unsigned vs=*vlo|(*vhi<<8U);
                    std::optional<unsigned> fill,first,last;
                    for(const auto& cell:aperture->initialized_bytes) {
                        if(cell.location.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                        if(cell.location.segment==vs && cell.location.offset==0xb4) fill=cell.value;
                        if(cell.location.segment==0xa000 && cell.location.offset==48*320+160) first=cell.value;
                        if(cell.location.segment==0xa000 && cell.location.offset==140*320+319) last=cell.value;
                    }
                    assert(fill && first==fill && last==fill);
                    bool empty_status=false, returned=false;
                    for(unsigned i=0;i<8192 && !returned;++i) {
                        drive();
                        const auto c=runtime.millennium_dos_native_process_checkpoint();
                        if(!c || !c->post_gx_sequence) continue;
                        const auto& q=*c->post_gx_sequence;
                        empty_status |= q.map_research_panel && q.next_instruction==0x80b1;
                        returned=empty_status && q.next_instruction==0x76e9 && q.next_target==0x0b76;
                    }
                    assert(returned);
                    refresh();
                    assert(word(0x1302)==0 && bytes[0x07d8]==1 && bytes[0x75a9]==0);
                    if (std::getenv("EON_TEST_MCGA_COMPLETED_LIST")) {
                        bool panel_input=false;
                        for(unsigned i=0;i<8192 && !panel_input;++i) {
                            drive();
                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                            panel_input=c && c->post_gx_sequence
                                && c->post_gx_sequence->next_instruction==0x760f;
                        }
                        assert(panel_input);
                        refresh();
                        const auto completed=point_for([&](auto hit){return hit && word(*hit+6)==0x9d19;});
                        assert(completed);
                        hover(*completed,0x40);
                        auto choose=*completed; choose.buttons=1; runtime.set_millennium_dos_mouse_state(choose);
                        bool selected=false, drawn=false;
                        for(unsigned i=0;i<8192 && !drawn;++i) {
                            drive();
                            const auto c=runtime.millennium_dos_native_process_checkpoint();
                            if(!c || !c->post_gx_sequence) continue;
                            const auto& q=*c->post_gx_sequence;
                            if(q.next_instruction==0x76e8 && q.next_target==0x9d19) {
                                selected=true; choose.buttons=0; runtime.set_millennium_dos_mouse_state(choose);
                            }
                            drawn=selected && q.completed_draw_phase && q.next_instruction==0x067b;
                        }
                        assert(drawn);
                        refresh();
                        assert(word(0x2aa0).value_or(0)>0 && word(0x972a)==0x9a22
                            && bytes[0xda13]==0 && bytes[0x07d9]==1);
                        const auto screen=runtime.native_runtime_memory_checkpoint(); assert(screen);
                        std::optional<unsigned> top,side,bottom,interior;
                        for(const auto& cell:screen->initialized_bytes) {
                            if(cell.location.address_space!=NativeRuntimeAddressSpace::dos_segmented) continue;
                            if(cell.location.segment==0xa000 && cell.location.offset==(68-4)*40+24-4) top=cell.value;
                            if(cell.location.segment==0xa000 && cell.location.offset==68*40+24-4) side=cell.value;
                            if(cell.location.segment==0xa000 && cell.location.offset==(68-4+112+7)*40+24-4) bottom=cell.value;
                            if(cell.location.segment==0xa000 && cell.location.offset==69*320+25) interior=cell.value;
                        }
                        assert(top && side && bottom && interior && top==bytes[0x4cd9]
                            && side==bytes[0x4cd1] && bottom==bytes[0x4cd9]);
                        if (std::getenv("EON_TEST_MCGA_COMPLETED_SELECTION")) {
                            bool input=false;
                            for(unsigned i=0;i<8192 && !input;++i) {
                                drive();
                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                input=c && c->post_gx_sequence
                                    && c->post_gx_sequence->next_instruction==0x760f
                                    && c->post_gx_sequence->next_target==0x9f03;
                            }
                            assert(input);
                            MillenniumDosMouseState p{48,72,0};
                            runtime.set_millennium_dos_mouse_state(p);
                            bool hovered=false;
                            for(unsigned i=0;i<8192 && !hovered;++i) {
                                drive();
                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                if(!c || !c->post_gx_sequence
                                    || c->post_gx_sequence->next_instruction!=0x760f
                                    || c->post_gx_sequence->next_target!=0x9f03) continue;
                                refresh(); hovered=word(0x9726)==1;
                            }
                            assert(hovered);
                            const auto kind=bytes[0x9a22]; assert(kind && *kind<0x17);
                            const auto translated=bytes[0x9cb8+*kind]; assert(translated);
                            const unsigned expected=static_cast<unsigned>(*translated)*0x1c+1;
                            p.buttons=1; runtime.set_millennium_dos_mouse_state(p);
                            bool clicked=false, assigned=false;
                            for(unsigned i=0;i<8192 && !assigned;++i) {
                                drive();
                                const auto c=runtime.millennium_dos_native_process_checkpoint();
                                if(!c || !c->post_gx_sequence) continue;
                                const auto& q=*c->post_gx_sequence;
                                if(q.next_instruction==0x9f1a && q.next_target==0x9ebc) {
                                    clicked=true; p.buttons=0; runtime.set_millennium_dos_mouse_state(p);
                                }
                                if(clicked && q.next_instruction==0x9f1d) {
                                    drive(); refresh();
                                    assigned=word(0x1302)==expected && word(0x1300)==0;
                                    assert(assigned);
                                }
                            }
                            assert(assigned);
                            if (std::getenv("EON_TEST_MCGA_COMPLETED_RETURN")) {
                                bool panel=false;
                                for(unsigned i=0;i<8192 && !panel;++i) {
                                    drive();
                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                    panel=c && c->post_gx_sequence && c->post_gx_sequence->map_research_panel;
                                }
                                assert(panel);
                                refresh();
                                assert(word(0x1302)==expected && bytes[0x1306]==0);
                                bool map=false;
                                for(unsigned i=0;i<8192 && !map;++i) {
                                    drive();
                                    const auto c=runtime.millennium_dos_native_process_checkpoint();
                                    if(!c || !c->post_gx_sequence) continue;
                                    const auto& q=*c->post_gx_sequence;
                                    if(!q.map_research_panel && q.next_instruction==0x760f
                                        && q.next_target==0x7610) {
                                        refresh(); map=word(0x07e6)==8 && word(0x07e8)==0xbc;
                                    }
                                }
                                assert(map);
                                std::fprintf(stderr,"Completed MCGA project selected and status returned to map\n");
                            }
                        }
                    }
                }
            }
            return;
        }
        const auto hour=point_for([&](auto hit){return hit && word(*hit+6)==0x7339;});
        const auto outside=point_for([](auto hit){return !hit;});
        assert(hour && outside);
        const auto hour_hit=std::ranges::find_if(rects,[&](auto a){return contains(a,hour->x/8U,hour->y);});
        assert(hour_hit!=rects.end());
        hover(*outside,0); hover(*hour,bytes[*hour_hit+4].value());
        const auto generation=runtime.active_runtime_generation();
        const auto init=runtime.initialize_millennium_dos_int1c_bios(generation,0);
        assert(init.accepted);
        auto hour_click=*hour; hour_click.buttons=1; runtime.set_millennium_dos_mouse_state(hour_click);
        bool entered_hour=false,advanced=false;
        std::uint64_t delivery=0;
        for(unsigned i=0;i<4096 && !advanced;++i) {
            drive();
            const auto c=runtime.millennium_dos_native_process_checkpoint();
            if(!c || !c->post_gx_sequence) continue;
            const auto& q=*c->post_gx_sequence;
            entered_hour |= q.map_function_nine && q.next_instruction==0x73cc;
            if(q.map_function_nine && q.next_instruction==0x73cc && q.next_target==0x7bcb) {
                const auto tick=runtime.deliver_millennium_dos_int1c(generation,++delivery);
                assert(tick.accepted);
            }
            if(entered_hour && q.research_timer_phase==2) {
                refresh(); advanced=bytes[0x283f] && *bytes[0x283f]>*initial_progress
                    && bytes[0x12ff]==bytes[0x283f];
            }
        }
        hour_click.buttons=0; runtime.set_millennium_dos_mouse_state(hour_click);
        assert(advanced);
        return;
    }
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
