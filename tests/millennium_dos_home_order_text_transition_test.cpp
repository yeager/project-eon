#include "engine/millennium_dos_post_gx_table_call_eon.hpp"

#include <cassert>

namespace eon::detail {
bool is_millennium_dos_home_order_text_transition(const MillenniumDosPostGxSequenceCheckpoint&,
    const MillenniumDosPostGxSequenceCheckpoint&);
}

int main() {
    using namespace eon;
    using detail::is_millennium_dos_home_order_text_transition;
    MillenniumDosPostGxSequenceCheckpoint icon;
    icon.generation = 1; icon.game_segment = 0x4000; icon.map_navigation = true;
    icon.next_instruction = 0x76e8; icon.next_target = icon.cx = 0xb145;
    auto caller = icon;
    caller.next_instruction = 0xaebd; caller.next_target = 0x0666;
    caller.si = 4; caller.cx = 0x0e11; caller.ax = 0x3b;
    assert(is_millennium_dos_home_order_text_transition(icon, caller));
    auto invalid = caller; invalid.si = 5;
    assert(!is_millennium_dos_home_order_text_transition(icon, invalid));
    invalid = caller; invalid.cx = 0x0e07;
    assert(!is_millennium_dos_home_order_text_transition(icon, invalid));
    auto stream = caller;
    stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = 0x7000; stream.helper_offset = 0x5a5; stream.remaining = 1;
    assert(is_millennium_dos_home_order_text_transition(caller, stream));
    auto terminal = stream; terminal.helper_offset = 0x5b2;
    auto returned = caller; returned.next_target = 0;
    assert(is_millennium_dos_home_order_text_transition(terminal, returned));
    invalid = terminal; ++invalid.helper_offset;
    assert(!is_millennium_dos_home_order_text_transition(invalid, returned));
    invalid = returned; ++invalid.generation;
    assert(!is_millennium_dos_home_order_text_transition(terminal, invalid));
    auto name = returned;
    name.next_instruction = 0xaec5; name.next_target = 0x0666; name.ax = 0x47;
    assert(is_millennium_dos_home_order_text_transition(returned, name));
    invalid = name; invalid.ax = 0x49;
    assert(!is_millennium_dos_home_order_text_transition(returned, invalid));
    stream = name; stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = 0x7000; stream.helper_offset = 0x5fb; stream.remaining = 1;
    assert(is_millennium_dos_home_order_text_transition(name, stream));
    invalid = stream; invalid.helper_offset = 0x5cf;
    assert(!is_millennium_dos_home_order_text_transition(name, invalid));
    terminal = stream; terminal.helper_offset = 0x604;
    returned = name; returned.next_target = 0;
    assert(is_millennium_dos_home_order_text_transition(terminal, returned));
    invalid = terminal; invalid.stream_call_depth = 1;
    assert(!is_millennium_dos_home_order_text_transition(invalid, returned));
    name.ax = 0x42; stream = name; stream.next_instruction = 0x067b; stream.next_target = 0x05f7;
    stream.helper_segment = 0x7000; stream.helper_offset = 0x5cf; stream.remaining = 1;
    assert(is_millennium_dos_home_order_text_transition(name, stream));
    terminal = stream; terminal.helper_offset = 0x5d5;
    returned = name; returned.next_target = 0;
    assert(is_millennium_dos_home_order_text_transition(terminal, returned));
    auto inline_stream = returned;
    inline_stream.next_instruction = 0x067b; inline_stream.next_target = 0x05f7;
    inline_stream.helper_segment = returned.game_segment; inline_stream.helper_offset = 0xaecb;
    inline_stream.remaining = 1;
    assert(is_millennium_dos_home_order_text_transition(returned, inline_stream));
    invalid = inline_stream; ++invalid.helper_offset;
    assert(!is_millennium_dos_home_order_text_transition(returned, invalid));
    auto colour = inline_stream; colour.helper_offset = 0xaecc;
    auto end = colour; end.helper_offset = 0xaece;
    assert(is_millennium_dos_home_order_text_transition(inline_stream, colour));
    assert(is_millennium_dos_home_order_text_transition(colour, end));
    assert(!is_millennium_dos_home_order_text_transition(inline_stream, end));
    auto resume = returned; resume.next_instruction = 0xaecf;
    assert(is_millennium_dos_home_order_text_transition(end, resume));
    invalid = resume; invalid.next_instruction = 0xaed0;
    assert(!is_millennium_dos_home_order_text_transition(end, invalid));
    auto object_call = resume; object_call.ax = 0x47;
    auto object_return = object_call; object_return.next_instruction = 0xaed8;
    assert(is_millennium_dos_home_order_text_transition(object_call, object_return));
    invalid = object_return; invalid.ax = 0x42;
    assert(!is_millennium_dos_home_order_text_transition(object_call, invalid));
    invalid = object_return; invalid.si += 0x50;
    assert(!is_millennium_dos_home_order_text_transition(object_call, invalid));
    object_call.ax = object_return.ax = 0x42;
    assert(!is_millennium_dos_home_order_text_transition(object_call, object_return));
    object_call = resume; object_call.ax = 0x47;
    object_return = object_call; object_return.next_instruction = 0xaed8;
    auto label_return = object_return; label_return.next_instruction = 0xaede; label_return.ax = 0x6a;
    assert(is_millennium_dos_home_order_text_transition(object_return, label_return));
    invalid = label_return; invalid.ax = 0x6b;
    assert(!is_millennium_dos_home_order_text_transition(object_return, invalid));
    invalid = label_return; invalid.remaining = 1;
    assert(!is_millennium_dos_home_order_text_transition(object_return, invalid));
    invalid = label_return; invalid.stream_call_depth = 1;
    assert(!is_millennium_dos_home_order_text_transition(object_return, invalid));
    auto type_return = label_return; type_return.next_instruction = 0xaee7; type_return.ax = 0x11e;
    assert(is_millennium_dos_home_order_text_transition(label_return, type_return));
    invalid = type_return; invalid.ax = 0x116;
    assert(!is_millennium_dos_home_order_text_transition(label_return, invalid));
    invalid = type_return; invalid.stream_return_frames[0] = 1;
    assert(!is_millennium_dos_home_order_text_transition(label_return, invalid));
    auto category_return = type_return;
    category_return.next_instruction = 0xaf0e;
    category_return.ax = type_return.cx & 0x3fU;
    assert(is_millennium_dos_home_order_text_transition(type_return, category_return));
    invalid = category_return; invalid.ax ^= 1U;
    assert(!is_millennium_dos_home_order_text_transition(type_return, invalid));
    invalid = category_return; invalid.si += 0x50;
    assert(!is_millennium_dos_home_order_text_transition(type_return, invalid));
}
