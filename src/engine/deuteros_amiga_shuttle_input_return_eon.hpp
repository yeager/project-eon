#pragma once

#include "engine/deuteros_amiga_shuttle_return_label_eon.hpp"
#include "engine/deuteros_amiga_shuttle_cursor_eon.hpp"

namespace eon {

struct DeuterosShuttleInputReturnEon {
    bool accepted=false, waiting_for_release=false, graphics_pending=false;
    std::uint64_t generation=0, event_count=0;
    std::uint32_t stop_before=0;
    std::uint16_t input_word=0;
};

// The JMP at $223ea makes $2022a return through the outer $40574
// frame. A held button stays in $1f3ea until a later host event.
[[nodiscard]] inline DeuterosShuttleInputReturnEon advance_shuttle_input_return_eon(
    const DeuterosShuttleModeReturnEon& mode,
    const std::optional<DeuterosShuttlePlanetTextEon>& label,
    std::uint64_t generation, std::uint64_t initial_event,
    const std::optional<DeuterosShuttleInputReturnEon>& waiting,
    std::uint64_t event_count, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    DeuterosShuttleInputReturnEon out;
    if (!mode.accepted || !generation || !initial_event || !event_count
        || mode.value < 0x80000000U || mode.detail != 0x13
        || (mode.cache_updated
            ? (!label || label->stop_before != 0x223e4 || label->index != 0x13
                || mode.stop_before != 0x1fb9a)
            : (label || mode.stop_before != 0x223e4))
        || read(memory,0x1be86,1)!=2 || read(memory,0x222be,1)!=0
        || read(memory,0x1be88,4)!=mode.value || read(memory,0x1be8c,4)!=mode.detail
        || !matches(memory,0x223e4,12,"c8b99dfd1d04570bd8663862e87a1050b339b813081f720556d4437c4bfaca4c")
        || !matches(memory,0x40560,0x30,"62a898922f147e486bd1fc00335f1d728495113b8eb46a5182c5a9331a5d795f")
        || !matches(memory,0x1f3e0,0x18,"9375aa20ec5c6e7b136c76e3abdc7985aa5776d1fd11c59b1312ae154f9e323c")
        || !matches(memory,0x2022a,0xe,"d531500266a7f83626929266c34b919d4f283ea69520dd1dc7e94eede39a4379"))
        return out;
    if (waiting ? (!waiting->accepted || !waiting->waiting_for_release
            || waiting->generation != generation || event_count <= waiting->event_count)
                : event_count != initial_event) return out;
    const auto input=read(memory,0x1ffd4,2), inhibit=read(memory,0x1ee16,1);
    if (!input || !inhibit) return out;
    out.generation=generation;
    out.event_count=event_count;
    out.input_word=static_cast<std::uint16_t>(*input);
    if (!*inhibit && (*input & 3U)) {
        out.accepted=out.waiting_for_release=true;
        out.stop_before=0x1f3ea;
        return out;
    }
    const auto sprite=read(memory,0x1ffd8,1);
    if (!sprite || *sprite > 1) return {};
    if (!*sprite) {
        out.accepted=out.graphics_pending=true;
        out.stop_before=0x20238;
        return out;
    }
    const auto applied=memory.apply({"deuteros-shuttle-input-return-"+std::to_string(generation)
        +"-"+std::to_string(event_count),true,{{1,
        {NativeRuntimeAddressSpace::linear,std::nullopt,0x1ffd9},
        MemoryTransferElementWidth::byte,NativeRuntimeByteOrder::big_endian,0}}});
    if (!applied.accepted) return {};
    out.accepted=true;
    out.stop_before=0x4057a;
    return out;
}

} // namespace eon
