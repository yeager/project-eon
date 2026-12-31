#include "engine/millennium_dos_native_process.hpp"
#include "data/sha256.hpp"
#include "engine/millennium_dos_map_high_gx_geometry.hpp"
#include "engine/millennium_dos_base_status_gx.hpp"
#include "engine/millennium_dos_research_status_sprite_geometry.hpp"
#include "engine/millennium_dos_energy_gx.hpp"
#include "engine/millennium_dos_planet_info_render.hpp"
#include "engine/millennium_dos_secondary_transition.hpp"
#include "engine/millennium_dos_map_target_commit.hpp"

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace eon {
namespace {
constexpr std::uint16_t private_interrupt_site = 0x0129;
constexpr std::uint16_t gx_adapter_call_site = 0xd373;
constexpr std::uint16_t gx_adapter_return_site = 0xd376;
constexpr std::uint16_t gx_mode_read_site = 0xd349;
constexpr std::uint16_t gx_post_mode_read_site = 0xd388;
constexpr std::uint16_t gx_mode_byte_address = 0xda05;
}

namespace detail {
// The home-order host commits the order and $ae89 prefix together. The
// two $0666 calls retain their caller's registers and return at different
// addresses. Keep these returns separate from the generic map text loop.
bool is_millennium_dos_home_order_text_transition(
    const MillenniumDosPostGxSequenceCheckpoint& prior,
    const MillenniumDosPostGxSequenceCheckpoint& next) {
    if (!prior.generation || !prior.game_segment || next.generation != prior.generation
        || next.game_segment != prior.game_segment || !prior.eon_owned || !next.eon_owned
        || prior.original_execution_observed || next.original_execution_observed
        || !prior.map_navigation || !next.map_navigation || prior.stream_call_depth
        || next.stream_call_depth || prior.stream_return_frames != next.stream_return_frames)
        return false;
    const auto object = [](std::uint16_t si) {
        return si >= 4 && (si - 4U) % 0x50U == 0 && (si - 4U) / 0x50U < 32;
    };
    const auto category = [](std::uint16_t cx) {
        return (cx >> 8U) == 0x0e && (cx & 0xffU) >= 8 && (cx & 0xffU) < 46;
    };
    const auto no_stream = [](const auto& s) {
        return !s.helper_segment && !s.helper_offset && !s.remaining && !s.stream_call_depth
            && std::all_of(s.stream_return_frames.begin(), s.stream_return_frames.end(),
                [](std::uint32_t frame) { return frame == 0; });
    };
    // The host enters the object-name stream after the first $0666 return
    // and the $aebd indexed-call setup in one step. The bank offset is
    // checked by begin_millennium_dos_home_order_name before this commit.
    if (prior.next_instruction == 0xaebd && !prior.next_target && prior.ax == 0x3b
        && object(prior.si) && category(prior.cx) && no_stream(prior)
        && next.next_instruction == 0x067b && next.next_target == 0x05f7
        && next.si == prior.si && next.cx == prior.cx && next.remaining == 1
        && next.helper_segment && (next.ax == 0x42 || next.ax == 0x47)
        && next.helper_offset == (next.ax == 0x42 ? 0x5cf : 0x5fb)) return true;
    if (prior.next_instruction == 0x76e8 && prior.next_target == 0xb145 && prior.cx == 0xb145)
        if (no_stream(prior) && no_stream(next) && next.map_navigation
            && ((next.next_instruction == 0xaebd && next.next_target == 0x0666
                    && next.ax == 0x3b && object(next.si) && (next.cx >> 8U) == 0x0e
                    && (next.cx & 0xffU) >= 8 && (next.cx & 0xffU) < 46)
                || (next.next_instruction == 0xb23b && !next.next_target)
                || (next.next_instruction == 0xb234 && next.next_target == 0xae25 && next.ax == 0x10b)))
            return true;
    if (prior.next_instruction == 0x76e8 && prior.next_target == 0xb145 && prior.cx == 0xb145)
        return no_stream(prior) && no_stream(next) && next.next_instruction == 0xaebd
            && next.next_target == 0x0666 && next.ax == 0x3b && object(next.si) && category(next.cx);
    // $b0fe jumps through $b269 to $ae89 with state three.
    // The target byte, rather than the destination category, is in CL.
    if (prior.next_instruction == 0xb0fe && !prior.next_target && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xaebd && next.next_target == 0x0666 && next.ax == 0x3b
        && object(next.si) && (next.cx >> 8U) == 3 && (next.cx & 0xffU) >= 8
        && (next.cx & 0xffU) < 46) return true;
    // Target orders retain state 3 and the destination in CL throughout
    // the two indexed calls. They never enter the home-order inline path.
    const bool target_order = object(prior.si) && (prior.cx >> 8U) == 3
        && (prior.cx & 0xffU) >= 8 && (prior.cx & 0xffU) < 46
        && next.si == prior.si && next.cx == prior.cx;
    if (target_order && (prior.next_instruction == 0xaebd || prior.next_instruction == 0xaec5)
        && prior.next_target == 0x0666 && no_stream(prior)) {
        const unsigned start = prior.next_instruction == 0xaebd && prior.ax == 0x3b ? 0x5a5U
            : prior.next_instruction == 0xaec5 && prior.ax == 0x47 ? 0x5fbU
            : prior.next_instruction == 0xaec5 && prior.ax == 0x42 ? 0x5cfU : 0U;
        return start && next.next_instruction == 0x067b && next.next_target == 0x05f7
            && next.helper_segment && next.helper_offset == start && next.remaining == 1
            && next.ax == prior.ax;
    }
    if (target_order && prior.next_instruction == 0xaebd && !prior.next_target
        && prior.ax == 0x3b && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xaec5 && next.next_target == 0x0666
            && (next.ax == 0x42 || next.ax == 0x47);
    if (target_order && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
        && prior.helper_segment && prior.remaining == 1 && no_stream(next)
        && !next.next_target && next.ax == prior.ax) {
        if (prior.ax == 0x3b && prior.helper_offset == 0x5b2)
            return next.next_instruction == 0xaebd;
        if ((prior.ax == 0x47 && prior.helper_offset == 0x604)
            || (prior.ax == 0x42 && prior.helper_offset == 0x5d5))
            return next.next_instruction == 0xaec5;
    }
    // The target order's $aec5 inline call uses the same executable bytes
    // as the home order, with state 3 retained in CX.
    if (target_order && prior.next_instruction == 0xaec5 && !prior.next_target
        && (prior.ax == 0x42 || prior.ax == 0x47) && no_stream(prior))
        return next.next_instruction == 0x067b && next.next_target == 0x05f7
            && next.helper_segment == prior.game_segment && next.helper_offset == 0xaecb
            && next.remaining == 1 && next.ax == prior.ax;
    if (target_order && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
        && (prior.ax == 0x42 || prior.ax == 0x47) && prior.helper_segment == prior.game_segment && prior.remaining == 1
        && prior.helper_offset == 0xaece && no_stream(next) && next.ax == prior.ax)
        return next.next_instruction == 0xaecf && !next.next_target;
    if (target_order && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
        && (prior.ax == 0x42 || prior.ax == 0x47) && prior.helper_segment == prior.game_segment
        && prior.remaining == 1 && next.ax == prior.ax && (prior.helper_offset == 0xaecb
            || prior.helper_offset == 0xaecc)) {
        const auto offset = static_cast<std::uint16_t>(prior.helper_offset == 0xaecb ? 0xaecc : 0xaece);
        return next.next_instruction == 0x067b && next.next_target == 0x05f7
            && next.helper_segment == prior.helper_segment && next.helper_offset == offset
            && next.remaining == 1;
    }
    if (target_order && prior.next_instruction == 0xaecf && !prior.next_target
        && (prior.ax == 0x42 || prior.ax == 0x47) && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xaed8 && !next.next_target && next.ax == prior.ax;
    if (target_order && prior.next_instruction == 0xaed8 && !prior.next_target
        && (prior.ax == 0x42 || prior.ax == 0x47) && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xaede && !next.next_target && next.ax == 0x6a;
    if (target_order && prior.next_instruction == 0xaede && !prior.next_target
        && prior.ax == 0x6a && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xaee7 && !next.next_target && next.ax == 0x113;
    if (target_order && prior.next_instruction == 0xaee7 && !prior.next_target
        && prior.ax == 0x113 && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xaf0e && !next.next_target && next.ax == (prior.cx & 0x3fU);
    if (prior.next_instruction == 0xb277 && !prior.next_target && !prior.target_order_map_resume
        && !prior.target_order_cursor_destination && !prior.target_order_cursor_saved_si
        && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0x76e9 && next.next_target == 0x0b76
            && next.target_order_map_resume && next.si == prior.si && next.ax == prior.ax
            && next.cx == prior.cx && next.dx == prior.dx;
    if (prior.next_instruction == 0xc86 && !prior.next_target && prior.target_order_cursor_destination
        && prior.target_order_cursor_saved_si && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xb277 && !next.next_target
            && next.si == *prior.target_order_cursor_saved_si && next.ax == prior.ax
            && next.cx == prior.cx && next.dx == prior.dx
            && !next.target_order_cursor_destination && !next.target_order_cursor_saved_si;
    if (prior.next_instruction == 0xc3c && !prior.next_target && prior.target_order_cursor_destination
        && prior.target_order_cursor_saved_si && prior.ax == *prior.target_order_cursor_destination
        && prior.cx == 16 && (prior.dx & 0xffU) == 4 && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xb277 && !next.next_target
            && next.si == *prior.target_order_cursor_saved_si && next.ax == 0x0410
            && next.cx < 8 && next.dx == 0x03c5
            && !next.target_order_cursor_destination && !next.target_order_cursor_saved_si;
    if (prior.next_instruction == 0xc3c && !prior.next_target && prior.target_order_cursor_destination
        && prior.ax == *prior.target_order_cursor_destination && prior.cx == 16 && prior.dx == 1
        && no_stream(prior) && no_stream(next))
        return next.next_instruction == 0xc86 && !next.next_target && !next.cx && !next.dx
            && next.si == 0x96a && next.target_order_cursor_destination == prior.target_order_cursor_destination
            && next.target_order_cursor_saved_si == prior.target_order_cursor_saved_si;
    if (prior.next_instruction == 0xc34 && prior.next_target == 0x4ef
        && !prior.target_order_cursor_destination && no_stream(prior) && no_stream(next)) {
        const auto mode = static_cast<std::uint8_t>(prior.cx);
        const auto y = prior.dx;
        if (mode < 1 || mode > 4 || y < 0x88 || y > 0xbc) return false;
        const auto offset = static_cast<std::uint16_t>(mode == 2
            ? (y / 4U) * 160U + ((y & 3U) << 13U) + prior.ax / 2U
            : y * (mode == 1 ? 320U : mode == 4 ? 80U : 40U) + prior.ax);
        const auto dx = mode == 2 ? static_cast<std::uint16_t>((y & 3U) << 13U)
            : static_cast<std::uint16_t>((y & 0xff00U) | mode);
        return next.next_instruction == 0xc3c && !next.next_target && next.ax == offset
            && next.target_order_cursor_destination == offset && next.cx == 0x10
            && next.dx == dx && next.si == prior.si;
    }
    if (prior.next_instruction == 0xc17 && !prior.next_target && no_stream(prior) && no_stream(next)) {
        const auto mode = static_cast<std::uint8_t>(next.cx);
        const auto shift = mode == 3 ? 3 : mode == 4 ? 2 : 0;
        return mode >= 1 && mode <= 4 && next.next_instruction == 0xc34 && next.next_target == 0x4ef
            && next.ax == (prior.cx >> shift) && next.cx == ((prior.cx & 0xff00U) | mode)
            && next.dx == prior.dx && next.si == prior.si;
    }
    if (prior.next_instruction == 0xc0a && prior.next_target == 0x09fa && prior.ax == 0xa001
        && next.next_instruction == 0xc17 && !next.next_target && !next.ax
        && no_stream(prior) && no_stream(next) && next.si == prior.si) return true;
    if (prior.next_instruction == 0xb274 && !prior.next_target && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xc0a && next.next_target == 0x09fa
        && next.ax == 0xa001 && next.cx == prior.cx && next.dx == prior.dx
        && !prior.target_order_cursor_saved_si && next.target_order_cursor_saved_si == prior.si) return true;
    if (prior.next_instruction == 0xb271 && !prior.next_target
        && next.next_instruction == 0xb274 && !next.next_target && no_stream(prior) && no_stream(next)
        && next.si == prior.si && next.cx == prior.cx && next.dx == prior.dx && next.ax == prior.ax) return true;
    if (prior.next_instruction == 0xb26e && (!prior.next_target || prior.next_target == 0x0b76)
        && no_stream(prior) && no_stream(next) && next.si == prior.si && next.cx == prior.cx
        && next.ax == prior.ax && next.dx == prior.dx
        && ((next.next_instruction == 0xb26e && next.next_target == 0x0b76)
            || (next.next_instruction == 0xb271 && !next.next_target))) return true;
    const auto target_category = [](std::uint16_t cx) {
        return (cx >> 8U) == 3 && (cx & 0xffU) >= 8 && (cx & 0xffU) < 46;
    };
    if (prior.next_instruction == 0xaf0e && !prior.next_target && object(prior.si)
        && target_category(prior.cx) && prior.ax == (prior.cx & 0x3fU)
        && no_stream(prior) && no_stream(next) && next.next_instruction == 0xaf28
        && !next.next_target && next.ax == 0x6c && next.dx
        && next.si == prior.si + 0x10U && next.cx == prior.cx) return true;
    if (prior.next_instruction == 0xaf28 && !prior.next_target && prior.si >= 0x10
        && object(static_cast<std::uint16_t>(prior.si - 0x10U)) && target_category(prior.cx)
        && prior.ax == 0x6c && prior.dx && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xaf2d && !next.next_target && next.ax == prior.ax
        && next.si == prior.si && next.cx == prior.cx && next.dx == prior.dx) return true;
    if (prior.next_instruction == 0xaf2d && !prior.next_target && prior.si >= 0x10
        && object(static_cast<std::uint16_t>(prior.si - 0x10U)) && target_category(prior.cx)
        && prior.ax == 0x6c && prior.dx && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xaf4d && !next.next_target && next.ax <= 255
        && next.si == prior.si + 4U && !next.cx && !next.dx) return true;
    if (prior.next_instruction == 0xaf4d && !prior.next_target && prior.si >= 0x14
        && object(static_cast<std::uint16_t>(prior.si - 0x14U))
        && prior.ax <= 255 && !prior.cx && !prior.dx && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0x0712 && !next.next_target
        && next.dx <= 9 && next.ax == '0' + next.dx && !next.cx && next.si == prior.si) return true;
    // $af10 advances SI to the value fields. The admitted type-six
    // fields are 45 and 0, so $af1f branches to $af28.
    if (prior.next_instruction == 0xaf0e && !prior.next_target && object(prior.si)
        && category(prior.cx) && prior.ax == (prior.cx & 0x3fU)
        && no_stream(prior) && no_stream(next) && next.next_instruction == 0xaf28
        && !next.next_target && next.ax == 0x6c && next.dx == 45
        && next.si == prior.si + 0x10U && next.cx == prior.cx) return true;
    if (prior.next_instruction == 0xaf28 && !prior.next_target && prior.si >= 0x10
        && object(static_cast<std::uint16_t>(prior.si - 0x10U)) && category(prior.cx)
        && prior.ax == 0x6c && prior.dx == 45 && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xaf2d && !next.next_target && next.ax == prior.ax
        && next.si == prior.si && next.cx == prior.cx && next.dx == prior.dx) return true;
    // The first three decimal groups finish before the $af4d tail jump.
    // Their final $700 clears the format flag and leaves CX/DX zero.
    if (prior.next_instruction == 0xaf2d && !prior.next_target && prior.si >= 0x10
        && object(static_cast<std::uint16_t>(prior.si - 0x10U)) && category(prior.cx)
        && prior.ax == 0x6c && prior.dx == 45 && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xaf4d && !next.next_target && next.ax == 45
        && next.si == prior.si + 4U && !next.cx && !next.dx) return true;
    // The tail formatter prepares the final ASCII digit before $712
    // jumps to $77e. The original caller's return is still pending.
    if (prior.next_instruction == 0xaf4d && !prior.next_target && prior.si >= 0x14
        && object(static_cast<std::uint16_t>(prior.si - 0x14U))
        && prior.ax == 45 && !prior.cx && !prior.dx && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0x0712 && !next.next_target && next.ax == '5'
        && next.dx == 5 && !next.cx && next.si == prior.si) return true;
    // The host consumes the separately owned $b26b CALL receipt after
    // $77e draws the final digit. The video handler supplies AX.
    if (prior.next_instruction == 0x0712 && !prior.next_target && prior.si >= 0x14
        && object(static_cast<std::uint16_t>(prior.si - 0x14U))
        && prior.dx <= 9 && prior.ax == '0' + prior.dx && !prior.cx && no_stream(prior) && no_stream(next)
        && next.next_instruction == 0xb26e && !next.next_target && next.si == prior.si
        && next.dx == prior.dx && !next.cx && ((next.ax & 0xffU) == 0x0f || next.ax <= 0xff)) return true;
    if (!object(prior.si) || !category(prior.cx) || next.si != prior.si || next.cx != prior.cx)
        return false;
    // The host services the complete type-six object stream on a private
    // memory copy, including its nested bank call. No intermediate cursor
    // is committed to the native process.
    if (prior.next_instruction == 0xaecf && !prior.next_target && (prior.ax == 0x47 || prior.ax == 0x42)
        && no_stream(prior) && no_stream(next) && next.ax == prior.ax
        && next.next_instruction == 0xaed8 && !next.next_target) return true;
    // $aed8 loads BX=$6a and calls $0666. The host completes the
    // source-bound stream and its nested bank call before this return.
    if (prior.next_instruction == 0xaed8 && !prior.next_target && (prior.ax == 0x47 || prior.ax == 0x42)
        && no_stream(prior) && no_stream(next) && next.ax == 0x6a
        && next.next_instruction == 0xaede && !next.next_target) return true;
    // $aede restores the saved state word ($0e for this type-six order),
    // adds $110 to its low byte,
    // and calls $0666. The host commits the complete indexed call.
    if (prior.next_instruction == 0xaede && !prior.next_target && prior.ax == 0x6a
        && no_stream(prior) && no_stream(next) && next.ax == 0x11e
        && next.next_instruction == 0xaee7 && !next.next_target) return true;
    // $aee7 prints $6b, then $aeed restores CX and masks its low
    // byte to select the object category before restoring DS:SI.
    if (prior.next_instruction == 0xaee7 && !prior.next_target && prior.ax == 0x11e
        && no_stream(prior) && no_stream(next) && next.ax == (prior.cx & 0x3fU)
        && next.next_instruction == 0xaf0e && !next.next_target) return true;
    if ((prior.next_instruction == 0xaebd || prior.next_instruction == 0xaec5)
        && prior.next_target == 0x0666 && no_stream(prior)) {
        const unsigned start = prior.next_instruction == 0xaebd && prior.ax == 0x3b ? 0x5a5U
            : prior.next_instruction == 0xaec5 && prior.ax == 0x42 ? 0x5cfU
            : prior.next_instruction == 0xaec5 && prior.ax == 0x47 ? 0x5fbU : 0U;
        return start && next.next_instruction == 0x067b && next.next_target == 0x05f7
            && next.helper_segment && next.helper_offset == start && next.remaining == 1
            && next.ax == prior.ax;
    }
    if (prior.next_instruction == 0x067b && prior.next_target == 0x05f7
        && prior.helper_segment && prior.remaining == 1 && no_stream(next) && next.ax == prior.ax
        && !next.next_target) {
        if (prior.ax == 0x3b && prior.helper_offset == 0x5b2)
            return next.next_instruction == 0xaebd;
        if ((prior.ax == 0x42 && prior.helper_offset == 0x5d5)
            || (prior.ax == 0x47 && prior.helper_offset == 0x604))
            return next.next_instruction == 0xaec5;
    }
    // $05c2 takes the return address as the inline stream pointer. Its
    // terminator advances that address to $aecf before the caller resumes.
    const bool name_return = prior.ax == 0x42 || prior.ax == 0x47;
    if (prior.next_instruction == 0xaec5 && !prior.next_target && name_return
        && no_stream(prior) && next.next_instruction == 0x067b && next.next_target == 0x05f7
        && next.helper_segment == prior.game_segment && next.helper_offset == 0xaecb
        && next.remaining == 1 && next.ax == prior.ax) return true;
    if (prior.next_instruction == 0x067b && prior.next_target == 0x05f7 && name_return
        && prior.helper_segment == prior.game_segment && prior.remaining == 1 && next.ax == prior.ax) {
        if (prior.helper_offset == 0xaece && no_stream(next))
            return next.next_instruction == 0xaecf && !next.next_target;
        if (prior.helper_offset == 0xaecb || prior.helper_offset == 0xaecc) {
            const auto offset = static_cast<std::uint16_t>(prior.helper_offset == 0xaecb ? 0xaecc : 0xaece);
            return next.next_instruction == 0x067b && next.next_target == 0x05f7
                && next.helper_segment == prior.helper_segment && next.helper_offset == offset
                && next.remaining == 1;
        }
    }
    return prior.next_instruction == 0xaebd && !prior.next_target && prior.ax == 0x3b
        && no_stream(prior) && no_stream(next) && next.next_instruction == 0xaec5
        && next.next_target == 0x0666 && (next.ax == 0x42 || next.ax == 0x47);
}
} // namespace detail

MillenniumDosNativeProcess::MillenniumDosNativeProcess(
    const std::span<const std::uint8_t> game_executable)
    : game_executable_(game_executable) {
    startup_prefix_ = evaluate_millennium_dos_english_startup_prefix(game_executable_);
    if (startup_prefix_->outcome
            != MillenniumDosEnglishStartupPrefixOutcome::first_private_interrupt_boundary
        || startup_prefix_->boundary_address != private_interrupt_site) {
        throw std::runtime_error("Unsupported Millennium DOS native startup entry");
    }
}

MillenniumDosNativeProcess::MillenniumDosNativeProcess(
    const std::span<const std::uint8_t> game_executable,
    const std::span<const std::uint8_t> gx_overlay_executable)
    : game_executable_(game_executable),
      state_(MillenniumDosNativeProcessState::gx_private_interrupt),
      gx_session_(std::make_unique<MillenniumDosGxStartupSession>(
          game_executable, gx_overlay_executable)) {}

MillenniumDosNativeProcess MillenniumDosNativeProcess::startup(
    const std::span<const std::uint8_t> game_executable) {
    return MillenniumDosNativeProcess(game_executable);
}

MillenniumDosNativeProcess MillenniumDosNativeProcess::post_gx_loader(
    const std::span<const std::uint8_t> game_executable,
    const std::span<const std::uint8_t> gx_overlay_executable) {
    return MillenniumDosNativeProcess(game_executable, gx_overlay_executable);
}

MillenniumDosNativeBoundary MillenniumDosNativeProcess::boundary() const {
    switch (state_) {
    case MillenniumDosNativeProcessState::startup_first_private_interrupt:
    case MillenniumDosNativeProcessState::startup_selected_private_interrupt:
    case MillenniumDosNativeProcessState::startup_post_gx_private_interrupt:
    case MillenniumDosNativeProcessState::gx_private_interrupt:
    case MillenniumDosNativeProcessState::gx_post_overlay_private_interrupt:
        return {MillenniumDosNativeBoundaryKind::private_interrupt,
            private_interrupt_site, std::uint8_t{0x91}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_local_return_boundary:
        return {MillenniumDosNativeBoundaryKind::local_return,
            startup_prefix_->boundary_address, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_palette_interrupt_boundary:
        return {MillenniumDosNativeBoundaryKind::bios_interrupt,
            startup_prefix_->boundary_address, std::uint8_t{0x10}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_palette_interrupt_return_observed:
        return {MillenniumDosNativeBoundaryKind::observed_bios_interrupt_return,
            startup_prefix_->boundary_address, std::uint8_t{0x10}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_palette_loop_return_boundary:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x047c,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_palette_caller_return_boundary:
        return {MillenniumDosNativeBoundaryKind::local_return,
            startup_palette_caller_checkpoint_->next_return_address,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary:
        return {MillenniumDosNativeBoundaryKind::dos_interrupt, 0xd201,
            std::uint8_t{0x21}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_game_data_open_boundary:
        return {MillenniumDosNativeBoundaryKind::dos_interrupt, 0xd1d4,
            std::uint8_t{0x21}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_game_data_allocation_boundary:
        return {MillenniumDosNativeBoundaryKind::dos_interrupt, 0xd23e,
            std::uint8_t{0x21}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_mode_file_open_boundary:
        return {MillenniumDosNativeBoundaryKind::dos_interrupt, 0x054d,
            std::uint8_t{0x21}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_mode_file_close_call_boundary:
        return {MillenniumDosNativeBoundaryKind::native_call, 0x1194,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_mode_file_get_vector_boundary:
        return {MillenniumDosNativeBoundaryKind::dos_interrupt, 0x4260,
            std::uint8_t{0x21}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_mode_file_vector_installed:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x11a3,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_tail_mode_call_boundary:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd305,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_int95_boundary:
        return {MillenniumDosNativeBoundaryKind::private_interrupt, 0xcf98,
            std::uint8_t{0x95}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_sibm_voice_load_boundary:
        return {MillenniumDosNativeBoundaryKind::private_interrupt, 0xcf98,
            std::uint8_t{0x95}, std::nullopt, 1};
    case MillenniumDosNativeProcessState::startup_sibm_voices_loaded:
        return {MillenniumDosNativeBoundaryKind::local_return, 0xd0c6,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_voice_call:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd32f,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_voice_video_return:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd332,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_voice_static_data_loaded:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd335,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_voice_gx_loaded:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd340,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_video_helper:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_video_dispatch_->helper_call_address, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_video_helper_return:
        return {MillenniumDosNativeBoundaryKind::native_call_return,
            post_gx_video_dispatch_->helper_call_address, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_display_clear:
        return {MillenniumDosNativeBoundaryKind::local_return,
            static_cast<std::uint16_t>(post_gx_display_clear_->ega ? 0x11b3 : 0x10cc),
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_selector_complete:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd373,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_overlay_complete:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd376,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_game_init:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd17c,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_buffer:
        return {MillenniumDosNativeBoundaryKind::bios_interrupt, 0xd193,
            std::uint8_t{0x15}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_cassette_complete:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd379,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_local_state:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd37c,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_local_record:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd37f,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_timer_hook:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd382,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_keyboard_hook:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd385,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_directory:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x10d3,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_mode_checked:
        return {MillenniumDosNativeBoundaryKind::native_call, post_gx_mode_->next_call,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_video_setup:
        return {MillenniumDosNativeBoundaryKind::bios_interrupt, 0x0476,
            std::uint8_t{0x10}, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_palette_complete:
        return {MillenniumDosNativeBoundaryKind::local_return, 0xd1c3,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_palette_return:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd39d,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_buffer_setup:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x4497,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_buffer_return:
        return {MillenniumDosNativeBoundaryKind::native_call, 0xd3a3,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_index_setup:
        return {MillenniumDosNativeBoundaryKind::native_call, 0x5b37,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_record_loaded:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x44a9,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_record_rendered:
        return {MillenniumDosNativeBoundaryKind::local_return, 0x5b3a,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_caller_prepared:
        return {MillenniumDosNativeBoundaryKind::native_call, 0x5b82,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_prefix:
        return {MillenniumDosNativeBoundaryKind::native_call, 0x076f,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_caller:
        return {MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_mcga_caller_->outcome.instruction_boundary, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_copied:
        return {MillenniumDosNativeBoundaryKind::native_continuation, 0x5b85,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_ega_bridged:
        return {MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_ega_bridge_->alignment.next_instruction_address,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_ega_copied:
        return {MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_ega_copy_->next_instruction, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_ega_returned:
        return {MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_ega_return_->next_instruction, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_changed_dispatched:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_changed_dispatch_->next_call, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_changed_video_returned:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_changed_video_return_->next_call, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_final_video_returned:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_video_boundary:
        return {MillenniumDosNativeBoundaryKind::local_return,
            post_gx_final_video_return_->next_address, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_cleared:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_accumulated:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_pending:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_returned:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_handler_return:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_dispatcher_return:
    case MillenniumDosNativeProcessState::startup_post_gx_mcga_interrupt_return:
        return {MillenniumDosNativeBoundaryKind::native_continuation, post_gx_mcga_workspace_->next_address,
            std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_local_returned:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_local_return_->next_call, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_table_call_->next_call, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_table_prefix_executed:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_table_prefix_->next_call, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed:
        return {MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_drawing_prefix_->next_instruction, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_table_loop_executed:
        return {MillenniumDosNativeBoundaryKind::native_call,
            post_gx_table_loop_->next_instruction, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared:
        return {post_gx_sequence_->next_target ? MillenniumDosNativeBoundaryKind::native_call
                                               : MillenniumDosNativeBoundaryKind::native_continuation,
            post_gx_sequence_->next_instruction, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::gx_mode_byte:
        return {MillenniumDosNativeBoundaryKind::runtime_byte,
            gx_mode_read_site, std::nullopt, gx_mode_byte_address, 0};
    case MillenniumDosNativeProcessState::gx_adapter_return:
        return {MillenniumDosNativeBoundaryKind::native_call_return,
            gx_adapter_call_site, std::nullopt, std::nullopt, 0};
    case MillenniumDosNativeProcessState::gx_post_overlay_call_return: {
        const auto count = gx_session_->observed_post_overlay_call_return_count();
        return {MillenniumDosNativeBoundaryKind::native_call_return,
            static_cast<std::uint16_t>(gx_adapter_return_site + count * 3U),
            std::nullopt, std::nullopt, count};
    }
    case MillenniumDosNativeProcessState::gx_post_overlay_mode_byte:
        return {MillenniumDosNativeBoundaryKind::runtime_byte,
            gx_post_mode_read_site, std::nullopt, gx_mode_byte_address, 1};
    }
    throw std::runtime_error("Unsupported Millennium DOS native process state");
}

void MillenniumDosNativeProcess::apply_startup_writes(
    const MillenniumDosEnglishStartupPrefix& prefix) {
    for (const auto& write : prefix.local_writes) {
        if (write.width != 1 && write.width != 2) {
            throw std::runtime_error("Unsupported Millennium DOS native write width");
        }
        runtime_bytes_[write.address] = static_cast<std::uint8_t>(write.value & 0xffU);
        if (write.width == 2) {
            runtime_bytes_[static_cast<std::uint16_t>(write.address + 1U)] =
                static_cast<std::uint8_t>(write.value >> 8U);
        }
    }
}

void MillenniumDosNativeProcess::observe_private_interrupt_return(
    const std::uint16_t address, const std::uint16_t ax) {
    if (address != private_interrupt_site) {
        throw std::runtime_error("Millennium DOS private return is detached from its INT site");
    }
    if (state_ == MillenniumDosNativeProcessState::startup_first_private_interrupt) {
        startup_first_ax_ = ax;
        startup_prefix_ = evaluate_millennium_dos_english_startup_prefix(
            game_executable_, startup_first_ax_);
        apply_startup_writes(*startup_prefix_);
        state_ = MillenniumDosNativeProcessState::startup_selected_private_interrupt;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_selected_private_interrupt) {
        startup_prefix_ = evaluate_millennium_dos_english_startup_prefix(
            game_executable_, startup_first_ax_, ax);
        apply_startup_writes(*startup_prefix_);
        state_ = startup_prefix_->outcome == MillenniumDosEnglishStartupPrefixOutcome::equal_return
            ? MillenniumDosNativeProcessState::startup_local_return_boundary
            : MillenniumDosNativeProcessState::startup_palette_interrupt_boundary;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::gx_private_interrupt) {
        gx_session_->observe_private_return(ax);
        state_ = MillenniumDosNativeProcessState::gx_mode_byte;
        return;
    }
    throw std::runtime_error("Out-of-order Millennium DOS private return observation");
}

void MillenniumDosNativeProcess::observe_bios_interrupt_return(
    const MillenniumDosNativeBiosInterruptReturnObservation& observation) {
    const auto expected = boundary();
    if (state_ != MillenniumDosNativeProcessState::startup_palette_interrupt_boundary
        || expected.kind != MillenniumDosNativeBoundaryKind::bios_interrupt
        || expected.address != observation.interrupt_instruction_address
        || expected.interrupt != observation.interrupt_number
        || observation.return_instruction_pointer
            != static_cast<std::uint16_t>(expected.address + 2U)
        || !startup_prefix_->first_palette_request) {
        throw std::runtime_error(
            "Millennium DOS BIOS return is detached from the startup palette INT $10 boundary");
    }
    startup_bios_return_ = observation;
    state_ = MillenniumDosNativeProcessState::startup_palette_interrupt_return_observed;
}

std::array<MillenniumDosEgaPaletteRegisterWrite, 16>
MillenniumDosNativeProcess::execute_eon_startup_palette_loop() {
    if (state_ != MillenniumDosNativeProcessState::startup_palette_interrupt_boundary
        || !startup_prefix_ || startup_prefix_->outcome
            != MillenniumDosEnglishStartupPrefixOutcome::palette_bios_interrupt_boundary
        || startup_prefix_->boundary_address != 0x0476
        || startup_prefix_->private_interrupt != 0x91
        || startup_prefix_->first_palette_request
            != std::optional<MillenniumDosEgaPaletteRegisterWrite>{{0, 0}}) {
        throw std::runtime_error("Eon palette adapter is detached from the game startup INT $10 boundary");
    }
    const auto callees = parse_millennium_dos_english_game_startup_callees(game_executable_);
    const auto followups = parse_millennium_dos_english_game_startup_followups(
        game_executable_, callees);
    if (followups.executable_sha256
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || followups.palette_entry_address != 0x0466
        || followups.palette_byte_count != 23
        || followups.palette_table_address != 0x0456
        || followups.palette_initial_cx != 16
        || followups.bios_interrupt != 0x10 || followups.bios_ax != 0x1000
        || followups.palette_return_address != 0x047c) {
        throw std::runtime_error("Eon palette adapter source profile is not admitted");
    }
    std::array<MillenniumDosEgaPaletteRegisterWrite, 16> writes{};
    for (std::size_t index = 0; index < writes.size(); ++index) {
        writes[index] = {static_cast<std::uint8_t>(index),
            followups.palette_table_values[index]};
    }
    startup_palette_register_writes_ = writes;
    state_ = MillenniumDosNativeProcessState::startup_palette_loop_return_boundary;
    return writes;
}

MillenniumDosNativeStartupPaletteCallerCheckpoint
MillenniumDosNativeProcess::execute_eon_startup_palette_caller() {
    if (state_ == MillenniumDosNativeProcessState::startup_local_return_boundary) {
        const auto callees = parse_millennium_dos_english_game_startup_callees(game_executable_);
        const auto followups = parse_millennium_dos_english_game_startup_followups(game_executable_, callees);
        const auto selector = runtime_byte(followups.equal_storage_address);
        if (!startup_prefix_ || startup_prefix_->selected_entry_address != callees.equal_entry_address
            || followups.equal_entry_address != 0x044e || followups.equal_return_address != 0x0455
            || followups.equal_storage_address != 0xda05 || !selector
            || *selector != followups.equal_literal_value || *selector != 1)
            throw std::runtime_error("Eon equal startup caller is detached from its owned selector");
        MillenniumDosNativeStartupPaletteCallerCheckpoint checkpoint;
        checkpoint.caller_entry_address = callees.equal_entry_address;
        checkpoint.selector_value = *selector;
        checkpoint.next_return_address = 0xd1b4;
        checkpoint.exact_caller_admitted = true;
        checkpoint.eon_owned_input = true;
        startup_palette_caller_checkpoint_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_palette_caller_return_boundary;
        return checkpoint;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_palette_loop_return_boundary
        || !startup_prefix_ || startup_prefix_->selected_entry_address != 0xd1b5
        || !startup_palette_register_writes_) {
        throw std::runtime_error("Eon palette caller is detached from the completed palette loop");
    }
    const auto callees = parse_millennium_dos_english_game_startup_callees(game_executable_);
    const auto followups = parse_millennium_dos_english_game_startup_followups(
        game_executable_, callees);
    const auto selector = runtime_byte(callees.other_result_source_address);
    if (callees.other_entry_address != 0xd1b5
        || callees.other_followup_call_address != 0xd1c0
        || callees.other_followup_target_address != followups.palette_entry_address
        || callees.other_result_source_address != 0xda05
        || callees.other_compare_value != 0x02
        || callees.other_equal_store_address != 0x0107
        || callees.other_return_address != 0xd1d0
        || followups.palette_return_address != 0x047c
        || !selector) {
        throw std::runtime_error("Eon palette caller source or owned selector is not admitted");
    }

    MillenniumDosNativeStartupPaletteCallerCheckpoint checkpoint;
    checkpoint.selector_value = *selector;
    checkpoint.exact_caller_admitted = true;
    checkpoint.eon_owned_input = true;
    if (*selector == callees.other_compare_value) {
        const auto low = runtime_byte(callees.other_equal_store_address);
        const auto high = runtime_byte(static_cast<std::uint16_t>(
            callees.other_equal_store_address + 1U));
        if (!low || !high || *low != 0x00 || *high != 0xb8) {
            throw std::runtime_error("Eon palette caller's selected B800h store is not owned");
        }
        checkpoint.optional_store_value = 0xb800;
    }
    startup_palette_caller_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_palette_caller_return_boundary;
    return checkpoint;
}

MillenniumDosNativeStartupDosMemoryRequest
MillenniumDosNativeProcess::execute_eon_startup_memory_prefix(
    const std::uint16_t child_code_segment) {
    if (state_ != MillenniumDosNativeProcessState::startup_palette_caller_return_boundary
        || child_code_segment == 0 || !startup_palette_caller_checkpoint_
        || !startup_palette_caller_checkpoint_->exact_caller_admitted
        || (startup_palette_caller_checkpoint_->next_return_address != 0xd1d0
            && startup_palette_caller_checkpoint_->next_return_address != 0xd1b4)) {
        throw std::runtime_error(
            "Millennium DOS memory request is detached from the title-startup caller return");
    }
    const auto allocation = parse_millennium_dos_startup_allocation_boundary(
        game_executable_);
    if (allocation.continuation_entry_address != 0xd2e5
        || allocation.allocator_call_address != 0xd2e8
        || allocation.allocator_entry_address != 0xd1fa
        || allocation.allocator_first_external_interrupt_site != 0xd201
        || allocation.allocator_first_external_interrupt != 0x21
        || allocation.allocator_first_external_service != 0x4a) {
        throw std::runtime_error(
            "Millennium DOS memory request source path is not admitted");
    }
    MillenniumDosNativeStartupDosMemoryRequest request;
    request.es = child_code_segment;
    request.exact_executable_admitted = true;
    request.exact_continuation_admitted = true;
    startup_dos_memory_request_ = request;
    state_ = MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary;
    return request;
}

MillenniumDosStartupMemoryEonResult
MillenniumDosNativeProcess::prepare_eon_startup_memory_continuation(
    const std::uint16_t child_code_segment, MillenniumDosCompatibilityRunner& runner) {
    if (state_ != MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary
        || child_code_segment == 0 || !startup_dos_memory_request_
        || !startup_dos_memory_request_->exact_executable_admitted
        || !startup_dos_memory_request_->exact_continuation_admitted
        || startup_dos_memory_request_->es != child_code_segment) {
        throw std::runtime_error(
            "Eon startup memory continuation is detached from the $d201 DOS boundary");
    }
    MillenniumDosStartupMemoryEonCompatibilityService service;
    return service.execute(game_executable_, *startup_dos_memory_request_,
        child_code_segment, runner);
}

void MillenniumDosNativeProcess::commit_eon_startup_memory_continuation(
    const MillenniumDosStartupMemoryEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_dos_memory_interrupt_boundary
        || !startup_dos_memory_request_ || !checkpoint.eon_owned_compatibility_semantics
        || checkpoint.historical_dos_equivalence_claimed
        || checkpoint.process_segment != startup_dos_memory_request_->es
        || checkpoint.executable_sha256
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || checkpoint.callee_span_sha256
            != "6a25456c84ea3cad4b462045d75a541b48bd1c73bfc7be746506a4ffd4a7e6ee"
        || checkpoint.helper_span_sha256
            != "06a31ffeae96544b136159050eabb961328023c749e073cd9e9e0b752a905884"
        || checkpoint.filename_span_sha256
            != "91032791cbe9e4cfaa88d2f3d9d4882e58dd66ccfbc8a0c457af21dfcefd63ae"
        || checkpoint.calls.size() != 4
        || !checkpoint.resize_matched_eon_process_block
        || !checkpoint.oversized_allocation_failed_in_eon_arena
        || !checkpoint.invalid_free_failure_ignored || !checkpoint.small_allocation
        || checkpoint.next_open.interrupt_instruction_address != 0xd1d4
        || checkpoint.next_open.ah != 0x3d || checkpoint.next_open.al != 0
        || checkpoint.next_open.ds != checkpoint.process_segment
        || checkpoint.next_open.dx != 0x100d || checkpoint.next_open.file_bytes_read) {
        throw std::runtime_error("Rejected detached Eon startup memory checkpoint");
    }
    startup_memory_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_game_data_open_boundary;
}

MillenniumDosStartupStaticDataEonResult
MillenniumDosNativeProcess::prepare_eon_startup_static_data_continuation(
    const std::span<const std::uint8_t> exact_static_data_bytes,
    MillenniumDosCompatibilityRunner& runner) const {
    if (state_ != MillenniumDosNativeProcessState::startup_game_data_open_boundary
        || !startup_memory_eon_checkpoint_) {
        return {false,
            "Eon static-data continuation is detached from the $d1d4 open boundary", {}};
    }
    MillenniumDosStartupStaticDataEonCompatibilityService service;
    return service.execute(game_executable_, exact_static_data_bytes,
        *startup_memory_eon_checkpoint_, runner);
}

void MillenniumDosNativeProcess::commit_eon_startup_static_data_continuation(
    const MillenniumDosStartupStaticDataEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_game_data_open_boundary
        || !startup_memory_eon_checkpoint_
        || !checkpoint.exact_executable_admitted || !checkpoint.exact_data_leaf_admitted
        || checkpoint.executable_sha256
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || checkpoint.source_size != 12'494
        || checkpoint.source_sha256
            != "1919e5776616ca0ec8b70232c82c152451c4c917791cd84a2eade97c8a47e47d"
        || checkpoint.helper_sha256
            != "41c565c5d5d9ae18b2692a02db5f9fff552fb66b1bb6144404899135f4d85013"
        || checkpoint.rounded_paragraphs != 0x030d
        || !checkpoint.destination_allocation
        || checkpoint.memory_writes.size() != 1
        || checkpoint.memory_writes[0].segment != checkpoint.process_segment
        || checkpoint.memory_writes[0].offset != 0x0116
        || checkpoint.memory_writes[0].value != checkpoint.destination_allocation->segment
        || checkpoint.next_dos_request.instruction_address != 0xd23e
        || checkpoint.next_dos_request.ah != 0x48
        || checkpoint.next_dos_request.bx != 0x00c0
        || checkpoint.original_dos_observed || checkpoint.historical_dos_equivalence_claimed
        || checkpoint.source_bytes_copied || checkpoint.dos_read_performed) {
        throw std::runtime_error("Rejected detached Eon startup static-data checkpoint");
    }
    startup_static_data_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_game_data_allocation_boundary;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcess::prepare_eon_startup_allocations_continuation(
    const std::span<const std::uint8_t> exact_gx_bytes,
    MillenniumDosCompatibilityRunner& runner) const {
    if (state_ != MillenniumDosNativeProcessState::startup_game_data_allocation_boundary
        || !startup_static_data_eon_checkpoint_) {
        return {false,
            "Eon startup allocations are detached from the $d23e boundary", {}};
    }
    const auto mode_byte = runtime_byte(0xda05);
    if (!mode_byte || !startup_palette_caller_checkpoint_
        || !startup_palette_caller_checkpoint_->eon_owned_input
        || startup_palette_caller_checkpoint_->selector_address != 0xda05
        || startup_palette_caller_checkpoint_->selector_value != *mode_byte) {
        return {false,
            "Eon startup selector requires the already-owned CS:$da05 byte", {}};
    }
    MillenniumDosStartupAllocationsEonCompatibilityService service;
    return service.execute(game_executable_, exact_gx_bytes, mode_byte,
        *startup_static_data_eon_checkpoint_, runner);
}

void MillenniumDosNativeProcess::commit_eon_startup_allocations_continuation(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    std::size_t selected_name_index = 3;
    if (checkpoint.mode_byte_value == std::optional<std::uint8_t>{0x01})
        selected_name_index = 0;
    else if (checkpoint.mode_byte_value == std::optional<std::uint8_t>{0x03})
        selected_name_index = 1;
    else if (checkpoint.mode_byte_value == std::optional<std::uint8_t>{0x02})
        selected_name_index = 2;
    static constexpr std::array<std::string_view, 4> selected_filenames{
        "VGATXT.BIN", "EG3TXT.BIN", "TDYTXT.BIN", "EG6TXT.BIN"};
    if (state_ != MillenniumDosNativeProcessState::startup_game_data_allocation_boundary
        || !startup_static_data_eon_checkpoint_
        || !checkpoint.exact_executable_admitted || !checkpoint.exact_gx_leaf_admitted
        || !checkpoint.eon_owned_compatibility_semantics
        || checkpoint.executable_sha256
            != "427574e5f780b2a7b5c4207d167116dc44aea3fb67096fbf12a46c4f544a0a57"
        || checkpoint.gx_source_size != 46'634
        || checkpoint.gx_source_sha256
            != "093f8416de6d23837d2faf82360ef79777c2c2bf146619aafad87626c61ab6fb"
        || checkpoint.helper_sha256
            != "41c565c5d5d9ae18b2692a02db5f9fff552fb66b1bb6144404899135f4d85013"
        || checkpoint.startup_span_sha256
            != "d361a5a813e180f806bbfee814c8812e75ef2e9f106a3da4d93c80e6bfef3e1e"
        || checkpoint.gx_rounded_paragraphs != 0x0b63
        || checkpoint.allocations.size() != 7
        || checkpoint.calls.size() != 10
        || checkpoint.memory_writes.size() != 9
        || checkpoint.next_call_address != 0xd2f5
        || checkpoint.next_call_target != 0x1161
        || !checkpoint.mode_byte_value || !checkpoint.mode_byte_eon_owned
        || checkpoint.mode_byte_address != 0xda05
        || checkpoint.selected_name_address
            != checkpoint.zero_path_evidence.selector_name_addresses[selected_name_index]
        || checkpoint.next_open.instruction_address != 0x054d
        || checkpoint.next_open.ah != 0x3d || checkpoint.next_open.al != 0x02
        || checkpoint.next_open.request_ax != 0x3d02
        || checkpoint.next_open.ds != checkpoint.process_segment
        || checkpoint.next_open.dx != checkpoint.selected_name_address
        || checkpoint.next_open.filename != selected_filenames[selected_name_index]
        || checkpoint.next_open.original_dos_return_observed
        || checkpoint.next_open.file_bytes_read
        || checkpoint.returned_ax == 0 || checkpoint.returned_dx != 0
        || checkpoint.original_dos_observed
        || checkpoint.historical_dos_equivalence_claimed) {
        throw std::runtime_error("Rejected detached Eon startup allocations checkpoint");
    }
    startup_allocations_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_mode_file_open_boundary;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcess::prepare_eon_startup_mode_file_read(
    const std::span<const std::uint8_t> exact_mode_file_bytes) const {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_open_boundary
        || !startup_allocations_eon_checkpoint_) {
        return {false, "Eon mode-file read is detached from the $054d open request", {}};
    }
    MillenniumDosStartupAllocationsEonCompatibilityService service;
    return service.read_selected_mode_file(game_executable_, exact_mode_file_bytes,
        *startup_allocations_eon_checkpoint_);
}

void MillenniumDosNativeProcess::commit_eon_startup_mode_file_read(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_open_boundary
        || !startup_allocations_eon_checkpoint_
        || !checkpoint.mode_file_payload_copied_to_eon_memory
        || checkpoint.mode_file_destination_segment
            != startup_allocations_eon_checkpoint_->allocations.front().segment
        || !((checkpoint.mode_byte_value == 4 && checkpoint.mode_file_bytes_read == 2040
                && checkpoint.mode_file_sha256 == "063eefa58c98360d0ca2b4eaf9a77f8f9d13c619aee605dff6b0d0ee8b4a6b20")
            || (checkpoint.mode_byte_value == 1 && checkpoint.mode_file_bytes_read == 1024
                && checkpoint.mode_file_sha256 == "c31cb760d5f62a21b3baf9c09a6be413514780bd88eeac0273620e81b5d69318"))
        || checkpoint.next_local_call_address != 0x1194
        || checkpoint.next_local_call_target != 0x0596
        || checkpoint.original_dos_observed || checkpoint.historical_dos_equivalence_claimed) {
        throw std::runtime_error("Rejected detached Eon startup mode-file read checkpoint");
    }
    startup_allocations_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_mode_file_close_call_boundary;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcess::prepare_eon_startup_mode_file_close() const {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_close_call_boundary
        || !startup_allocations_eon_checkpoint_) {
        return {false, "Eon mode-file close is detached from the $1194 call boundary", {}};
    }
    MillenniumDosStartupAllocationsEonCompatibilityService service;
    return service.close_selected_mode_file(game_executable_,
        *startup_allocations_eon_checkpoint_);
}

void MillenniumDosNativeProcess::commit_eon_startup_mode_file_close(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_close_call_boundary
        || !startup_allocations_eon_checkpoint_
        || !checkpoint.mode_file_eon_handle_closed
        || checkpoint.mode_file_eon_handle_open
        || !checkpoint.mode_file_eon_close_succeeded
        || checkpoint.mode_file_eon_handle != 1
        || checkpoint.next_eon_continuation_address != 0x4259
        || checkpoint.next_dos_interrupt_address != 0x4260
        || checkpoint.next_dos_ax != 0x3593
        || checkpoint.next_dos_interrupt_number != 0x21
        || checkpoint.original_dos_observed
        || checkpoint.historical_dos_equivalence_claimed) {
        throw std::runtime_error("Rejected detached Eon startup mode-file close checkpoint");
    }
    startup_allocations_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_mode_file_get_vector_boundary;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcess::prepare_eon_mode_file_int93_vector() const {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_get_vector_boundary
        || !startup_allocations_eon_checkpoint_) {
        return {false, "Eon INT 93h installation is detached from the $4260 boundary", {}};
    }
    MillenniumDosStartupAllocationsEonCompatibilityService service;
    return service.install_mode_file_int93_vector(
        game_executable_, *startup_allocations_eon_checkpoint_);
}

void MillenniumDosNativeProcess::commit_eon_mode_file_int93_vector(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_get_vector_boundary
        || !startup_allocations_eon_checkpoint_
        || !checkpoint.mode_file_int93_vector_installed_by_eon
        || checkpoint.mode_file_previous_int93_vector_known
        || checkpoint.mode_file_int93_handler_offset != 0
        || checkpoint.mode_file_int93_handler_segment
            != startup_allocations_eon_checkpoint_->mode_file_destination_segment
        || checkpoint.next_eon_continuation_address != 0x11a3
        || checkpoint.next_dos_interrupt_address != 0
        || checkpoint.original_dos_observed
        || checkpoint.historical_dos_equivalence_claimed) {
        throw std::runtime_error("Rejected detached Eon INT 93h installation checkpoint");
    }
    startup_allocations_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_mode_file_vector_installed;
}

MillenniumDosStartupAllocationsEonResult
MillenniumDosNativeProcess::prepare_eon_startup_tail_mode(
    const std::uint8_t observed_psp_byte) const {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_vector_installed
        || !startup_allocations_eon_checkpoint_) {
        return {false, "Eon PSP tail decode is detached from the $11a3 return", {}};
    }
    MillenniumDosStartupAllocationsEonCompatibilityService service;
    return service.decode_startup_tail_mode(
        game_executable_, *startup_allocations_eon_checkpoint_, observed_psp_byte);
}

void MillenniumDosNativeProcess::commit_eon_startup_tail_mode(
    const MillenniumDosStartupAllocationsEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_mode_file_vector_installed
        || !startup_allocations_eon_checkpoint_
        || !checkpoint.startup_tail_mode_decoded_by_eon
        || !((checkpoint.mode_byte_value == 4 && checkpoint.startup_tail_psp_byte == '4'
                && checkpoint.startup_tail_decoded_mode == 4)
            || (checkpoint.mode_byte_value == 1 && checkpoint.startup_tail_psp_byte == '1'
                && checkpoint.startup_tail_decoded_mode == 1))
        || checkpoint.next_eon_continuation_address != 0xd305
        || checkpoint.next_dos_interrupt_address != 0xd30d
        || checkpoint.next_dos_ax || checkpoint.next_dos_ah != 0x48
        || checkpoint.next_dos_al_known
        || checkpoint.original_dos_observed
        || checkpoint.historical_dos_equivalence_claimed) {
        throw std::runtime_error("Rejected detached Eon startup PSP tail continuation");
    }
    startup_allocations_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_tail_mode_call_boundary;
}

MillenniumDosStartupInt95RequestProfile
MillenniumDosNativeProcess::advance_eon_to_startup_int95_boundary(
    const std::uint8_t selector_value) {
    if (state_ != MillenniumDosNativeProcessState::startup_tail_mode_call_boundary
        || !startup_allocations_eon_checkpoint_
        || !startup_allocations_eon_checkpoint_->startup_tail_mode_decoded_by_eon
        || (selector_value != 4 && selector_value != 1)
        || startup_allocations_eon_checkpoint_->startup_tail_decoded_mode != selector_value
        || !startup_allocations_eon_checkpoint_->mode_file_int93_vector_installed_by_eon) {
        throw std::runtime_error(
            "Millennium DOS INT $95 request is detached from the owned $d305 continuation");
    }
    startup_int95_request_ = parse_millennium_dos_startup_int95_request_profile(
        game_executable_, selector_value);
    state_ = MillenniumDosNativeProcessState::startup_int95_boundary;
    return *startup_int95_request_;
}

void MillenniumDosNativeProcess::commit_eon_sibm_startup(
    const MillenniumDosSibmStartupEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_int95_boundary
        || !startup_int95_request_
        || checkpoint.generation == 0 || checkpoint.driver_segment == 0
        || checkpoint.game_executable_sha256 != startup_int95_request_->executable_sha256
        || checkpoint.function_zero_return_ax != 0
        || checkpoint.function_c_return_ax != 0
        || !checkpoint.function_zero_first_call
        || !checkpoint.pc_speaker_reset_eon_owned
        || !checkpoint.int08_prior_vector_eon_owned
        || !checkpoint.int08_vector_installed_eon_owned
        || checkpoint.original_dos_vector_result_observed
        || checkpoint.original_dos_allocation_result_observed
        || checkpoint.original_process_registers_observed
        || checkpoint.original_dos_equivalence_claimed
        || checkpoint.allocations.size() != 4
        || checkpoint.allocations[0].paragraph_count != 1
        || checkpoint.allocations[1].paragraph_count != 4
        || checkpoint.allocations[2].paragraph_count != 4
        || checkpoint.allocations[3].paragraph_count != 4
        || !checkpoint.stopped_before_function_b
        || checkpoint.next_function_b_request.function_number != 0x000b
        || checkpoint.next_function_b_request.interrupt_number != 0x95
        || checkpoint.next_function_b_request.interrupt_instruction_address != 0xcf98
        || checkpoint.next_function_b_request.filename != "SFX1.VOC"
        || checkpoint.next_function_b_request.entry_index != 1
        || checkpoint.next_function_b_request.stack_words
            != std::array<std::uint16_t, 4>{{0x000b, 0xcfdd,
                checkpoint.next_function_b_request.game_segment, 1}}) {
        throw std::runtime_error("Rejected detached Eon SIBM startup continuation");
    }
    sibm_startup_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_sibm_voice_load_boundary;
}

void MillenniumDosNativeProcess::commit_eon_sibm_voices(
    const MillenniumDosSibmVoiceLoadEonResult& result) {
    if (state_ != MillenniumDosNativeProcessState::startup_sibm_voice_load_boundary
        || !sibm_startup_eon_checkpoint_ || !result.accepted
        || result.entries.size() != 14 || result.next_address != 0xd0c6
        || result.original_dos_results_observed)
        throw std::runtime_error("Rejected detached Eon SIBM voice loading");
    for (std::size_t i = 0; i < result.entries.size(); ++i)
        if (result.entries[i].index != i + 1U || result.entries[i].sample_byte_count == 0)
            throw std::runtime_error("Rejected incomplete Eon SIBM voice table");
    auto checkpoint = result;
    checkpoint.memory_writes.clear();
    sibm_voices_eon_checkpoint_ = std::move(checkpoint);
    state_ = MillenniumDosNativeProcessState::startup_sibm_voices_loaded;
}

void MillenniumDosNativeProcess::commit_eon_post_voice(
    const MillenniumDosStartupPostVoiceCheckpoint& checkpoint) {
    constexpr std::string_view source_hash =
        "4f4183292a9f4e2367e0dc74e7cdff640c2cb0339366eccb6f957716a34536d9";
    if (state_ != MillenniumDosNativeProcessState::startup_sibm_voices_loaded
        || !sibm_voices_eon_checkpoint_ || checkpoint.generation == 0
        || checkpoint.process_segment == 0 || checkpoint.available_paragraphs == 0
        || checkpoint.allocation_result_ax != 8 || checkpoint.free_result_ax != 9
        || checkpoint.next_call_address != 0xd32f || checkpoint.next_call_target != 0x6bf2
        || !checkpoint.allocation_failed_by_eon_policy || !checkpoint.free_rejected_by_eon_policy
        || checkpoint.original_dos_results_observed || game_executable_.size() < 0xd280
        || to_hex(sha256(game_executable_.subspan(0xd1e0, 0xa0))) != source_hash)
        throw std::runtime_error("Rejected detached Eon post-voice continuation");
    post_voice_eon_checkpoint_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_voice_call;
}

MillenniumDosStartupVideoSetupCheckpoint
MillenniumDosNativeProcess::execute_eon_post_voice_video_setup(const std::uint8_t mode) {
    constexpr std::string_view expected =
        "bf0d353003b275fba8578646d26af6cab5dad4d83900b027426fec6d652b6bdd";
    if (state_ != MillenniumDosNativeProcessState::startup_post_voice_call
        || !post_voice_eon_checkpoint_ || game_executable_.size() < 0x6b42
        || to_hex(sha256(game_executable_.subspan(0x6af2, 0x50))) != expected)
        throw std::runtime_error("Rejected detached post-voice video setup");
    MillenniumDosStartupVideoSetupCheckpoint result;
    result.mode = mode;
    switch (mode) {
    case 1: result.cx = 0x6726; result.dx = 0x48; break;
    case 3: result.cx = 0x61b6; result.dx = 0x40; break;
    case 4: result.cx = 0x63b6; result.dx = 0x60; break;
    default:
        result.cx = 0x691e;
        result.dx = 0x28;
        result.fallback_table_writes = true;
        break;
    }
    post_voice_video_setup_ = result;
    state_ = MillenniumDosNativeProcessState::startup_post_voice_video_return;
    return result;
}

void MillenniumDosNativeProcess::commit_eon_post_voice_static_data(
    const MillenniumDosStartupFileReadCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_voice_video_return
        || !startup_static_data_eon_checkpoint_
        || !startup_static_data_eon_checkpoint_->destination_allocation
        || checkpoint.generation == 0
        || checkpoint.destination_segment != startup_static_data_eon_checkpoint_->destination_allocation->segment
        || checkpoint.byte_count != startup_static_data_eon_checkpoint_->source_size
        || checkpoint.source_sha256 != startup_static_data_eon_checkpoint_->source_sha256
        || checkpoint.eon_handle != 1 || !checkpoint.eon_handle_closed
        || checkpoint.original_dos_results_observed || checkpoint.next_call_address != 0xd335
        || checkpoint.next_call_target != 0x11ce)
        throw std::runtime_error("Rejected detached post-voice static data read");
    post_voice_static_data_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_voice_static_data_loaded;
}

void MillenniumDosNativeProcess::commit_eon_post_voice_gx(
    const MillenniumDosStartupFileReadCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_voice_static_data_loaded
        || !post_voice_static_data_ || !startup_allocations_eon_checkpoint_
        || !std::any_of(startup_allocations_eon_checkpoint_->memory_writes.begin(),
            startup_allocations_eon_checkpoint_->memory_writes.end(), [&](const auto& write) {
                return write.segment == startup_allocations_eon_checkpoint_->process_segment
                    && write.offset == 0x0118 && write.value == checkpoint.destination_segment;
            })
        || checkpoint.generation != post_voice_static_data_->generation
        || checkpoint.byte_count != startup_allocations_eon_checkpoint_->gx_source_size
        || checkpoint.source_sha256 != startup_allocations_eon_checkpoint_->gx_source_sha256
        || checkpoint.eon_handle != 1 || !checkpoint.eon_handle_closed
        || checkpoint.original_dos_results_observed || checkpoint.next_call_address != 0xd340
        || checkpoint.next_call_target != 0x0124)
        throw std::runtime_error("Rejected detached post-voice GX read");
    post_voice_gx_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_voice_gx_loaded;
}

void MillenniumDosNativeProcess::advance_eon_to_post_gx_private_interrupt() {
    if (state_ != MillenniumDosNativeProcessState::startup_post_voice_gx_loaded
        || !post_voice_gx_)
        throw std::runtime_error("Post-GX private call is detached from the loaded overlay");
    const auto caller = parse_millennium_dos_startup_post_gx_loader_boundary(game_executable_);
    const auto wrapper = parse_millennium_dos_private_int91_wrapper(game_executable_);
    if (caller.private_call_address != 0xd340 || caller.private_call_target != wrapper.entry_address
        || wrapper.private_interrupt_site != 0x0129 || wrapper.private_interrupt != 0x91)
        throw std::runtime_error("Post-GX private wrapper differs from the admitted caller");
    state_ = MillenniumDosNativeProcessState::startup_post_gx_private_interrupt;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_video_dispatch(
    const MillenniumDosPostGxVideoDispatchEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_private_interrupt
        || !post_voice_gx_ || checkpoint.generation != post_voice_gx_->generation
        || !checkpoint.game_segment || !checkpoint.driver_segment
        || checkpoint.record_offset != 0xd1a0 || !checkpoint.eon_owned_dispatch
        || checkpoint.original_interrupt_observed
        || (checkpoint.handler_address != 0x1199 && checkpoint.handler_address != 0x10b9)
        || checkpoint.helper_call_address != checkpoint.handler_address + 3U
        || checkpoint.helper_address != (checkpoint.handler_address == 0x1199 ? 0x678 : 0x666))
        throw std::runtime_error("Rejected detached post-GX video dispatch");
    post_gx_video_dispatch_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_video_helper;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_video_helper(
    const MillenniumDosPostGxVideoHelperEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_video_helper
        || !post_gx_video_dispatch_
        || checkpoint.generation != post_gx_video_dispatch_->generation
        || checkpoint.driver_segment != post_gx_video_dispatch_->driver_segment
        || checkpoint.next_address != post_gx_video_dispatch_->helper_call_address + 3U
        || !checkpoint.eon_owned || checkpoint.display_effects_applied
        || checkpoint.carry == (checkpoint.returned_ax.has_value() || checkpoint.returned_dx.has_value())
        || checkpoint.returned_ax.has_value() != checkpoint.returned_dx.has_value())
        throw std::runtime_error("Rejected detached post-GX video helper");
    post_gx_video_helper_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_video_helper_return;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_display_clear(
    const MillenniumDosPostGxDisplayClearEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_video_helper_return
        || !post_gx_video_helper_ || post_gx_video_helper_->carry || !post_gx_video_dispatch_
        || checkpoint.generation != post_gx_video_dispatch_->generation
        || checkpoint.driver_segment != post_gx_video_dispatch_->driver_segment
        || checkpoint.target_segment != 0xa000 || checkpoint.target_offset != 0
        || checkpoint.byte_count != 64000 || !checkpoint.eon_owned)
        throw std::runtime_error("Rejected detached post-GX display clear");
    post_gx_display_clear_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_display_clear;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_selector(
    const MillenniumDosPostGxSelectorEonCheckpoint& checkpoint) {
    if ((state_ != MillenniumDosNativeProcessState::startup_post_gx_video_helper_return
            && state_ != MillenniumDosNativeProcessState::startup_post_gx_display_clear)
        || !post_gx_video_helper_ || (!post_gx_video_helper_->carry && !post_gx_display_clear_)
        || !post_gx_video_dispatch_
        || checkpoint.generation != post_gx_video_dispatch_->generation
        || checkpoint.game_segment != post_gx_video_dispatch_->game_segment
        || checkpoint.private_return_ax != (post_gx_video_helper_->carry
            ? post_gx_video_dispatch_->record_byte : 0)
        || checkpoint.next_call != 0xd373 || checkpoint.next_target != 0x6c52
        || !checkpoint.eon_owned_return || checkpoint.original_interrupt_observed)
        throw std::runtime_error("Rejected detached post-GX selector");
    post_gx_selector_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_selector_complete;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_overlay(
    const MillenniumDosPostGxOverlayEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_selector_complete
        || !post_gx_selector_ || !post_voice_gx_
        || checkpoint.generation != post_gx_selector_->generation
        || checkpoint.overlay_segment != post_voice_gx_->destination_segment
        || checkpoint.selected_ax != post_gx_selector_->selected_ax
        || checkpoint.write_count < 9 || checkpoint.write_count > 10
        || checkpoint.next_call != 0xd376 || checkpoint.next_target != 0xd152
        || !checkpoint.eon_owned || checkpoint.original_adapter_return_observed)
        throw std::runtime_error("Rejected detached post-GX overlay continuation");
    post_gx_overlay_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_overlay_complete;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_game_init(
    const MillenniumDosPostGxGameInitEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_overlay_complete
        || !post_gx_overlay_ || !post_gx_selector_
        || checkpoint.generation != post_gx_overlay_->generation
        || checkpoint.game_segment != post_gx_selector_->game_segment
        || checkpoint.next_call != 0xd17c || checkpoint.next_target != 0x942c
        || !checkpoint.eon_owned_vectors || checkpoint.original_dos_observed)
        throw std::runtime_error("Rejected detached post-GX game initialization");
    post_gx_game_init_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_game_init;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_buffer(
    const MillenniumDosPostGxBufferEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_game_init
        || !post_gx_game_init_ || !startup_memory_eon_checkpoint_
        || !startup_memory_eon_checkpoint_->small_allocation
        || checkpoint.generation != post_gx_game_init_->generation
        || checkpoint.game_segment != post_gx_game_init_->game_segment
        || checkpoint.buffer_segment != startup_memory_eon_checkpoint_->small_allocation->segment
        || checkpoint.cleared_bytes != 0xa00 || checkpoint.copied_bytes != 112
        || checkpoint.next_interrupt != 0xd193 || checkpoint.request_ax != 0x011b
        || checkpoint.request_bx != 0xda46 || !checkpoint.eon_owned || checkpoint.original_bios_observed)
        throw std::runtime_error("Rejected detached post-GX buffer initialization");
    post_gx_buffer_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_buffer;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_cassette(
    const MillenniumDosPostGxCassetteEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_buffer || !post_gx_buffer_
        || checkpoint.generation != post_gx_buffer_->generation
        || checkpoint.game_segment != post_gx_buffer_->game_segment
        || checkpoint.first_request_ax != 0x011b || checkpoint.second_request_ax != 0x011c
        || checkpoint.request_bx != 0xda46 || checkpoint.result_ah != 0x86
        || !checkpoint.carry || checkpoint.al_known || checkpoint.original_bios_observed
        || checkpoint.next_call != 0xd379 || checkpoint.next_target != 0x4f08)
        throw std::runtime_error("Rejected detached post-GX cassette policy");
    post_gx_cassette_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_cassette_complete;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_local_state(
    const MillenniumDosPostGxLocalStateEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_cassette_complete
        || !post_gx_cassette_ || checkpoint.generation != post_gx_cassette_->generation
        || checkpoint.game_segment != post_gx_cassette_->game_segment || !checkpoint.eon_owned
        || checkpoint.copied_bytes != 6 || checkpoint.next_call != 0xd37c
        || checkpoint.next_target != 0x4111)
        throw std::runtime_error("Rejected detached post-GX local state");
    post_gx_local_state_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_local_state;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_local_record(
    const MillenniumDosPostGxLocalRecordEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_local_state
        || !post_gx_local_state_ || checkpoint.generation != post_gx_local_state_->generation
        || checkpoint.game_segment != post_gx_local_state_->game_segment || !checkpoint.eon_owned
        || checkpoint.copied_bytes != 4 || checkpoint.next_call != 0xd37f)
        throw std::runtime_error("Rejected detached post-GX local record");
    post_gx_local_record_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_local_record;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_timer_hook(
    const MillenniumDosPostGxTimerHookEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_local_record
        || !post_gx_local_record_ || checkpoint.generation != post_gx_local_record_->generation
        || checkpoint.game_segment != post_gx_local_record_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_bios_observed || checkpoint.next_call != 0xd382
        || checkpoint.next_target != 0x42b2)
        throw std::runtime_error("Rejected detached post-GX timer hook");
    post_gx_timer_hook_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_timer_hook;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_keyboard_hook(
    const MillenniumDosPostGxKeyboardHookEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_timer_hook
        || !post_gx_timer_hook_ || checkpoint.generation != post_gx_timer_hook_->generation
        || checkpoint.game_segment != post_gx_timer_hook_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_interrupt_observed || checkpoint.next_call != 0xd385
        || checkpoint.next_target != 0x107a)
        throw std::runtime_error("Rejected detached post-GX keyboard hook");
    post_gx_keyboard_hook_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_keyboard_hook;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_directory(
    const MillenniumDosPostGxDirectoryEonCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_keyboard_hook
        || !post_gx_keyboard_hook_ || checkpoint.generation != post_gx_keyboard_hook_->generation
        || checkpoint.game_segment != post_gx_keyboard_hook_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_dos_observed || !checkpoint.buffer_segment || checkpoint.entry_count != 180
        || checkpoint.directory_offset != 0x4bd3c || checkpoint.directory_bytes != 2160
        || checkpoint.next_address != 0x10d3 || checkpoint.eon_file_operations != 5)
        throw std::runtime_error("Rejected detached post-GX directory");
    post_gx_directory_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_directory;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mode(
    const MillenniumDosPostGxModeCheckpoint& checkpoint) {
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_mode_checked
        && post_gx_mode_ && post_gx_mode_->mode == 1
        && checkpoint.mode == 1 && checkpoint.generation == post_gx_mode_->generation
        && checkpoint.game_segment == post_gx_mode_->game_segment
        && checkpoint.next_call == 0x10de && checkpoint.next_target == 0x48f5
        && checkpoint.ax == 0 && checkpoint.eon_owned
        && checkpoint.mcga_first_source_offset == 6U && checkpoint.mcga_filename_offset == 0x104aU
        && ((!checkpoint.mcga_eon_file_handle && !checkpoint.mcga_eon_seek_offset
                && !checkpoint.mcga_eon_record_segment && !checkpoint.mcga_eon_payload_bytes
                && !checkpoint.mcga_eon_file_closed && !checkpoint.mcga_eon_palette_prepared)
            || (checkpoint.mcga_eon_file_handle == 1
                && ((!checkpoint.mcga_eon_record_segment && !checkpoint.mcga_eon_payload_bytes
                        && checkpoint.mcga_eon_seek_offset == 6U && !checkpoint.mcga_eon_file_closed)
                    || (post_gx_mode_->mcga_eon_file_handle == 1
                        && post_gx_mode_->mcga_eon_seek_offset == 6U
                        && checkpoint.mcga_eon_record_segment && checkpoint.mcga_eon_payload_bytes
                        && checkpoint.mcga_eon_seek_offset == 34U && !checkpoint.mcga_eon_file_closed)
                    || (post_gx_mode_->mcga_eon_record_segment == checkpoint.mcga_eon_record_segment
                        && post_gx_mode_->mcga_eon_payload_bytes == checkpoint.mcga_eon_payload_bytes
                        && post_gx_mode_->mcga_eon_seek_offset == 34U
                        && checkpoint.mcga_eon_record_segment && checkpoint.mcga_eon_payload_bytes == 3433U
                        && checkpoint.mcga_eon_seek_offset == 3467U && checkpoint.mcga_eon_file_closed)
                    || (post_gx_mode_->mcga_eon_file_closed && checkpoint.mcga_eon_file_closed
                        && !post_gx_mode_->mcga_eon_palette_prepared && checkpoint.mcga_eon_palette_prepared
                        && post_gx_mode_->mcga_eon_record_segment == checkpoint.mcga_eon_record_segment
                        && post_gx_mode_->mcga_eon_payload_bytes == checkpoint.mcga_eon_payload_bytes
                        && checkpoint.mcga_eon_seek_offset == 3467U && checkpoint.mcga_eon_dac_writes.empty())
                    || (post_gx_mode_->mcga_eon_palette_prepared && !post_gx_mode_->mcga_eon_bios_returned
                        && checkpoint.mcga_eon_palette_prepared && checkpoint.mcga_eon_bios_returned
                        && checkpoint.mcga_eon_file_closed && checkpoint.mcga_eon_seek_offset == 3467U
                        && post_gx_mode_->mcga_eon_record_segment == checkpoint.mcga_eon_record_segment
                        && post_gx_mode_->mcga_eon_payload_bytes == checkpoint.mcga_eon_payload_bytes
                        && checkpoint.mcga_eon_dac_writes.size() == 255)
                    || (post_gx_mode_->mcga_eon_bios_returned && checkpoint.mcga_eon_bios_returned
                        && !post_gx_mode_->mcga_eon_loader_return && checkpoint.mcga_eon_loader_return == 0x10e1
                        && checkpoint.mcga_eon_dac_writes == post_gx_mode_->mcga_eon_dac_writes
                        && checkpoint.mcga_eon_file_closed && checkpoint.mcga_eon_palette_prepared
                        && checkpoint.mcga_eon_seek_offset == 3467U)
                    || (post_gx_mode_->mcga_eon_loader_return == 0x10e1
                        && !post_gx_mode_->mcga_eon_caller_return && checkpoint.mcga_eon_caller_return == 0xd394
                        && checkpoint.mcga_eon_loader_return == 0x10e1
                        && checkpoint.mcga_eon_dac_writes == post_gx_mode_->mcga_eon_dac_writes
                        && checkpoint.mcga_eon_bios_returned && checkpoint.mcga_eon_file_closed
                        && checkpoint.mcga_eon_seek_offset == 3467U))))) {
        post_gx_mode_ = checkpoint;
        return;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_directory
        || !post_gx_directory_ || checkpoint.generation != post_gx_directory_->generation
        || checkpoint.game_segment != post_gx_directory_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_bios_observed || checkpoint.original_private_interrupt_observed
        || (checkpoint.mode == 1
            ? checkpoint.boundary != MillenniumDosPostGxModeBoundary::video_driver_call
                || checkpoint.next_call != 0x10de || checkpoint.next_target != 0x48f5
                || checkpoint.ax != 0 || checkpoint.es || checkpoint.bx
            : checkpoint.boundary != MillenniumDosPostGxModeBoundary::video_setup_private_call
                || checkpoint.next_call != 0xd1bd || checkpoint.next_target != 0x0124
                || checkpoint.ax != 4 || checkpoint.es != checkpoint.game_segment
                || checkpoint.bx != 0xd19f))
        throw std::runtime_error("Rejected detached post-GX mode check");
    post_gx_mode_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mode_checked;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_video_setup(
    const MillenniumDosPostGxVideoSetupCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mode_checked
        || !post_gx_mode_ || (post_gx_mode_->mode != 4
            && !(post_gx_mode_->mode == 1 && post_gx_mode_->mcga_eon_caller_return == 0xd394))
        || checkpoint.mode != post_gx_mode_->mode
        || checkpoint.generation != post_gx_mode_->generation
        || checkpoint.game_segment != post_gx_mode_->game_segment || !checkpoint.driver_segment
        || !checkpoint.eon_owned || checkpoint.original_bios_observed
        || checkpoint.next_interrupt != 0x0476 || checkpoint.bios_ax != 0x1000
        || checkpoint.bios_cx != 16 || checkpoint.bios_ds != checkpoint.game_segment
        || checkpoint.bios_si != 0x0457 || (checkpoint.bios_bx & 0xffU) != 0)
        throw std::runtime_error("Rejected detached post-GX video setup");
    post_gx_video_setup_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_video_setup;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_palette(
    const MillenniumDosPostGxPaletteCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_video_setup
        || !post_gx_video_setup_ || checkpoint.generation != post_gx_video_setup_->generation
        || checkpoint.game_segment != post_gx_video_setup_->game_segment
        || game_executable_.size() < 0x0456U - 0x100U + checkpoint.writes.size()
        || checkpoint.mode != post_gx_video_setup_->mode || !checkpoint.eon_owned
        || checkpoint.original_bios_observed || checkpoint.caller_continuation != 0xd1c3
        || checkpoint.final_cx != 0 || checkpoint.final_si != 0x0466
        || (checkpoint.mode == 4 && (!startup_palette_register_writes_
            || checkpoint.writes != *startup_palette_register_writes_))
        || checkpoint.final_bx != static_cast<std::uint16_t>(
            (static_cast<unsigned>(checkpoint.writes.back().color_value) << 8U) | 16U)
        || checkpoint.policy != MillenniumDosPaletteBiosPolicy::eon_preserve_loop_registers)
        throw std::runtime_error("Rejected detached post-GX palette loop");
    for (std::size_t i = 0; i < checkpoint.writes.size(); ++i)
        if (checkpoint.writes[i].register_index != i
            || checkpoint.writes[i].color_value != game_executable_[0x0456U - 0x100U + i])
            throw std::runtime_error("Rejected unordered post-GX palette writes");
    post_gx_palette_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_palette_complete;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_palette_return(
    const MillenniumDosPostGxPaletteReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_palette_complete
        || !post_gx_palette_ || checkpoint.generation != post_gx_palette_->generation
        || checkpoint.game_segment != post_gx_palette_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_bios_observed || checkpoint.ax != (0x1000U | post_gx_palette_->mode)
        || checkpoint.ds != checkpoint.game_segment || checkpoint.es != checkpoint.game_segment
        || checkpoint.next_call != 0xd39d || checkpoint.next_target != 0x446a)
        throw std::runtime_error("Rejected detached post-GX palette return");
    post_gx_palette_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_palette_return;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_buffer_setup(
    const MillenniumDosPostGxBufferSetupCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_palette_return
        || !post_gx_palette_return_ || checkpoint.generation != post_gx_palette_return_->generation
        || checkpoint.game_segment != post_gx_palette_return_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.next_address != 0x4497
        || checkpoint.ax != checkpoint.source_segment || checkpoint.dx != checkpoint.derived_segment)
        throw std::runtime_error("Rejected detached post-GX buffer setup");
    post_gx_buffer_setup_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_buffer_setup;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_buffer_return(
    const MillenniumDosPostGxBufferReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_buffer_setup
        || !post_gx_buffer_setup_ || checkpoint.generation != post_gx_buffer_setup_->generation
        || checkpoint.game_segment != post_gx_buffer_setup_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.ax != 0
        || checkpoint.ds != checkpoint.game_segment || checkpoint.es != checkpoint.game_segment
        || checkpoint.next_call != 0xd3a3 || checkpoint.next_target != 0x5b1f)
        throw std::runtime_error("Rejected detached post-GX buffer return");
    post_gx_buffer_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_buffer_return;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_index_setup(
    const MillenniumDosPostGxIndexSetupCheckpoint& checkpoint) {
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared) {
        const bool energy_direct = post_gx_sequence_ && post_gx_sequence_->map_energy_panel
            && post_gx_sequence_->map_navigation && (post_gx_sequence_->energy_phase == 7
                || post_gx_sequence_->energy_phase == 8) && post_gx_sequence_->next_instruction == 0x5b05
            && post_gx_sequence_->next_target == 0x44a6 && checkpoint.energy_direct;
        const bool base_direct = post_gx_sequence_ && post_gx_sequence_->base_occupied_phase == 1
            && post_gx_sequence_->map_navigation && (post_gx_sequence_->cx == 0x8528 || post_gx_sequence_->cx == 0x8cf9)
            && post_gx_sequence_->next_instruction == 0x5b05 && post_gx_sequence_->next_target == 0x44a6
            && checkpoint.base_direct && !checkpoint.energy_direct;
        const bool research_status = post_gx_sequence_ && post_gx_sequence_->map_research_panel
            && post_gx_sequence_->next_instruction == 0x810b && post_gx_sequence_->next_target == 0x5a9c
            && post_gx_sequence_->ax >= 1 && post_gx_sequence_->ax <= 13;
        const bool panel_geometry = post_gx_sequence_ && ((post_gx_sequence_->next_instruction == 0x7da8
                && post_gx_sequence_->ax == 0) || (post_gx_sequence_->next_instruction == 0x7dca
                && post_gx_sequence_->ax == 2) || (post_gx_sequence_->next_instruction == 0x7df1
                && post_gx_sequence_->ax == 3) || (post_gx_sequence_->next_instruction == 0x7e07
                && post_gx_sequence_->ax == 1) || (post_gx_sequence_->next_instruction == 0x7e29
                && post_gx_sequence_->ax == 4) || (post_gx_sequence_->next_instruction == 0x7e3e
                && post_gx_sequence_->ax == 5))
            && post_gx_sequence_->next_target == 0x5ac4 && post_gx_sequence_->status_panel_init_level <= 2
            && post_gx_sequence_->status_panel_init_bx;
        if (!post_gx_sequence_ || (!panel_geometry && !energy_direct && !base_direct && !research_status && post_gx_sequence_->next_target != 0x5b1f)
            || (checkpoint.energy_direct != energy_direct)
            || (checkpoint.base_direct != base_direct)
            || (checkpoint.research_status != research_status)
            || (post_gx_sequence_->map_planet_panel
                && (checkpoint.energy_direct
                    || !((post_gx_sequence_->next_instruction == 0x843f && post_gx_sequence_->next_target == 0x5b1f
                            && post_gx_sequence_->ax == 0x0c && checkpoint.index == 0x0c)
                        || (post_gx_sequence_->next_instruction == 0x5ab8
                            && post_gx_sequence_->next_target == 0x5b1f && post_gx_sequence_->ax == 0x44
                            && post_gx_sequence_->planet_decimal_field == 2 && checkpoint.index == 0x44))))
            || checkpoint.generation != post_gx_sequence_->generation
            || checkpoint.game_segment != post_gx_sequence_->game_segment || !checkpoint.eon_owned
            || checkpoint.original_execution_observed
            || checkpoint.index != (research_status ? 0x7cU + post_gx_sequence_->ax : panel_geometry ? 0x26U + 3U * post_gx_sequence_->ax
                + post_gx_sequence_->status_panel_init_level : post_gx_sequence_->ax)
            || (post_gx_sequence_->next_instruction == 0x7a99
                && (!post_gx_sequence_->map_high_navigation || checkpoint.index < 0x38 || checkpoint.index > 0x47))
            || checkpoint.index >= 180 || checkpoint.count != 180
            || checkpoint.scaled_offset != checkpoint.index * 6U || checkpoint.next_call != ((energy_direct || base_direct || research_status) ? 0x5b05 : 0x5b37)
            || checkpoint.next_target != 0x44a6)
            throw std::runtime_error("Rejected detached post-GX sequence index");
        post_gx_index_setup_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_index_setup;
        return;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_buffer_return
        || !post_gx_buffer_return_ || checkpoint.generation != post_gx_buffer_return_->generation
        || checkpoint.game_segment != post_gx_buffer_return_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.index != 0 || checkpoint.count != 180
        || checkpoint.energy_direct
        || checkpoint.scaled_offset != 0 || checkpoint.next_call != 0x5b37
        || checkpoint.next_target != 0x44a6)
        throw std::runtime_error("Rejected detached post-GX index setup");
    post_gx_index_setup_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_index_setup;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_record_load(
    const MillenniumDosPostGxRecordLoadCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_index_setup
        || !post_gx_index_setup_ || checkpoint.generation != post_gx_index_setup_->generation
        || checkpoint.game_segment != post_gx_index_setup_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_dos_observed || checkpoint.index != post_gx_index_setup_->index
        || checkpoint.energy_direct != post_gx_index_setup_->energy_direct
        || checkpoint.base_direct != post_gx_index_setup_->base_direct
        || checkpoint.research_status != post_gx_index_setup_->research_status
        || !checkpoint.buffer_segment || checkpoint.source_offset < 6 || !checkpoint.payload_bytes
        || (checkpoint.index == 0 && (checkpoint.source_offset != 6 || checkpoint.payload_bytes != 3433))
        || checkpoint.next_address != 0x44a9)
        throw std::runtime_error("Rejected detached post-GX record load");
    post_gx_record_load_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_record_loaded;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_record_render(
    const MillenniumDosPostGxRecordRenderCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_record_loaded
        || !post_gx_record_load_ || checkpoint.generation != post_gx_record_load_->generation
        || checkpoint.game_segment != post_gx_record_load_->game_segment
        || checkpoint.index != post_gx_record_load_->index || !checkpoint.eon_owned
        || checkpoint.energy_direct != post_gx_record_load_->energy_direct
        || checkpoint.base_direct != post_gx_record_load_->base_direct
        || checkpoint.research_status != post_gx_record_load_->research_status
        || checkpoint.original_execution_observed || !checkpoint.decoded_segment
        || !checkpoint.planar_segment || !checkpoint.width || !checkpoint.height
        || (checkpoint.mcga ? checkpoint.plane_stride != 0
            : checkpoint.plane_stride != static_cast<unsigned>(checkpoint.width) * ((checkpoint.height + 3U) / 4U))
        || static_cast<unsigned>(checkpoint.plane_stride) * 4U > 0x0fa10U
        || (post_gx_record_load_->index == 0 && (checkpoint.width != 33 || checkpoint.height != 240
            || (!checkpoint.mcga && checkpoint.plane_stride != 1980)))
        || checkpoint.next_address != ((checkpoint.energy_direct || checkpoint.base_direct || checkpoint.research_status) ? 0x5b08 : 0x5b3a))
        throw std::runtime_error("Rejected detached post-GX record rendering");
    post_gx_record_render_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_record_rendered;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_caller_preparation(
    const MillenniumDosPostGxCallerPreparationCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_record_rendered
        || !post_gx_record_render_ || checkpoint.generation != post_gx_record_render_->generation
        || checkpoint.game_segment != post_gx_record_render_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.index != post_gx_record_render_->index || checkpoint.ax != 6
        || checkpoint.energy_direct != post_gx_record_render_->energy_direct
        || checkpoint.research_status != post_gx_record_render_->research_status
        || checkpoint.next_call != 0x5b82 || checkpoint.next_target != 0x0124)
        throw std::runtime_error("Rejected detached post-GX caller preparation");
    post_gx_caller_preparation_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_caller_prepared;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_return(
    const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_copied
        || !post_gx_mcga_copy_ || checkpoint.generation != post_gx_mcga_copy_->generation
        || checkpoint.game_segment != post_gx_mcga_copy_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed
        || checkpoint.value_changed != (checkpoint.ax != checkpoint.previous_value)
        || checkpoint.next_instruction != (checkpoint.value_changed ? 0xd52c : 0x5b94))
        throw std::runtime_error("Rejected detached MCGA game return");
    post_gx_ega_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_ega_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_copy(const MillenniumDosPostGxMcgaCopy& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_caller
        || !post_gx_mcga_caller_ || checkpoint.generation != post_gx_mcga_caller_->generation
        || checkpoint.game_segment != post_gx_mcga_caller_->game_segment
        || checkpoint.driver_segment != post_gx_mcga_caller_->driver_segment
        || !post_gx_mcga_prefix_ || checkpoint.return_ip != post_gx_mcga_prefix_->return_ip
        || checkpoint.bytes_written > 1'048'576U)
        throw std::runtime_error("Rejected detached MCGA copy");
    post_gx_mcga_copy_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_copied;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_caller(
    const MillenniumDosPostGxMcgaCaller& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_prefix
        || !post_gx_mcga_prefix_ || checkpoint.generation != post_gx_mcga_prefix_->generation
        || checkpoint.game_segment != post_gx_mcga_prefix_->game_segment
        || checkpoint.driver_segment != post_gx_mcga_prefix_->driver_segment
        || checkpoint.return_ip != post_gx_mcga_prefix_->return_ip
        || (checkpoint.outcome.caller_return_ip
            && *checkpoint.outcome.caller_return_ip != post_gx_mcga_prefix_->return_ip)
        || (checkpoint.outcome.instruction_boundary != 0x079c
            && checkpoint.outcome.instruction_boundary != 0x07b4
            && checkpoint.outcome.instruction_boundary != 0x07b5
            && checkpoint.outcome.instruction_boundary != 0x07a0))
        throw std::runtime_error("Rejected detached MCGA caller");
    post_gx_mcga_caller_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_caller;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_prefix(
    const MillenniumDosPostGxMcgaPrefix& checkpoint) {
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && (post_gx_sequence_->next_instruction == 0x6b0f || post_gx_sequence_->next_instruction == 0x5d7f)
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.return_ip == post_gx_sequence_->next_instruction + 3U
        && checkpoint.setup.initial_registers.es == checkpoint.game_segment
        && checkpoint.setup.initial_registers.bx == 0x6a62
        && checkpoint.setup.initial_registers.sp == 0xfec && !checkpoint.effects.id.empty()) {
        post_gx_mcga_prefix_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_prefix;
        return;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_caller_prepared
        || !post_gx_caller_preparation_ || !post_gx_record_render_
        || checkpoint.setup.initial_registers.es != post_gx_caller_preparation_->game_segment
        || checkpoint.setup.initial_registers.bx != 0x4354
        || checkpoint.setup.initial_registers.sp != 0x0fec
        || checkpoint.setup.word_reads.size() != 5 || checkpoint.setup.byte_reads.size() != 2
        || checkpoint.effects.id.empty())
        throw std::runtime_error("Rejected detached post-GX MCGA prefix");
    post_gx_mcga_prefix_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_prefix;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_sprite_resume(
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_copied
        || !post_gx_sequence_ || !post_gx_mcga_copy_ || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.generation != post_gx_sequence_->generation
        || checkpoint.game_segment != post_gx_sequence_->game_segment
        || !((post_gx_sequence_->next_instruction == 0x6b0f && post_gx_mcga_copy_->return_ip == 0x6b12)
            || (post_gx_sequence_->next_instruction == 0x5d7f && post_gx_mcga_copy_->return_ip == 0x5d82)))
        throw std::runtime_error("Rejected detached MCGA sprite return");
    post_gx_sequence_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_ega_bridge(
    const MillenniumDosPostGxEgaBridgeOutcome& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_caller_prepared
        || !post_gx_caller_preparation_ || !post_gx_record_render_
        || checkpoint.generation != post_gx_caller_preparation_->generation
        || checkpoint.game_segment != post_gx_caller_preparation_->game_segment
        || !checkpoint.driver_segment || !checkpoint.eon_owned || checkpoint.original_execution_observed
        || checkpoint.scratch.generation != checkpoint.generation || !checkpoint.scratch.allocation_id
        || checkpoint.scratch.paragraph_count != 0x100 || checkpoint.scratch_entry_sp != 0x1000
        || checkpoint.driver_entry_sp != 0x0fec
        || checkpoint.prepared.source_segment != post_gx_record_render_->planar_segment
        || checkpoint.prepared.source_height != post_gx_record_render_->width
        || checkpoint.prepared.source_width != post_gx_record_render_->height
        || (checkpoint.alignment.next_instruction_address != 0x0959
            && checkpoint.alignment.next_instruction_address != 0x09ec
            && checkpoint.alignment.next_instruction_address != 0x0a5d))
        throw std::runtime_error("Rejected detached post-GX EGA bridge");
    post_gx_ega_bridge_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_ega_bridged;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_sprite_bridge(
    const MillenniumDosPostGxEgaBridgeOutcome& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        || !post_gx_sequence_ || !post_gx_ega_bridge_
        || (post_gx_sequence_->next_instruction != 0x6b0f
            && post_gx_sequence_->next_instruction != 0x5d7f) || post_gx_sequence_->next_target != 0x0124
        || checkpoint.generation != post_gx_sequence_->generation
        || checkpoint.game_segment != post_gx_sequence_->game_segment
        || checkpoint.driver_segment != post_gx_ega_bridge_->driver_segment
        || checkpoint.scratch.allocation_id != post_gx_ega_bridge_->scratch.allocation_id
        || !checkpoint.eon_owned || checkpoint.original_execution_observed
        || (checkpoint.alignment.next_instruction_address != 0x0959
            && checkpoint.alignment.next_instruction_address != 0x09ec
            && checkpoint.alignment.next_instruction_address != 0x0a5d))
        throw std::runtime_error("Rejected detached post-GX sprite bridge");
    post_gx_ega_bridge_ = checkpoint;
    post_gx_sequence_->next_instruction = checkpoint.sprite_setup
        ? checkpoint.sprite_setup->next_instruction_address : checkpoint.alignment.next_instruction_address;
    post_gx_sequence_->next_target = 0;
    post_gx_sequence_->helper_segment = checkpoint.driver_segment;
    post_gx_sequence_->helper_offset = 0x6a62;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_sprite_copy(
    const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        || !post_gx_sequence_ || !post_gx_ega_bridge_
        || !((post_gx_sequence_->next_instruction == 0x09fe && post_gx_ega_bridge_->sprite_setup)
            || (post_gx_sequence_->next_instruction == 0x0a5d && post_gx_ega_bridge_->sprite_unaligned))
        || checkpoint.generation != post_gx_sequence_->generation
        || checkpoint.game_segment != post_gx_sequence_->game_segment
        || checkpoint.driver_segment != post_gx_ega_bridge_->driver_segment
        || checkpoint.destination_segment != 0xa000 || checkpoint.next_instruction != 0x09fd
        || checkpoint.height != post_gx_ega_bridge_->sprite_height || !checkpoint.width_bytes
        || static_cast<std::uint64_t>(checkpoint.planar_write_count) + checkpoint.unknown_planar_write_count
            != static_cast<std::uint32_t>(checkpoint.width_bytes)
            * checkpoint.height * (post_gx_ega_bridge_->sprite_unaligned
                ? static_cast<unsigned>(std::popcount(static_cast<unsigned>(post_gx_ega_bridge_->sprite_unaligned->plane_bitmap & 0x0fU)))
                : 4U)
        || (post_gx_sequence_->next_instruction == 0x09fe
            && (!post_gx_ega_bridge_->sprite_setup
                || checkpoint.port_write_count != 8U + 4U * checkpoint.height
                    * (1U + (post_gx_ega_bridge_->sprite_setup->first_mask != 0xffU ? 1U : 0U)
                        + (post_gx_ega_bridge_->sprite_setup->second_mask != 0 ? 1U : 0U))))
        || !checkpoint.eon_owned || checkpoint.original_execution_observed || checkpoint.source_sha256.empty())
        throw std::runtime_error("Rejected detached post-GX sprite copy: ip="
            + std::to_string(post_gx_sequence_ ? post_gx_sequence_->next_instruction : 0)
            + " phase=" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->status_sprite_restore_phase : 0)
            + " height=" + std::to_string(checkpoint.height)
            + "/" + std::to_string(post_gx_ega_bridge_ ? post_gx_ega_bridge_->sprite_height : 0)
            + " width=" + std::to_string(checkpoint.width_bytes)
            + " writes=" + std::to_string(checkpoint.planar_write_count)
            + "+" + std::to_string(checkpoint.unknown_planar_write_count)
            + " ports=" + std::to_string(checkpoint.port_write_count)
            + " setup=" + std::to_string(post_gx_ega_bridge_ && post_gx_ega_bridge_->sprite_setup.has_value())
            + " unaligned=" + std::to_string(post_gx_ega_bridge_ && post_gx_ega_bridge_->sprite_unaligned.has_value()));
    post_gx_ega_copy_ = checkpoint;
    post_gx_sequence_->next_instruction = 0x09fd;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_ega_copy(
    const MillenniumDosPostGxEgaCopyCheckpoint& checkpoint) {
    const auto high = checkpoint.research_status ? millennium_dos_research_status_sprite_geometry(checkpoint.index)
        : millennium_dos_map_or_base_status_gx_geometry(checkpoint.index);
    const auto energy = post_gx_record_render_ && post_gx_record_render_->energy_direct
        ? millennium_dos_energy_gx_geometry(checkpoint.index) : std::nullopt;
    const auto* unaligned = post_gx_ega_bridge_ && post_gx_ega_bridge_->sprite_unaligned
        ? &*post_gx_ega_bridge_->sprite_unaligned : nullptr;
    const bool research_aligned_edge = checkpoint.research_status && high && !unaligned
        && post_gx_ega_bridge_ && post_gx_ega_bridge_->alignment.first_mask_write
        && post_gx_ega_bridge_->alignment.second_mask_write
        && post_gx_ega_bridge_->alignment.first_mask_write->value != 0xff
        && checkpoint.destination_offset == post_gx_ega_bridge_->alignment.final_di
        && checkpoint.height == high->rows && checkpoint.width_bytes == high->row_bytes()
        && checkpoint.planar_write_count == 4U * checkpoint.height * checkpoint.width_bytes
        && checkpoint.port_write_count == 8U + 4U * checkpoint.height
            * (2U + (post_gx_ega_bridge_->alignment.second_mask_write->value ? 1U : 0U));
    const bool research_unaligned = checkpoint.research_status && high && unaligned
        && unaligned->height == high->rows && checkpoint.height == high->rows
        && checkpoint.destination_offset == unaligned->destination_offset
        && checkpoint.width_bytes == unaligned->destination_xchg_count
        && static_cast<std::uint64_t>(checkpoint.planar_write_count) + checkpoint.unknown_planar_write_count
            == static_cast<unsigned>(checkpoint.width_bytes) * checkpoint.height
                * static_cast<unsigned>(std::popcount(static_cast<unsigned>(unaligned->plane_bitmap & 15U)))
        && checkpoint.port_write_count == static_cast<unsigned>(std::popcount(static_cast<unsigned>(unaligned->plane_bitmap & 15U)))
            * (1U + checkpoint.height * ((unaligned->first_mask != 0xffU ? 1U : 0U)
                + (unaligned->interior_full_byte_count ? 1U : 0U) + (unaligned->second_mask ? 1U : 0U)))
            + (unaligned->first_mask == 0xffU ? 0U : 3U);
    const bool panel_unaligned = unaligned && post_gx_record_render_
        && (research_unaligned || (checkpoint.index >= 40 && checkpoint.index <= 55)
            || (high && !high->aligned() && checkpoint.width_bytes == high->row_bytes()
                && checkpoint.height == high->rows && checkpoint.destination_offset == high->destination()))
        && checkpoint.destination_offset == unaligned->destination_offset
        && checkpoint.width_bytes == unaligned->destination_xchg_count && checkpoint.height == unaligned->height
        && static_cast<std::uint64_t>(checkpoint.planar_write_count) + checkpoint.unknown_planar_write_count
            == static_cast<unsigned>(checkpoint.width_bytes) * checkpoint.height
            * static_cast<unsigned>(std::popcount(static_cast<unsigned>(unaligned->plane_bitmap & 15U)));
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_ega_bridged
        || !post_gx_ega_bridge_ || !post_gx_record_render_
        || checkpoint.generation != post_gx_ega_bridge_->generation
        || checkpoint.game_segment != post_gx_ega_bridge_->game_segment
        || checkpoint.driver_segment != post_gx_ega_bridge_->driver_segment
        || checkpoint.index != post_gx_record_render_->index
        || checkpoint.research_status != post_gx_record_render_->research_status
        || checkpoint.destination_segment != 0xa000
        || !((checkpoint.index == 0 && checkpoint.destination_offset == 0
                && checkpoint.width_bytes == 60 && checkpoint.height == 33)
            || (((checkpoint.index >= 1 && checkpoint.index <= 15) || checkpoint.index == 0x6e)
                && checkpoint.destination_offset == 2640
                && checkpoint.width_bytes == 80 && checkpoint.height == 167)
            || (high && high->aligned() && checkpoint.destination_offset == high->destination()
                && checkpoint.width_bytes == high->row_bytes() && checkpoint.height == high->rows)
            || (energy && checkpoint.destination_offset == energy->destination()
                && checkpoint.width_bytes == energy->row_bytes() && checkpoint.height == energy->rows)
            || panel_unaligned || research_aligned_edge)
        || checkpoint.next_instruction != 0x09fd
        || (!panel_unaligned && !research_aligned_edge && (checkpoint.planar_write_count != static_cast<std::uint32_t>(post_gx_record_render_->plane_stride) * 4U
            || checkpoint.port_write_count != 8U + (high && high->trailing_mask() ? 8U : 4U) * checkpoint.height))
        || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.source_sha256.empty()
        || (checkpoint.index == 0 && checkpoint.source_sha256
            != "a72878aacedc281f0f21430552168d769c0fe90b8eeb629329c92f1c9d56da48"))
        throw std::runtime_error("Rejected detached post-GX EGA copy: index="
            + std::to_string(checkpoint.index) + " render="
            + std::to_string(post_gx_record_render_ ? post_gx_record_render_->index : 0)
            + " geometry=" + std::to_string(checkpoint.destination_offset) + "/"
            + std::to_string(checkpoint.width_bytes) + "x" + std::to_string(checkpoint.height)
            + " writes=" + std::to_string(checkpoint.planar_write_count) + " ports="
            + std::to_string(checkpoint.port_write_count));
    post_gx_ega_copy_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_ega_copied;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_ega_return(
    const MillenniumDosPostGxEgaReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_ega_copied
        || !post_gx_ega_copy_ || checkpoint.generation != post_gx_ega_copy_->generation
        || checkpoint.game_segment != post_gx_ega_copy_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed
        || checkpoint.value_changed != (checkpoint.ax != checkpoint.previous_value)
        || checkpoint.next_instruction != (checkpoint.value_changed ? 0xd52c : 0x5b94))
        throw std::runtime_error("Rejected detached post-GX EGA return");
    post_gx_ega_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_ega_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_changed_dispatch(
    const MillenniumDosPostGxChangedDispatchCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_ega_returned
        || !post_gx_ega_return_ || !post_gx_ega_return_->value_changed
        || post_gx_ega_return_->next_instruction != 0xd52c
        || checkpoint.generation != post_gx_ega_return_->generation
        || checkpoint.game_segment != post_gx_ega_return_->game_segment
        || !checkpoint.eon_owned || checkpoint.original_execution_observed
        || checkpoint.prior_ax != post_gx_ega_return_->ax
        || (checkpoint.prior_ax != 1 && checkpoint.prior_ax != 2 && checkpoint.prior_ax != 3)
        || checkpoint.ax != 0x21 || checkpoint.next_call != 0xd518 || checkpoint.next_target != 0x0124)
        throw std::runtime_error("Rejected detached post-GX changed dispatch");
    post_gx_changed_dispatch_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_changed_dispatched;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_changed_video_return(
    const MillenniumDosPostGxChangedVideoReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_changed_dispatched
        || !post_gx_changed_dispatch_ || checkpoint.generation != post_gx_changed_dispatch_->generation
        || checkpoint.game_segment != post_gx_changed_dispatch_->game_segment
        || !checkpoint.driver_segment || !checkpoint.eon_owned || checkpoint.original_interrupt_observed
        || checkpoint.returned_ax != 0x42 || checkpoint.ax != 0x1a
        || checkpoint.next_call != 0xd528 || checkpoint.next_target != 0x0124)
        throw std::runtime_error("Rejected detached post-GX changed video return");
    post_gx_changed_video_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_changed_video_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_final_video_return(
    const MillenniumDosPostGxFinalVideoReturnCheckpoint& checkpoint) {
    const bool mcga_game_draw=state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_interrupt_return
        && post_gx_mcga_workspace_ && post_gx_mcga_workspace_->next_address == 0xd52b
        && checkpoint.generation == post_gx_mcga_workspace_->generation
        && checkpoint.game_segment == post_gx_mcga_workspace_->game_segment
        && checkpoint.driver_segment == post_gx_mcga_workspace_->driver_segment
        && checkpoint.returned_ax == 0x100;
    if ((!mcga_game_draw && state_ != MillenniumDosNativeProcessState::startup_post_gx_changed_video_returned)
        || !post_gx_changed_video_return_
        || checkpoint.generation != post_gx_changed_video_return_->generation
        || checkpoint.game_segment != post_gx_changed_video_return_->game_segment
        || checkpoint.driver_segment != post_gx_changed_video_return_->driver_segment
        || !checkpoint.eon_owned || checkpoint.original_interrupt_observed
        || !(((checkpoint.returned_ax == 0x34 || mcga_game_draw) && checkpoint.next_address == 0xd52b && !checkpoint.driver_boundary)
            || (checkpoint.returned_ax == 0 && checkpoint.next_address == 0xb67 && checkpoint.driver_boundary == 0xb67)))
        throw std::runtime_error("Rejected detached post-GX final video return");
    post_gx_final_video_return_ = checkpoint;
    state_ = checkpoint.driver_boundary ? MillenniumDosNativeProcessState::startup_post_gx_mcga_video_boundary
        : MillenniumDosNativeProcessState::startup_post_gx_final_video_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_workspace(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_video_boundary
        || !post_gx_final_video_return_ || checkpoint.generation != post_gx_final_video_return_->generation
        || checkpoint.driver_segment != post_gx_final_video_return_->driver_segment
        || checkpoint.game_segment != post_gx_final_video_return_->game_segment || !checkpoint.scratch_segment
        || checkpoint.next_address != 0xb9c || !checkpoint.aligned_length
        || checkpoint.aligned_length > 0x7f6 || (!checkpoint.source_segment && !checkpoint.source_offset)
        || checkpoint.workspace_sp != 0xfecU - 2U * checkpoint.aligned_length)
        throw std::runtime_error("Rejected detached MCGA workspace");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_workspace_clear(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace
        || !post_gx_mcga_workspace_ || checkpoint.generation != post_gx_mcga_workspace_->generation
        || checkpoint.driver_segment != post_gx_mcga_workspace_->driver_segment
        || checkpoint.game_segment != post_gx_mcga_workspace_->game_segment
        || checkpoint.scratch_segment != post_gx_mcga_workspace_->scratch_segment
        || checkpoint.workspace_sp != post_gx_mcga_workspace_->workspace_sp
        || checkpoint.aligned_length != post_gx_mcga_workspace_->aligned_length
        || checkpoint.source_segment != post_gx_mcga_workspace_->source_segment
        || checkpoint.source_offset != post_gx_mcga_workspace_->source_offset
        || checkpoint.bx != post_gx_mcga_workspace_->bx || checkpoint.next_address != 0xbbd)
        throw std::runtime_error("Rejected detached MCGA workspace clear");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_cleared;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_workspace_accumulation(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_cleared
        || !post_gx_mcga_workspace_ || checkpoint.generation != post_gx_mcga_workspace_->generation
        || checkpoint.driver_segment != post_gx_mcga_workspace_->driver_segment
        || checkpoint.game_segment != post_gx_mcga_workspace_->game_segment
        || checkpoint.scratch_segment != post_gx_mcga_workspace_->scratch_segment
        || checkpoint.workspace_sp != post_gx_mcga_workspace_->workspace_sp
        || checkpoint.aligned_length != post_gx_mcga_workspace_->aligned_length
        || checkpoint.source_segment != post_gx_mcga_workspace_->source_segment
        || checkpoint.source_offset != post_gx_mcga_workspace_->source_offset
        || checkpoint.bx != post_gx_mcga_workspace_->bx || checkpoint.next_address != 0xbef)
        throw std::runtime_error("Rejected detached MCGA workspace accumulation");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_accumulated;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_dac(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    if (!post_gx_mcga_workspace_ || checkpoint.generation != post_gx_mcga_workspace_->generation
        || checkpoint.driver_segment != post_gx_mcga_workspace_->driver_segment
        || checkpoint.game_segment != post_gx_mcga_workspace_->game_segment
        || checkpoint.scratch_segment != post_gx_mcga_workspace_->scratch_segment
        || checkpoint.workspace_sp != post_gx_mcga_workspace_->workspace_sp
        || checkpoint.aligned_length != post_gx_mcga_workspace_->aligned_length
        || checkpoint.source_segment != post_gx_mcga_workspace_->source_segment
        || checkpoint.source_offset != post_gx_mcga_workspace_->source_offset
        || checkpoint.bx != post_gx_mcga_workspace_->bx
        || !((state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_workspace_accumulated
                && checkpoint.next_address == 0xc07)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_pending
                && checkpoint.next_address == 0xc82)))
        throw std::runtime_error("Rejected detached MCGA DAC continuation");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = checkpoint.next_address == 0xc07 ? MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_pending
        : MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_dispatcher(
    const MillenniumDosPostGxMcgaVideoWorkspace& checkpoint) {
    if (!post_gx_mcga_workspace_ || checkpoint.generation != post_gx_mcga_workspace_->generation
        || checkpoint.driver_segment != post_gx_mcga_workspace_->driver_segment
        || checkpoint.game_segment != post_gx_mcga_workspace_->game_segment
        || checkpoint.scratch_segment != post_gx_mcga_workspace_->scratch_segment
        || checkpoint.workspace_sp != post_gx_mcga_workspace_->workspace_sp
        || checkpoint.aligned_length != post_gx_mcga_workspace_->aligned_length
        || checkpoint.source_segment != post_gx_mcga_workspace_->source_segment
        || checkpoint.source_offset != post_gx_mcga_workspace_->source_offset
        || checkpoint.bx != post_gx_mcga_workspace_->bx || !checkpoint.effects.effects.empty()
        || !((state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_dac_returned
                && checkpoint.next_address == 0xc87)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_handler_return
                && checkpoint.next_address == 0x12)))
        throw std::runtime_error("Rejected detached MCGA dispatcher return");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = checkpoint.next_address == 0xc87 ? MillenniumDosNativeProcessState::startup_post_gx_mcga_handler_return
        : MillenniumDosNativeProcessState::startup_post_gx_mcga_dispatcher_return;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_mcga_interrupt(
    const MillenniumDosPostGxMcgaInterruptReturn& result) {
    const auto& checkpoint = result.checkpoint;
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_mcga_dispatcher_return
        || !post_gx_mcga_workspace_ || checkpoint.generation != post_gx_mcga_workspace_->generation
        || checkpoint.game_segment != post_gx_mcga_workspace_->game_segment
        || checkpoint.driver_segment != post_gx_mcga_workspace_->driver_segment
        || checkpoint.scratch_segment != post_gx_mcga_workspace_->scratch_segment
        || checkpoint.next_address != 0xd52b || !result.wrapper_registers_restored || !result.flags_restored)
        throw std::runtime_error("Rejected detached MCGA interrupt return");
    post_gx_mcga_workspace_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_mcga_interrupt_return;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_local_return(
    const MillenniumDosPostGxLocalReturnCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        || !post_gx_final_video_return_ || checkpoint.generation != post_gx_final_video_return_->generation
        || checkpoint.game_segment != post_gx_final_video_return_->game_segment
        || checkpoint.ax != post_gx_final_video_return_->returned_ax
        || !checkpoint.eon_owned || checkpoint.original_execution_observed
        || checkpoint.caller_call != 0xd3a3 || checkpoint.return_address != 0xd3a6
        || checkpoint.next_call != 0xd3a6 || checkpoint.next_target != 0x6178)
        throw std::runtime_error("Rejected detached post-GX local return");
    post_gx_local_return_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_local_returned;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_table_call(
    const MillenniumDosPostGxTableCallCheckpoint& checkpoint) {
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_mcga_interrupt_return
        && post_gx_mcga_workspace_ && checkpoint.generation == post_gx_mcga_workspace_->generation
        && checkpoint.game_segment == post_gx_mcga_workspace_->game_segment
        && !checkpoint.ax_known && checkpoint.ds == checkpoint.game_segment
        && checkpoint.saved_ds == checkpoint.ds && checkpoint.si == 0x5f9a
        && checkpoint.bx == 0x5fe6 && checkpoint.cx == 9 && checkpoint.next_call == 0x6184
        && checkpoint.next_target == 0x613c && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        post_gx_table_call_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && ((((post_gx_sequence_->next_instruction == 0xd3b1 && post_gx_sequence_->next_target == 0x7b7f)
                    || (post_gx_sequence_->next_instruction == 0x7be1
                        && (post_gx_sequence_->next_target == 0x7b7f || post_gx_sequence_->next_target == 0x7b72)))
                && checkpoint.status_animation_phase == 1 && checkpoint.si == 0x5fac
                && checkpoint.bx == 0x600a && checkpoint.cx == 29 && checkpoint.next_call == 0x6196)
            || (post_gx_sequence_->next_instruction == 0x61a9 && !post_gx_sequence_->next_target
                && checkpoint.status_animation_phase == 2 && checkpoint.si == 0x5f9a
                && checkpoint.bx == 0x5fe6 && checkpoint.cx == 9 && checkpoint.next_call == 0x6184))
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.status_update_dispatch == (post_gx_sequence_->next_instruction == 0x7be1
            || post_gx_sequence_->status_update_dispatch)
        && checkpoint.status_update_selector_one == (post_gx_sequence_->next_target == 0x7b72
            || post_gx_sequence_->status_update_selector_one)
        && checkpoint.ds == checkpoint.game_segment && checkpoint.saved_ds == checkpoint.ds
        && checkpoint.next_target == 0x613c && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        post_gx_table_call_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared;
        return;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_local_returned
        || !post_gx_local_return_ || checkpoint.generation != post_gx_local_return_->generation
        || checkpoint.game_segment != post_gx_local_return_->game_segment
        || checkpoint.ax != post_gx_local_return_->ax || checkpoint.ds != checkpoint.game_segment
        || checkpoint.saved_ds != checkpoint.ds || checkpoint.si != 0x5f9a
        || checkpoint.bx != 0x5fe6 || checkpoint.cx != 9 || !checkpoint.eon_owned
        || checkpoint.original_execution_observed || checkpoint.status_animation_phase || checkpoint.next_call != 0x6184
        || checkpoint.next_target != 0x613c)
        throw std::runtime_error("Rejected detached post-GX table call");
    post_gx_table_call_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_table_prefix(
    const MillenniumDosPostGxTablePrefixCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_table_call_prepared
        || !post_gx_table_call_ || checkpoint.generation != post_gx_table_call_->generation
        || checkpoint.game_segment != post_gx_table_call_->game_segment
        || checkpoint.status_animation_phase != post_gx_table_call_->status_animation_phase
        || checkpoint.si != post_gx_table_call_->si + 2U || checkpoint.bx != post_gx_table_call_->bx
        || checkpoint.remaining != post_gx_table_call_->cx || checkpoint.next_call != 0x6167
        || checkpoint.next_target != 0x3f6a || !checkpoint.eon_owned
        || checkpoint.original_execution_observed)
        throw std::runtime_error("Rejected detached post-GX table prefix");
    post_gx_table_prefix_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_table_prefix_executed;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_drawing_prefix(
    const MillenniumDosPostGxDrawingPrefixCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_table_prefix_executed
        || !post_gx_table_prefix_ || checkpoint.generation != post_gx_table_prefix_->generation
        || checkpoint.game_segment != post_gx_table_prefix_->game_segment
        || checkpoint.next_instruction != 0x3fc0 || checkpoint.direction > 3
        || !checkpoint.eon_owned || checkpoint.original_execution_observed)
        throw std::runtime_error("Rejected detached post-GX drawing prefix");
    post_gx_drawing_prefix_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_table_loop(
    const MillenniumDosPostGxTableLoopCheckpoint& checkpoint) {
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed
        || !post_gx_drawing_prefix_ || checkpoint.generation != post_gx_drawing_prefix_->generation
        || checkpoint.game_segment != post_gx_drawing_prefix_->game_segment || checkpoint.iterations != 9
        || checkpoint.si != 0x5fac || checkpoint.bx != 0x600a || checkpoint.next_instruction != 0xd3ab
        || checkpoint.next_target != 0x799c || (checkpoint.ax & 0xffU) != 0
        || !checkpoint.eon_owned || checkpoint.original_execution_observed)
        throw std::runtime_error("Rejected detached post-GX table loop");
    post_gx_table_loop_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_table_loop_executed;
}

void MillenniumDosNativeProcess::commit_eon_post_gx_sequence(
    const MillenniumDosPostGxSequenceCheckpoint& checkpoint) {
    // Each pending target must be serviced before its matching return is
    // committed. The runtime executes the service and applies its effects
    // before submitting the returned checkpoint.
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->generation == checkpoint.generation
        && post_gx_sequence_->game_segment == checkpoint.game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && post_gx_sequence_->status_update_dispatch && checkpoint.status_update_dispatch
        && post_gx_sequence_->status_callsite != MillenniumDosStatusCallsite::none
        && checkpoint.status_callsite == post_gx_sequence_->status_callsite
        && !post_gx_sequence_->remaining && !checkpoint.remaining
        && !post_gx_sequence_->stream_call_depth && !checkpoint.stream_call_depth) {
        using S = MillenniumDosStatusAnimationStage;
        const auto& prior = *post_gx_sequence_;
        const auto at = [](const auto& p, unsigned ip, unsigned target) {
            return p.next_instruction == ip && p.next_target == target;
        };
        const bool same_increment = prior.status_animation_saved_increment >= 3
            && prior.status_animation_saved_increment <= 10
            && checkpoint.status_animation_saved_increment == prior.status_animation_saved_increment;
        const bool begin = prior.status_animation_stage == S::none
            && !prior.status_animation_saved_increment && at(prior, 0xa3b7, 0)
            && checkpoint.status_animation_stage == S::sound_pending && at(checkpoint, 0xa3de, 0xd0c9)
            && checkpoint.status_animation_saved_increment >= 3
            && checkpoint.status_animation_saved_increment <= 10 && checkpoint.ax == 0x0b;
        const bool step = same_increment && (
            (prior.status_animation_stage == S::sound_pending && at(prior, 0xa3de, 0xd0c9)
                && checkpoint.status_animation_stage == S::sound_returned && at(checkpoint, 0xa3de, 0))
            || (prior.status_animation_stage == S::sound_returned && at(prior, 0xa3de, 0)
                && checkpoint.status_animation_stage == S::rectangle_pending && at(checkpoint, 0xa3e4, 0x4d3b)
                && checkpoint.ax == 0x26)
            || (prior.status_animation_stage == S::rectangle_pending && at(prior, 0xa3e4, 0x4d3b)
                && checkpoint.status_animation_stage == S::rectangle_returned && at(checkpoint, 0xa3de, 0))
            || (prior.status_animation_stage == S::rectangle_returned && at(prior, 0xa3de, 0)
                && checkpoint.status_animation_stage == S::controls_pending && at(checkpoint, 0xa3ea, 0x068a)
                && checkpoint.ax == 0xcf)
            || (prior.status_animation_stage == S::controls_pending && at(prior, 0xa3ea, 0x068a)
                && checkpoint.status_animation_stage == S::controls_returned && at(checkpoint, 0xa3ea, 0))
            || (prior.status_animation_stage == S::controls_returned && at(prior, 0xa3ea, 0)
                && checkpoint.status_animation_stage == S::number_pending && at(checkpoint, 0xa3ef, 0x0700)
                && checkpoint.ax == prior.status_animation_saved_increment)
            || (prior.status_animation_stage == S::number_pending && at(prior, 0xa3ef, 0x0700)
                && checkpoint.status_animation_stage == S::number_returned && at(checkpoint, 0xa3ef, 0))
            || (prior.status_animation_stage == S::number_returned && at(prior, 0xa3ef, 0)
                && checkpoint.status_animation_stage == S::stream_pending && at(checkpoint, 0xa3f2, 0x05ce))
            || (prior.status_animation_stage == S::stream_pending && at(prior, 0xa3f2, 0x05ce)
                && checkpoint.status_animation_stage == S::stream_returned && at(checkpoint, 0xa3f2, 0))
            || (prior.status_animation_stage == S::stream_returned && at(prior, 0xa3f2, 0)
                && checkpoint.status_animation_stage == S::marker_pending && at(checkpoint, 0xa40c, 0xacfe)
                && checkpoint.ax == prior.status_animation_saved_increment));
        const bool finished = prior.status_animation_stage == S::stream_returned && at(prior, 0xa3f2, 0)
            && prior.status_animation_saved_increment >= 3 && prior.status_animation_saved_increment <= 10
            && checkpoint.status_animation_stage == S::none && !checkpoint.status_animation_saved_increment
            && at(checkpoint, 0xa3fc, 0x4111) && checkpoint.ax == prior.status_animation_saved_increment;
        if (begin || step || finished) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.status_animation_stage != S::none && prior.status_animation_stage < S::marker_pending)
            throw std::runtime_error("Rejected detached status animation transition");
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->generation == checkpoint.generation
        && post_gx_sequence_->game_segment == checkpoint.game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && post_gx_sequence_->status_update_dispatch && checkpoint.status_update_dispatch
        && post_gx_sequence_->status_callsite != MillenniumDosStatusCallsite::none
        && checkpoint.status_callsite == post_gx_sequence_->status_callsite
        && !post_gx_sequence_->remaining && !checkpoint.remaining
        && !post_gx_sequence_->stream_call_depth && !checkpoint.stream_call_depth) {
        using S = MillenniumDosStatusAnimationStage;
        const auto& prior = *post_gx_sequence_;
        const auto at = [](const auto& p, unsigned ip, unsigned target) {
            return p.next_instruction == ip && p.next_target == target;
        };
        const bool same_increment = prior.status_animation_saved_increment >= 3
            && prior.status_animation_saved_increment <= 10
            && checkpoint.status_animation_saved_increment == prior.status_animation_saved_increment;
        const bool step = same_increment && (
            (prior.status_animation_stage == S::marker_pending && at(prior, 0xa40c, 0xacfe)
                && checkpoint.status_animation_stage == S::marker_returned && at(checkpoint, 0xa40c, 0))
            || (prior.status_animation_stage == S::marker_returned && at(prior, 0xa40c, 0)
                && checkpoint.status_animation_stage == S::background_pending && at(checkpoint, 0xa412, 0x06cf)
                && checkpoint.ax == 1)
            || (prior.status_animation_stage == S::background_pending && at(prior, 0xa412, 0x06cf)
                && checkpoint.status_animation_stage == S::background_returned && at(checkpoint, 0xa412, 0))
            || (prior.status_animation_stage == S::background_returned && at(prior, 0xa412, 0)
                && checkpoint.status_animation_stage == S::foreground_pending && at(checkpoint, 0xa418, 0x06c3)
                && checkpoint.ax == 15)
            || (prior.status_animation_stage == S::foreground_pending && at(prior, 0xa418, 0x06c3)
                && checkpoint.status_animation_stage == S::foreground_returned && at(checkpoint, 0xa418, 0))
            || (prior.status_animation_stage == S::foreground_returned && at(prior, 0xa418, 0)
                && checkpoint.status_animation_stage == S::position_pending && at(checkpoint, 0xa41e, 0x073c)
                && checkpoint.ax == 0x121e)
            || (prior.status_animation_stage == S::position_pending && at(prior, 0xa41e, 0x073c)
                && checkpoint.status_animation_stage == S::position_returned && at(checkpoint, 0xa41e, 0))
            || (prior.status_animation_stage == S::position_returned && at(prior, 0xa41e, 0)
                && checkpoint.status_animation_stage == S::progress_pending && at(checkpoint, 0xa438, 0x0700)
                && checkpoint.ax <= 99)
            || (prior.status_animation_stage == S::progress_pending && at(prior, 0xa438, 0x0700)
                && checkpoint.status_animation_stage == S::progress_returned && at(checkpoint, 0xa438, 0))
            || (prior.status_animation_stage == S::progress_returned && at(prior, 0xa438, 0)
                && checkpoint.status_animation_stage == S::table_pending && at(checkpoint, 0xa43b, 0xabe6))
            || (prior.status_animation_stage == S::table_pending && at(prior, 0xa43b, 0xabe6)
                && checkpoint.status_animation_stage == S::table_returned && at(checkpoint, 0xa43b, 0))
            || (prior.status_animation_stage == S::table_returned && at(prior, 0xa43b, 0)
                && checkpoint.status_animation_stage == S::table_timer_returned && at(checkpoint, 0x7bf9, 0)
                && checkpoint.ax == 2));
        if (step) { post_gx_sequence_ = checkpoint; return; }
        if (prior.status_animation_stage >= S::marker_pending && prior.status_animation_stage != S::table_timer_returned)
            throw std::runtime_error("Rejected detached status animation tail");
    }
    if (post_gx_sequence_ && post_gx_record_render_ && post_gx_record_render_->research_status
        && post_gx_ega_return_ && post_gx_sequence_->map_research_panel
        && post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x810b
        && post_gx_sequence_->next_target == 0x5a9c
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_research_panel && checkpoint.map_navigation
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && !post_gx_ega_return_->value_changed && post_gx_ega_return_->next_instruction == 0x5b94)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && !post_gx_final_video_return_->driver_boundary
                && (post_gx_final_video_return_->returned_ax == 0x34
                    || post_gx_final_video_return_->returned_ax == 0x100)))
        && ((checkpoint.next_instruction == 0x813d && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x6f)
            || (checkpoint.next_instruction == 0x8142 && checkpoint.next_target == 0x0b76 && checkpoint.ax == 3))) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (post_gx_sequence_ && post_gx_sequence_->cx == 0x71ca
        && post_gx_sequence_->map_navigation
        && (checkpoint.map_navigation || (post_gx_sequence_->next_instruction == 0x7035
            && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb))
        && checkpoint.cx == 0x71ca
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0x7125 && post_gx_sequence_->next_target == 0xd0c9
                && ((checkpoint.next_instruction == 0x7125 && !checkpoint.next_target && !checkpoint.ax)
                    || (checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)))
            || (post_gx_sequence_->next_instruction == 0x0129 && post_gx_sequence_->next_target == 0x91
                && checkpoint.next_instruction == 0xd0fe && checkpoint.next_target == 0xcfd4 && !checkpoint.ax)
            || (post_gx_sequence_->next_instruction == 0xd0fe && post_gx_sequence_->next_target == 0xcfd4
                && checkpoint.next_instruction == 0x7125 && !checkpoint.next_target && checkpoint.ax == 0x10)
            || (post_gx_sequence_->next_instruction == 0x7125 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x723b && checkpoint.next_target == 0x0bd7)
            || (post_gx_sequence_->next_instruction == 0x723b && post_gx_sequence_->next_target == 0x0bd7
                && checkpoint.next_instruction == 0x723e && checkpoint.next_target == 0x4bf7)
            || (post_gx_sequence_->next_instruction == 0x723e && post_gx_sequence_->next_target == 0x4bf7
                && checkpoint.next_instruction == 0x7241 && checkpoint.next_target == 0x09fa)
            || (post_gx_sequence_->next_instruction == 0x7241 && post_gx_sequence_->next_target == 0x09fa
                && checkpoint.next_instruction == 0x7248 && checkpoint.next_target == 0x0b0c)
            || (post_gx_sequence_->next_instruction == 0x7248 && post_gx_sequence_->next_target == 0x0b0c
                && checkpoint.next_instruction == 0x7728 && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x760f && post_gx_sequence_->next_target == 0x7256
                && ((checkpoint.next_instruction == 0x729c && !checkpoint.next_target)
                    || (checkpoint.next_instruction == 0x7125 && checkpoint.next_target == 0xd0c9)
                    || (checkpoint.next_instruction == 0x702f && checkpoint.next_target == 0x0bd7)))
            || (post_gx_sequence_->next_instruction == 0x702f && post_gx_sequence_->next_target == 0x0bd7
                && checkpoint.next_instruction == 0x7035 && checkpoint.next_target == 0x0b76)
            || (post_gx_sequence_->next_instruction == 0x7035 && post_gx_sequence_->next_target == 0x0b76
                && !checkpoint.map_navigation && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb)
            || (post_gx_sequence_->next_instruction == 0x729c && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0x7256))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x6faa
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x6faa
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0x6fd7 && post_gx_sequence_->next_target == 0x4d2c
                && checkpoint.next_instruction == 0x6fdd && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x6fdd && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7020 && checkpoint.next_target == 0x7178)
            || (post_gx_sequence_->next_instruction == 0x7020 && post_gx_sequence_->next_target == 0x7178
                && checkpoint.next_instruction == 0x7020 && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x7020 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7028 && checkpoint.next_target == 0x0b76)
            || (post_gx_sequence_->next_instruction == 0x7028 && post_gx_sequence_->next_target == 0x0b76
                && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->cx == 0x6faa && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x6faa
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0x760f && post_gx_sequence_->next_target == 0x7041
                && checkpoint.next_instruction == 0x7041 && checkpoint.next_target == 0x09fa)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x7125
                && post_gx_sequence_->next_target == 0xd0c9
                && checkpoint.next_instruction == 0x7125 && !checkpoint.next_target && !checkpoint.ax)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x7125
                && post_gx_sequence_->next_target == 0xd0c9
                && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x0129
                && post_gx_sequence_->next_target == 0x91
                && checkpoint.next_instruction == 0xd0fe && checkpoint.next_target == 0xcfd4 && !checkpoint.ax)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0xd0fe
                && post_gx_sequence_->next_target == 0xcfd4
                && checkpoint.next_instruction == 0x7125 && !checkpoint.next_target && checkpoint.ax == 0x10)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x7125
                && !post_gx_sequence_->next_target
                && ((checkpoint.next_instruction == 0x7167 && checkpoint.next_target == 0x722b)
                    || (checkpoint.next_instruction == 0x7161 && !checkpoint.next_target)
                    || (checkpoint.next_instruction == 0x716e && !checkpoint.next_target)
                    || (checkpoint.next_instruction == 0x7172 && checkpoint.next_target == 0x4bf7)))
            || (post_gx_sequence_->map_navigation && (post_gx_sequence_->next_instruction == 0x70a3
                    || post_gx_sequence_->next_instruction == 0x7116)
                && post_gx_sequence_->next_target == 0x05f7
                && checkpoint.next_instruction == 0x7041 && checkpoint.next_target == 0x09fa)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x702f
                && post_gx_sequence_->next_target == 0x0bd7
                && checkpoint.next_instruction == 0x7035 && checkpoint.next_target == 0x0b76)
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x7041
                && post_gx_sequence_->next_target == 0x09fa
                && ((checkpoint.next_instruction == 0x70a3 && checkpoint.next_target == 0x05f7)
                    || (checkpoint.next_instruction == 0x7116 && checkpoint.next_target == 0x05f7)
                    || (checkpoint.next_instruction == 0x7125 && checkpoint.next_target == 0xd0c9 && !checkpoint.ax)
                    || (checkpoint.next_instruction == 0x702f && checkpoint.next_target == 0x0bd7))))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx==0x6faa
        && checkpoint.generation==post_gx_sequence_->generation
        && checkpoint.game_segment==post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx==0x6faa
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction==0x7172 && post_gx_sequence_->next_target==0x4bf7
                && checkpoint.next_instruction==0x7175 && checkpoint.next_target==0x0b0c)
            || (post_gx_sequence_->next_instruction==0x7175 && post_gx_sequence_->next_target==0x0b0c
                && checkpoint.next_instruction==0xaf6e && checkpoint.next_target==0x4e80))) {
        post_gx_sequence_=checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x6faa
        && post_gx_sequence_->next_instruction == 0x7035 && post_gx_sequence_->next_target == 0x0b76
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && !checkpoint.map_navigation && checkpoint.cx == 0x6faa
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->cx == 0x6faa && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x6faa
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0x76e8 && post_gx_sequence_->next_target == 0x6faa
                && !post_gx_sequence_->map_navigation && !post_gx_sequence_->status_action_video
                && ((checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
                    || (checkpoint.next_instruction == 0x6fbe && checkpoint.next_target == 0x09fa)
                    || (checkpoint.next_instruction == 0x6fd7 && checkpoint.next_target == 0x4d2c
                        && checkpoint.ax == 0x16)))
            || (post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x6fbe
                && post_gx_sequence_->next_target == 0x09fa && checkpoint.next_instruction == 0x76e9
                && checkpoint.next_target == 0x0b76))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_instruction == 0x86b3 && !post_gx_sequence_->next_target
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_target == 0x068a
        && (post_gx_sequence_->next_instruction == 0xa22d
            || (post_gx_sequence_->next_instruction == 0xa245 && post_gx_sequence_->ax == 0xbf))
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0xa22d && checkpoint.next_instruction == 0xa245
                && checkpoint.next_target == 0x068a
                && (checkpoint.ax == 0xbf || (checkpoint.ax >= 0x52 && checkpoint.ax <= 0x5b)))
            || (post_gx_sequence_->next_instruction == 0xa245 && checkpoint.next_instruction == 0x863c
                && !checkpoint.next_target && checkpoint.ax == 0xbf))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && ((post_gx_sequence_->next_instruction == 0xa215 && post_gx_sequence_->next_target == 0x06f6
                && post_gx_sequence_->ax && post_gx_sequence_->ax <= 999)
            || (post_gx_sequence_->next_instruction == 0x863c && !post_gx_sequence_->next_target
                && (post_gx_sequence_->ax == 0x4d || post_gx_sequence_->ax == 0xbf)))
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0xa215 && checkpoint.next_instruction == 0xa22d
                && checkpoint.next_target == 0x068a)
            || (post_gx_sequence_->next_instruction == 0x863c && checkpoint.next_instruction == 0x86b3
                && !checkpoint.next_target))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_target == 0x068a
        && ((post_gx_sequence_->next_instruction == 0xa211 && post_gx_sequence_->ax == 0x178)
            || (post_gx_sequence_->next_instruction == 0xa245 && post_gx_sequence_->ax == 0x4d))
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((post_gx_sequence_->next_instruction == 0xa211 && checkpoint.next_instruction == 0xa215
                && checkpoint.next_target == 0x06f6 && checkpoint.ax != 0)
            || (post_gx_sequence_->next_instruction == 0xa245 && checkpoint.next_instruction == 0x863c
                && !checkpoint.next_target && checkpoint.ax == 0x4d))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_instruction == 0xa1fc && post_gx_sequence_->next_target == 0x068a
        && post_gx_sequence_->ax >= 0x1a2 && post_gx_sequence_->ax <= 0x1ae
        && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && checkpoint.next_target == 0x068a && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((checkpoint.next_instruction == 0xa211 && checkpoint.ax == 0x178)
            || (checkpoint.next_instruction == 0xa245 && checkpoint.ax == 0x4d))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_instruction == 0xa1ec && post_gx_sequence_->next_target == 0x06f6
        && post_gx_sequence_->ax <= 0xff && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && checkpoint.next_instruction == 0xa1fc && checkpoint.next_target == 0x068a
        && checkpoint.ax >= 0x1a2 && checkpoint.ax <= 0x2a1 && !checkpoint.remaining && !checkpoint.stream_call_depth) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x85d4
        && post_gx_sequence_->next_instruction == 0xa1d1 && post_gx_sequence_->next_target == 0x068a
        && post_gx_sequence_->ax == 0x17d && !post_gx_sequence_->remaining && !post_gx_sequence_->stream_call_depth
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && !checkpoint.remaining && !checkpoint.stream_call_depth
        && ((checkpoint.next_instruction == 0xa1ec && checkpoint.next_target == 0x06f6 && checkpoint.ax <= 0xff)
            || (checkpoint.next_instruction == 0x8606 && checkpoint.next_target == 0x068a && checkpoint.ax == 0xbf))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (post_gx_sequence_ && post_gx_ega_return_ && post_gx_sequence_->map_navigation
        && post_gx_sequence_->cx == 0x85d4 && post_gx_sequence_->next_target == 0x5b1f
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x85d4
        && ((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 3)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && post_gx_final_video_return_->returned_ax == 0x34 && !post_gx_final_video_return_->driver_boundary))
        && ((post_gx_sequence_->next_instruction == 0xa1cb && post_gx_sequence_->ax == 0x8b
                && checkpoint.next_instruction == 0xa1d1 && checkpoint.next_target == 0x068a && checkpoint.ax == 0x17d)
            || (post_gx_sequence_->next_instruction == 0xa1bf && post_gx_sequence_->ax == 0x6c
                && checkpoint.next_instruction == 0x8619 && checkpoint.next_target == 0x0b2b && checkpoint.ax == 0x107
                && checkpoint.dx == 0xb6))
        && !checkpoint.remaining && !checkpoint.stream_call_depth) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_) {
        const auto& prior = *post_gx_sequence_;
        if (prior.map_navigation && prior.cx == 0x8cf9 && prior.next_instruction == 0x5b04
            && !prior.next_target && (prior.ax == 0x7c || prior.ax == 0x7d)
            && prior.si == (prior.ax == 0x7c ? 0x5902 : 0x5906)
            && checkpoint.generation == prior.generation && checkpoint.game_segment == prior.game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed && checkpoint.map_navigation
            && checkpoint.cx == prior.cx && checkpoint.base_occupied_phase == 1
            && checkpoint.next_instruction == 0x5b05 && checkpoint.next_target == 0x44a6
            && checkpoint.ax == prior.ax && checkpoint.si == prior.si && checkpoint.helper_segment == prior.game_segment) {
            post_gx_sequence_ = checkpoint; return;
        }
        if (prior.base_occupied_phase == 2 || prior.base_occupied_phase == 3) {
            const bool linked = prior.map_navigation && prior.cx == 0x8528
                && checkpoint.generation == prior.generation && checkpoint.game_segment == prior.game_segment
                && checkpoint.eon_owned && !checkpoint.original_execution_observed
                && checkpoint.map_navigation && checkpoint.cx == prior.cx;
            const bool converted = prior.base_occupied_phase == 2 && prior.next_instruction == 0x5b6c
                && prior.next_target == 0x47c6 && checkpoint.base_occupied_phase == 3
                && checkpoint.next_instruction == 0x5b82 && checkpoint.next_target == 0x0124
                && checkpoint.ax == 0x1b && checkpoint.si == prior.si + 4U;
            const bool returned = prior.base_occupied_phase == 3 && prior.next_instruction == 0x5b82
                && prior.next_target == 0x0124 && prior.ax == 0x1b && !checkpoint.base_occupied_phase
                && checkpoint.next_instruction == 0x85a5 && !checkpoint.next_target && checkpoint.ax <= 7
                && checkpoint.si == prior.si && checkpoint.remaining >= 1 && checkpoint.remaining <= 8
                && checkpoint.dx == 0xb1U - checkpoint.remaining;
            if (!linked || (!converted && !returned))
                throw std::runtime_error("Rejected detached base occupied display");
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.map_navigation && prior.cx == 0x8528 && prior.next_instruction == 0x8562
            && prior.next_target == 0x068a && checkpoint.generation == prior.generation
            && checkpoint.game_segment == prior.game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == prior.cx
            && checkpoint.base_occupied_phase == 1 && checkpoint.next_instruction == 0x5b05
            && checkpoint.next_target == 0x44a6 && checkpoint.ax < 180
            && checkpoint.helper_segment == prior.game_segment) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_record_rendered
        && post_gx_sequence_ && post_gx_record_render_ && post_gx_record_render_->base_direct) {
        const auto& prior = *post_gx_sequence_;
        if (prior.base_occupied_phase != 1 || prior.next_instruction != 0x5b05 || prior.next_target != 0x44a6
            || post_gx_record_render_->index != prior.ax || checkpoint.generation != prior.generation
            || checkpoint.game_segment != prior.game_segment || !checkpoint.eon_owned
            || checkpoint.original_execution_observed || checkpoint.base_occupied_phase != 2
            || checkpoint.next_instruction != 0x5b6c || checkpoint.next_target != 0x47c6
            || checkpoint.ax != prior.ax || checkpoint.si != prior.si)
            throw std::runtime_error("Rejected detached base occupied conversion");
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && !checkpoint.status_update_selector_one
        && !post_gx_sequence_->status_update_selector_one
        && checkpoint.status_update_dispatch && post_gx_sequence_->status_update_dispatch) {
        const auto& prior = *post_gx_sequence_;
        const auto from = [&](std::uint16_t ip, std::uint16_t target) {
            return prior.next_instruction == ip && prior.next_target == target;
        };
        const auto to = [&](std::uint16_t ip, std::uint16_t target) {
            return checkpoint.next_instruction == ip && checkpoint.next_target == target;
        };
        const bool animation = from(0x7be1, 0x7b86) && to(0x7b89, 0x6bc2);
        const bool cursor_restore = from(0x7b89, 0x6bc2) && !prior.status_sprite_restore_phase
            && to(0x6bca, 0) && checkpoint.status_sprite_restore_phase == 1
            && checkpoint.status_sprite_restore_si == prior.si;
        const bool clock_call = (from(0x7b89, 0x6bc2) && !prior.status_sprite_restore_phase)
            || (from(0x7b8c, 0x86c7) && prior.status_sprite_restore_phase == 4);
        const bool clock = clock_call && !checkpoint.status_sprite_restore_phase && (to(0x7b8f, 0xa144)
            || to(0x8823, 0xbcf4) || to(0x88a5, 0) || to(0x87d0, 0xbcf4));
        const bool resumed_clock = (from(0x8823, 0xbcf4) || from(0x88a5, 0) || from(0x87d0, 0xbcf4))
            && (to(0x7b8f, 0xa144) || to(0x88a5, 0) || to(0x87d0, 0xbcf4))
            && (!from(0x87d0, 0xbcf4) || to(0x7b8f, 0xa144))
            && !checkpoint.status_sprite_restore_phase;
        const bool position = from(0x7b8f, 0xa144) && (to(0x7b92, 0xb29f) || to(0xa19a, 0xd451));
        const bool scan = (from(0x7b92, 0xb29f) && (to(0xb2b4, 0) || to(0x7b95, 0xc3f7)))
            || (from(0xb2b4, 0) && to(0x7b95, 0xc3f7));
        const bool assign = from(0x7b95, 0xc3f7) && to(0x7b98, 0xbf3f);
        const bool finish = from(0x7b98, 0xbf3f) && to(0x7be2, 0);
        if (animation || cursor_restore || clock || resumed_clock || position || scan || assign || finish) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && is_millennium_dos_map_target_commit(*post_gx_sequence_, checkpoint)) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
                && post_gx_ega_return_->next_instruction == 0x5b94 && post_gx_ega_return_->ax == 3)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_ && post_gx_ega_return_->value_changed
                && post_gx_ega_return_->next_instruction == 0xd52c && post_gx_ega_return_->ax == 1
                && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
                && post_gx_final_video_return_->next_address == 0xd52b))
        && post_gx_sequence_
        && post_gx_sequence_->map_navigation
        && ((post_gx_sequence_->cx == 0x8528 && post_gx_sequence_->next_instruction == 0x852e
                && post_gx_sequence_->ax == 0x0f && checkpoint.next_instruction == 0x8562
                && checkpoint.next_target == 0x068a && checkpoint.ax == 0xa8)
            || (post_gx_sequence_->cx == 0x85d4 && post_gx_sequence_->next_instruction == 0x85da
                && post_gx_sequence_->ax == 0x72 && checkpoint.next_instruction == 0x85e8
                && !checkpoint.next_target && checkpoint.ax == 0x72))
        && post_gx_sequence_->next_target == 0x5b1f && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation
        && checkpoint.cx == post_gx_sequence_->cx) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
                && post_gx_ega_return_->next_instruction == 0x5b94 && post_gx_ega_return_->ax == 3)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_ && post_gx_ega_return_->value_changed
                && post_gx_ega_return_->next_instruction == 0xd52c && post_gx_ega_return_->ax == 1
                && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
                && post_gx_final_video_return_->next_address == 0xd52b))
        && post_gx_sequence_ && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x8cf9
        && post_gx_sequence_->base_occupied_phase == 1 && post_gx_sequence_->next_instruction == 0x5b05
        && post_gx_sequence_->next_target == 0x44a6 && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x8cf9
        && !checkpoint.base_occupied_phase && checkpoint.next_instruction == 0x8d6a
        && checkpoint.next_target == 0x9462) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && post_gx_ega_return_ && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 3)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_ && post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && post_gx_final_video_return_->returned_ax == 0x34))
        && post_gx_sequence_ && post_gx_sequence_->map_navigation && post_gx_sequence_->cx == 0x8cf9
        && post_gx_sequence_->next_instruction == 0x8d55 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_sequence_->ax == 0x10 && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.cx == 0x8cf9
        && checkpoint.next_instruction == 0x8d67 && checkpoint.next_target == 0x5a7b && checkpoint.ax <= 2) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool returned = state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
            && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
            && post_gx_ega_return_->next_instruction == 0x5b94
            && post_gx_ega_return_->ax == (prior.cx==0x6faa ? 1 : 3);
        const bool category = returned && (prior.cx == 0xaf50 || prior.cx==0x6faa) && prior.next_instruction == 0xae40
            && prior.next_target == 0x5b1f && prior.ax == 0x71 && !prior.command_icon_phase
            && checkpoint.command_icon_phase == 1 && checkpoint.command_icon_object >= 4
            && (checkpoint.command_icon_object - 4U) % 0x50U == 0
            && (checkpoint.command_icon_object - 4U) / 0x50U < 32 && checkpoint.command_icon_selector <= 0x37
            && checkpoint.next_instruction == 0xae75 && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x65;
        const bool base = returned && prior.command_icon_phase == 1 && prior.next_instruction == 0xae75
            && prior.next_target == 0x5b1f && prior.ax == 0x65 && checkpoint.command_icon_phase == 2
            && checkpoint.next_instruction == 0xae84 && checkpoint.next_target == 0x5b0f
            && checkpoint.ax == 0x5aU + (prior.command_icon_selector < 9 ? prior.command_icon_selector : 9U);
        const bool wrapper = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.command_icon_phase == 2 && prior.next_instruction == 0xae84 && prior.next_target == 0x5b0f
            && checkpoint.command_icon_phase == 3 && checkpoint.next_instruction == 0x5b15
            && checkpoint.next_target == 0x5b1f && checkpoint.ax == prior.ax;
        const bool conversion = state_ == MillenniumDosNativeProcessState::startup_post_gx_record_rendered
            && post_gx_record_render_ && prior.command_icon_phase == 3 && prior.next_instruction == 0x5b15
            && prior.next_target == 0x5b1f && post_gx_record_render_->index == prior.ax
            && checkpoint.command_icon_phase == 4 && checkpoint.next_instruction == 0x5b6c
            && checkpoint.next_target == 0x47c6 && checkpoint.ax == prior.ax;
        const bool mcga_conversion = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 4 && prior.next_instruction == 0x5b6c
            && prior.next_target == 0x47c6 && checkpoint.command_icon_phase == 5
            && checkpoint.next_instruction == 0x5b82 && checkpoint.next_target == 0x0124
            && checkpoint.ax == 0x1b;
        const bool mcga_blit = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 5 && prior.next_instruction == 0x5b82
            && prior.next_target == 0x124 && prior.ax == 0x1b && checkpoint.command_icon_phase == 6
            && checkpoint.next_instruction == 0xae87 && checkpoint.next_target == 0xae28;
        const bool mcga_map_return = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 6 && prior.next_instruction == 0xae87
            && prior.next_target == 0xae28 && checkpoint.command_icon_phase == 7
            && checkpoint.next_instruction == 0xafbd && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x74;
        const bool mcga_map_icons = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 7 && prior.next_instruction == 0xafbd
            && prior.next_target == 0x5b1f && prior.ax == 0x74 && checkpoint.command_icon_phase == 8
            && checkpoint.next_instruction == 0xafc7 && checkpoint.next_target == 0xae89;
        const bool mcga_map_annotation = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 8 && prior.next_instruction == 0xafc7
            && prior.next_target == 0xae89 && checkpoint.command_icon_phase == 9
            && checkpoint.next_instruction == 0xafc7 && !checkpoint.next_target;
        const bool mcga_map_cursor = state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
            && prior.cx == 0x6faa && prior.command_icon_phase == 9 && prior.next_instruction == 0xafc7
            && !prior.next_target && checkpoint.command_icon_phase == 10
            && checkpoint.next_instruction == 0xafd7 && checkpoint.next_target == 0x0b76;
        if ((category || base || wrapper || conversion || mcga_conversion || mcga_blit || mcga_map_return || mcga_map_icons || mcga_map_annotation || mcga_map_cursor)
            && checkpoint.cx == prior.cx
            && (category || (checkpoint.command_icon_object == prior.command_icon_object
                && checkpoint.command_icon_selector == prior.command_icon_selector))) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->generation == checkpoint.generation
        && post_gx_sequence_->game_segment == checkpoint.game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && post_gx_sequence_->map_navigation
        && post_gx_sequence_->cx == 0x6faa && post_gx_sequence_->command_icon_phase == 10
        && post_gx_sequence_->next_instruction == 0xafd7 && post_gx_sequence_->next_target == 0x0b76
        && !checkpoint.map_navigation && !checkpoint.command_icon_phase && checkpoint.cx == 0x6faa
        && checkpoint.command_icon_object == post_gx_sequence_->command_icon_object
        && checkpoint.command_icon_selector == post_gx_sequence_->command_icon_selector
        && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
        && !checkpoint.remaining && !checkpoint.stream_call_depth) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && (is_millennium_dos_file_error_transition(*post_gx_sequence_, checkpoint)
            || is_millennium_dos_colony_panel_transition(*post_gx_sequence_, checkpoint)
            || is_millennium_dos_industry_panel_prefix_transition(*post_gx_sequence_, checkpoint)
            || is_millennium_dos_industry_panel_detail_transition(*post_gx_sequence_, checkpoint)
            || detail::is_millennium_dos_home_order_text_transition(*post_gx_sequence_, checkpoint))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    // $b868 clears the selector and returns through $b0bf to the main loop.
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->target_list_active && post_gx_sequence_->next_instruction == 0xb868
        && post_gx_sequence_->next_target == 0x0ef7 && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && !checkpoint.target_list_active && !checkpoint.map_navigation
        && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    // The mode-five object list returns through $75f3/$7601 to $b06b.
    // Hover draws return to that same dispatcher. Cursor hide precedes the
    // $b078 comparison; the later preview services remain separate.
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool research_map_clear = prior.next_instruction == 0x75f3 && !prior.next_target
            && prior.cx == 0xb01b && prior.f4_draw.call == MillenniumDosF4DrawCall::complete
            && prior.f4_draw.index == 39 && prior.f4_draw.return_instruction == 0xb063
            && checkpoint.cx == 0xb01b && checkpoint.next_instruction == 0x067b
            && checkpoint.next_target == 0x05f7 && checkpoint.remaining == 1
            && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::complete
            && checkpoint.f4_draw.index == 39;
        const bool research_map_clear_return = prior.next_instruction == 0x067b
            && prior.next_target == 0x05f7 && prior.cx == 0xb01b && prior.remaining == 1
            && prior.f4_draw.call == MillenniumDosF4DrawCall::complete && prior.f4_draw.index == 39
            && checkpoint.cx == 0xb01b && checkpoint.next_instruction == 0x76e9
            && checkpoint.next_target == 0x0b76 && !checkpoint.remaining
            && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::complete && checkpoint.f4_draw.index == 39;
        const bool research_entry = prior.next_instruction == 0x76e8
            && prior.next_target == 0xb01b && prior.cx == 0xb01b
            && checkpoint.map_navigation && checkpoint.cx == 0xb01b
            && checkpoint.next_instruction == 0xb060 && checkpoint.next_target == 0x4d2c
            && checkpoint.ax == 5;
        const bool screen_saved = prior.next_instruction == 0xb060 && prior.next_target == 0x4d2c
            && prior.cx == 0xb01b && checkpoint.cx == 0xb01b && checkpoint.map_navigation
            && ((checkpoint.next_instruction == 0x4d33 && !checkpoint.next_target && checkpoint.ax == 5)
                || (checkpoint.next_instruction == 0xb060 && checkpoint.next_target == 0x9dd5
                    && checkpoint.ax == 5));
        const bool research_screen_finished = prior.next_instruction == 0x4d33
            && !prior.next_target && prior.ax == 5 && prior.cx == 0xb01b
            && checkpoint.cx == 0xb01b && checkpoint.map_navigation
            && checkpoint.next_instruction == 0xb060 && checkpoint.next_target == 0x9dd5;
        const bool research_list_begin = prior.next_instruction == 0xb060 && prior.next_target == 0x9dd5
            && prior.cx == 0xb01b && checkpoint.cx == 0xb01b && checkpoint.map_navigation
            && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::template_stream
            && checkpoint.f4_draw.return_instruction == 0x9e30
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7;
        const bool map_return_finished = prior.next_instruction == 0x76ef && !prior.next_target
            && prior.cx == 0xb01b && prior.f4_draw.call == MillenniumDosF4DrawCall::complete
            && prior.f4_draw.index == 39 && checkpoint.cx == 0xb01b && checkpoint.target_list_active
            && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0xb06b
            && checkpoint.f4_draw.call != MillenniumDosF4DrawCall::complete;
        const bool begin = prior.next_instruction == 0x76ef && !prior.next_target
            && prior.cx == 0xb01b && prior.f4_draw.call == MillenniumDosF4DrawCall::complete
            && prior.f4_draw.index == 39 && checkpoint.target_list_active
            && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0xb06b;
        const bool poll = prior.target_list_active && prior.next_instruction == 0x760f
            && prior.next_target == 0xb06b
            && ((checkpoint.next_instruction == 0xb075 && checkpoint.next_target == 0x9ebc)
                    || (checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f4_navigation_active && checkpoint.remaining == 1
                    && checkpoint.f4_navigation_draw.return_instruction == 0xa13b));
        const bool hover = prior.target_list_active && prior.next_instruction == 0x067b
            && prior.next_target == 0x05f7 && prior.f4_navigation_active
            && ((checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f4_navigation_active && prior.f4_navigation_draw.return_instruction == 0xa13b
                    && checkpoint.f4_navigation_draw.return_instruction == 0xa143)
                || (checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0xb06b
                    && !checkpoint.f4_navigation_active));
        const bool hide = prior.target_list_active && prior.next_instruction == 0xb075
            && prior.next_target == 0x9ebc && checkpoint.next_instruction == 0x9ec2
            && checkpoint.next_target == 0x0b0c;
        const bool released = prior.target_list_active && prior.next_instruction == 0x9ec2
            && prior.next_target == 0x0b0c && checkpoint.next_instruction == 0xb078 && !checkpoint.next_target;
        const bool choice = prior.target_list_active && prior.next_instruction == 0xb078 && !prior.next_target
            && ((checkpoint.next_instruction == 0xb0a5 && checkpoint.next_target == 0xb88a)
                || (checkpoint.next_instruction == 0xb0bc && checkpoint.next_target == 0xb7bc));
        const bool preview = prior.target_list_active
            && ((prior.next_instruction == 0xb0bc && prior.next_target == 0xb7bc
                    && checkpoint.next_instruction == 0xb7c7 && checkpoint.next_target == 0x4d36
                    && checkpoint.ax == 0x12)
                || (prior.next_instruction == 0xb7c7 && prior.next_target == 0x4d36
                    && checkpoint.next_instruction == 0xb7c7 && checkpoint.next_target == 0x0666
                    && checkpoint.ax == 0x14b)
                || (prior.next_instruction == 0xb7c7 && prior.next_target == 0x0666
                    && checkpoint.next_instruction == 0xb839 && !checkpoint.next_target)
                || (prior.next_instruction == 0xb839 && !prior.next_target
                    && checkpoint.next_instruction == 0xb868 && checkpoint.next_target == 0x0ef7)
                || (prior.next_instruction == 0xb868 && prior.next_target == 0x0ef7
                    && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                    && !checkpoint.target_list_active));
        if (research_map_clear || research_map_clear_return || map_return_finished || research_entry || screen_saved || research_screen_finished || research_list_begin || begin || poll || hover || hide || released || choice || preview) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    // Do not admit detached steps in the inline home-order stream through
    // the more general $05f7 progression below.
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->next_target == 0x05f7
        && post_gx_sequence_->map_navigation && (post_gx_sequence_->ax == 0x42 || post_gx_sequence_->ax == 0x47)
        && post_gx_sequence_->helper_segment == post_gx_sequence_->game_segment
        && post_gx_sequence_->helper_offset >= 0xaecb && post_gx_sequence_->helper_offset <= 0xaece)
        throw std::runtime_error("Rejected detached home-order inline stream");
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        const bool file_confirm = prior.cx == 0x74c7 && checkpoint.cx == prior.cx
            && ((prior.next_instruction == 0x74cd && !prior.next_target
                    && checkpoint.next_instruction == 0x74d0 && checkpoint.next_target == 0x0666 && checkpoint.ax == 0x1a2)
                || (prior.next_instruction == 0x74d0 && prior.next_target == 0x0666 && prior.ax == 0x1a2
                    && checkpoint.next_instruction == 0x74d3 && !checkpoint.next_target)
                || (prior.next_instruction == 0x74d3 && !prior.next_target
                    && checkpoint.next_instruction == 0x74de && checkpoint.next_target == 0x75f3 && checkpoint.ax == 0x2f)
                || (prior.next_instruction == 0x74de && prior.next_target == 0x75f3 && prior.ax == 0x2f
                    && checkpoint.next_instruction == 0x74e1 && checkpoint.next_target == 0x0bdf)
                || (prior.next_instruction == 0x74e1 && prior.next_target == 0x0bdf
                    && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76));
        if (file_confirm) { post_gx_sequence_ = checkpoint; return; }
        const bool file_restore_call = prior.cx == 0x74c7 && checkpoint.cx == 0x74c7
            && checkpoint.map_navigation == prior.map_navigation
            && ((prior.next_instruction == 0x76e8 && prior.next_target == 0x74c7
                    && checkpoint.next_instruction == 0x74ca && checkpoint.next_target == 0x4d36
                    && checkpoint.ax == 0x22)
                || (prior.next_instruction == 0x74ca && prior.next_target == 0x4d36 && prior.ax == 0x22
                    && checkpoint.next_instruction == 0x74cd && !checkpoint.next_target));
        if (file_restore_call) { post_gx_sequence_ = checkpoint; return; }
        const bool file_yes = prior.cx == 0x74fc && checkpoint.cx == prior.cx
            && checkpoint.map_navigation == prior.map_navigation
            && ((prior.next_instruction == 0x76e8 && prior.next_target == 0x74fc
                    && checkpoint.next_instruction == 0x7504 && checkpoint.next_target == 0x0b0c
                    && checkpoint.ax == 0)
                || (prior.next_instruction == 0x7504 && prior.next_target == 0x0b0c && !prior.ax
                    && checkpoint.next_instruction == 0xd413 && !checkpoint.next_target && !checkpoint.ax));
        if (file_yes) { post_gx_sequence_ = checkpoint; return; }
        const bool file_no = prior.cx == 0x7500 && checkpoint.cx == prior.cx
            && ((prior.next_instruction == 0x76e8 && prior.next_target == 0x7500
                    && checkpoint.next_instruction == 0x7504 && checkpoint.next_target == 0x0b0c
                    && checkpoint.ax == 1 && checkpoint.map_navigation == prior.map_navigation)
                || (prior.next_instruction == 0x7504 && prior.next_target == 0x0b0c && prior.ax == 1
                    && checkpoint.next_instruction == 0x7455 && !checkpoint.next_target
                    && checkpoint.ax == 0x76e9 && !checkpoint.map_navigation));
        if (file_no) { post_gx_sequence_ = checkpoint; return; }
        const bool slot_redraw_begin = !prior.map_navigation && !prior.file_slot_redraw_phase
            && (prior.cx == 0x7511 || prior.cx == 0x7519 || prior.cx == 0x7500)
            && prior.next_instruction == 0x746e && prior.next_target == 0x7b47
            && checkpoint.map_navigation && checkpoint.file_slot_redraw_phase == 1
            && checkpoint.file_slot_redraw_load == (prior.cx == 0x7519)
            && checkpoint.next_instruction == 0x7948 && !checkpoint.next_target && checkpoint.ax == 1;
        const bool slot_redraw_end = prior.map_navigation && prior.file_slot_redraw_phase == 1
            && prior.next_instruction == 0x799a && !prior.next_target && !prior.remaining
            && !checkpoint.map_navigation && checkpoint.file_slot_redraw_phase == 2
            && checkpoint.file_slot_redraw_load == prior.file_slot_redraw_load
            && checkpoint.next_instruction == 0x7471 && checkpoint.next_target == 0x0edb;
        const bool slot_background = prior.file_slot_redraw_phase == 2 && !prior.map_navigation
            && prior.next_instruction == 0x7471 && prior.next_target == 0x0edb
            && checkpoint.file_slot_redraw_phase == 3 && !checkpoint.map_navigation
            && checkpoint.next_instruction == 0x747d && checkpoint.next_target == 0x6a85;
        const bool slot_tables = prior.file_slot_redraw_phase == 4 && prior.next_instruction == 0x7480
            && !prior.next_target && checkpoint.file_slot_redraw_phase == 5
            && checkpoint.next_instruction == 0x749b && checkpoint.next_target == 0x6a85;
        const bool slot_layout = prior.file_slot_redraw_phase == 6 && prior.next_instruction == 0x749e
            && prior.next_target == 0x5bf5 && checkpoint.file_slot_redraw_phase == 7
            && checkpoint.next_instruction == 0x74a1 && checkpoint.next_target == 0x0eea;
        const bool slot_cursor = prior.file_slot_redraw_phase == 7 && prior.next_instruction == 0x74a1
            && prior.next_target == 0x0eea && checkpoint.file_slot_redraw_phase == 8
            && checkpoint.next_instruction == 0x74a4 && checkpoint.next_target == 0x0b76;
        const bool slot_wait = prior.file_slot_redraw_phase == 8 && prior.next_instruction == 0x74a4
            && prior.next_target == 0x0b76 && checkpoint.file_slot_redraw_phase == 8
            && checkpoint.next_instruction == 0x74a7 && checkpoint.next_target == 0x0bdf;
        const bool slot_show = prior.file_slot_redraw_phase == 8 && prior.next_instruction == 0x74a7
            && prior.next_target == 0x0bdf && checkpoint.file_slot_redraw_phase == 9
            && checkpoint.next_instruction == 0x74aa && !checkpoint.next_target;
        const bool slot_outer = prior.file_slot_redraw_phase == 9 && prior.next_instruction == 0x74aa
            && !prior.next_target && !checkpoint.file_slot_redraw_phase
            && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb;
        const bool slot_sprite = ((prior.file_slot_redraw_phase == 3 && prior.next_instruction == 0x747d)
                || (prior.file_slot_redraw_phase == 5 && prior.next_instruction == 0x749b))
            && prior.next_target == 0x6a85
            && ((checkpoint.file_slot_redraw_phase == prior.file_slot_redraw_phase && checkpoint.next_instruction == 0x6b0f
                    && checkpoint.next_target == 0x0124 && checkpoint.remaining)
                || (checkpoint.file_slot_redraw_phase == 4 && prior.file_slot_redraw_phase == 3
                    && checkpoint.next_instruction == 0x7480 && !checkpoint.next_target && !checkpoint.remaining)
                || (checkpoint.file_slot_redraw_phase == 6 && prior.file_slot_redraw_phase == 5
                    && checkpoint.next_instruction == 0x749e && checkpoint.next_target == 0x5bf5 && !checkpoint.remaining));
        if (slot_redraw_begin || slot_redraw_end || slot_background || slot_tables || slot_layout || slot_sprite
            || slot_cursor || slot_wait || slot_show || slot_outer) {
            post_gx_sequence_ = checkpoint; return;
        }
        const bool toggle = prior.next_instruction == 0x76e8 && prior.next_target == 0x74ab
            && prior.cx == 0x74ab && checkpoint.cx == 0x74ab
            && checkpoint.map_navigation == prior.map_navigation
            && checkpoint.next_instruction == 0x74be && checkpoint.next_target == 0x0666
            && (checkpoint.ax == 0x184 || checkpoint.ax == 0x185);
        const bool toggle_return = prior.next_instruction == 0x74be && prior.next_target == 0x0666
            && prior.cx == 0x74ab && (prior.ax == 0x184 || prior.ax == 0x185)
            && checkpoint.cx == 0x74ab && checkpoint.map_navigation
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        if (toggle || toggle_return) { post_gx_sequence_ = checkpoint; return; }
        const bool slot_entry = prior.map_navigation && checkpoint.map_navigation
            && prior.next_instruction == 0x76e8
            && (prior.next_target == 0x7511 || prior.next_target == 0x7519)
            && prior.cx == prior.next_target && checkpoint.cx == prior.cx
            && checkpoint.next_instruction == 0xc958 && checkpoint.next_target == 0x0bd7;
        const bool slot_dispatch = prior.map_navigation && checkpoint.map_navigation
            && prior.next_instruction == 0xc958 && prior.next_target == 0x0bd7
            && checkpoint.cx == prior.cx
            && ((prior.cx == 0x7511 && checkpoint.next_instruction == 0xc6e2
                    && checkpoint.next_target == 0x0557)
                || (prior.cx == 0x7519 && checkpoint.next_instruction == 0xc7f2
                    && checkpoint.next_target == 0x053a));
        const bool slot_return = prior.map_navigation && checkpoint.map_navigation
            && checkpoint.cx == prior.cx && !checkpoint.next_target
            && ((prior.cx == 0x7511 && prior.next_instruction == 0xc6e2
                    && prior.next_target == 0x0557
                    && (checkpoint.next_instruction == 0xc6ea || checkpoint.next_instruction == 0xc652))
                || (prior.cx == 0x7519 && prior.next_instruction == 0xc7f2
                    && prior.next_target == 0x053a
                    && (checkpoint.next_instruction == 0xc7fa || checkpoint.next_instruction == 0xc657)));
        const bool slot_loaded = prior.map_navigation && checkpoint.map_navigation
            && prior.cx == 0x7519 && checkpoint.cx == prior.cx
            && prior.next_instruction == 0xc7fa && !prior.next_target
            && checkpoint.next_instruction == 0xc955 && checkpoint.next_target == 0x9cdd;
        const bool slot_written = prior.map_navigation && checkpoint.map_navigation
            && prior.cx == 0x7511 && checkpoint.cx == prior.cx
            && prior.next_instruction == 0xc6ea && !prior.next_target
            && checkpoint.next_instruction == 0xc974 && !checkpoint.next_target;
        const bool slot_panel_return = prior.map_navigation && !checkpoint.map_navigation
            && checkpoint.cx == prior.cx && checkpoint.ax == 0x76e9
            && ((prior.cx == 0x7511 && prior.next_instruction == 0xc974 && !prior.next_target)
                || (prior.cx == 0x7519 && prior.next_instruction == 0xc955 && prior.next_target == 0x9cdd))
            && checkpoint.next_instruction == 0x7455 && !checkpoint.next_target;
        const bool slot_bounds = !prior.map_navigation && !checkpoint.map_navigation
            && (prior.cx == 0x7511 || prior.cx == 0x7519 || prior.cx == 0x7500) && checkpoint.cx == prior.cx
            && prior.next_instruction == 0x7455 && !prior.next_target && prior.ax == 0x76e9
            && checkpoint.next_instruction == 0x746e && checkpoint.next_target == 0x7b47
            && checkpoint.ax == 0x2e;
        if (slot_entry || slot_dispatch || slot_return || slot_loaded || slot_written || slot_panel_return || slot_bounds) {
            post_gx_sequence_ = checkpoint; return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && (post_gx_sequence_->cx == 0x7415 || post_gx_sequence_->cx == 0x7511
            || post_gx_sequence_->cx == 0x7519) && checkpoint.cx == post_gx_sequence_->cx
        && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        const bool title = prior.next_instruction == 0xc995 && prior.next_target == 0x0666 && prior.ax == 0x12e
            && checkpoint.next_instruction == 0xc9a4 && checkpoint.next_target == 0x0666
            && (checkpoint.ax == 0x184 || checkpoint.ax == 0x185);
        const bool color = is_millennium_dos_file_panel_init_color_transition(prior, checkpoint);
        const bool scan = prior.next_instruction == 0xc9a4 && prior.next_target == 0x0666
            && (prior.ax == 0x184 || prior.ax == 0x185) && checkpoint.next_instruction == 0xc9bb
            && checkpoint.next_target == 0x053a && checkpoint.dx == 0xc60c && checkpoint.remaining == 4;
        const bool header = prior.next_instruction == 0xc9bb && prior.next_target == 0x053a
            && prior.dx == 0xc60c && prior.remaining == 4 && checkpoint.next_instruction == 0xc9d5
            && !checkpoint.next_target && checkpoint.si == 0xc582 && checkpoint.dx == 0xc56c
            && checkpoint.remaining == 4;
        const bool forward = prior.next_instruction == 0xc9d5 && !prior.next_target
            && prior.si == 0xc582 && prior.dx == 0xc56c && prior.remaining == 4
            && checkpoint.next_instruction == 0xc9bb && checkpoint.next_target == 0x053a
            && checkpoint.si == 0xc619 && checkpoint.dx == 0xc619 && checkpoint.remaining == 3;
        const bool slots = prior.next_instruction == 0xc9bb && prior.next_target == 0x053a
            && prior.si == 0xc619 && prior.dx == 0xc619 && prior.remaining == 3
            && checkpoint.next_instruction == 0xc9e8 && !checkpoint.next_target
            && checkpoint.si == 0xc640 && checkpoint.ax == 2 && !checkpoint.remaining;
        const bool list = prior.next_instruction == 0xc9e8 && !prior.next_target
            && prior.si == 0xc640 && prior.ax == 2 && !prior.remaining
            && checkpoint.next_instruction == 0xca37 && !checkpoint.next_target
            && checkpoint.si == 0xc652 && checkpoint.dx == 0x0c04 && checkpoint.ax == 0x189 && !checkpoint.remaining;
        const bool panel_active = prior.next_instruction == 0xca37 && !prior.next_target
            && prior.si == 0xc652 && !prior.remaining && checkpoint.next_instruction == 0x744d
            && checkpoint.next_target == 0x09fa;
        const bool panel_wait_return = prior.next_instruction == 0x744d && prior.next_target == 0x09fa
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        if (title || color || scan || header || forward || slots || list || panel_active || panel_wait_return) {
            post_gx_sequence_ = checkpoint; return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && (post_gx_sequence_->cx == 0x7415 || post_gx_sequence_->cx == 0x7511
            || post_gx_sequence_->cx == 0x7519) && checkpoint.cx == post_gx_sequence_->cx
        && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        const bool first = prior.next_instruction == 0xc989 && prior.next_target == 0x4d36 && prior.ax == 0x23
            && checkpoint.next_instruction == 0xc98f && checkpoint.next_target == 0x4d36 && checkpoint.ax == 0x27;
        const bool second = prior.next_instruction == 0xc98f && prior.next_target == 0x4d36 && prior.ax == 0x27
            && checkpoint.next_instruction == 0xc995 && checkpoint.next_target == 0x0666 && checkpoint.ax == 0x12e;
        if (first || second) { post_gx_sequence_ = checkpoint; return; }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x7428 && !post_gx_sequence_->next_target
        && post_gx_sequence_->cx == 0x7415 && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.next_instruction == 0xc989 && checkpoint.next_target == 0x4d36 && checkpoint.ax == 0x23
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->busy_bulletin_active && post_gx_sequence_->map_navigation
        && post_gx_sequence_->next_instruction == 0x4d33 && !post_gx_sequence_->next_target
        && post_gx_sequence_->ax == 0x15 && checkpoint.busy_bulletin_active && checkpoint.map_navigation
        && checkpoint.next_instruction == 0xbe39 && checkpoint.next_target == 0x0666
        && checkpoint.ax == 0x15f && checkpoint.f5_saved_segment
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x4d33 && !post_gx_sequence_->next_target
        && post_gx_sequence_->ax == 0x22 && post_gx_sequence_->cx == 0x7415
        && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.next_instruction == 0x7428 && !checkpoint.next_target && checkpoint.si == 0x4b1a
        && checkpoint.ax == 15 && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool start = is_millennium_dos_secondary_start_transition(prior, checkpoint);
        const bool completed_return = is_millennium_dos_secondary_completed_return_transition(prior, checkpoint);
        const bool resource_warning_screen = prior.next_instruction == 0x76e8 && prior.next_target == 0x8233
            && !prior.map_navigation && prior.cx == 0x8233 && checkpoint.cx == 0x8233
            && (checkpoint.dx == 0x109 || checkpoint.dx == 0x183);
        const bool special_screen = (((prior.next_instruction == 0x9f1d
                || (prior.next_instruction == 0x9ff1 && checkpoint.secondary_assignment_warning_active))
                && !prior.next_target) || resource_warning_screen)
            && !prior.secondary_special_active && !checkpoint.secondary_list_active
            && checkpoint.secondary_special_active && checkpoint.next_instruction == 0x4d33
            && !checkpoint.next_target && checkpoint.ax == 0x0e
            && (!checkpoint.secondary_assignment_warning_active
                || checkpoint.secondary_assignment_message == 0x16b
                || checkpoint.secondary_assignment_message == 0x16d
                || checkpoint.secondary_assignment_message == 0x16f)
            && checkpoint.research_secondary_saved_generation == checkpoint.generation
            && checkpoint.research_secondary_saved_segment
            && checkpoint.research_secondary_saved_sha256.size() == 64;
        const bool special_rectangle = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x4d33 && !prior.next_target && prior.ax == 0x0e
            && checkpoint.next_instruction == 0x8318 && !checkpoint.next_target
            && checkpoint.research_secondary_saved_generation == prior.research_secondary_saved_generation
            && checkpoint.research_secondary_saved_sha256 == prior.research_secondary_saved_sha256;
        const bool special_text = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x8318 && !prior.next_target
            && checkpoint.next_instruction == 0x832c && !checkpoint.next_target
            && checkpoint.research_secondary_saved_generation == prior.research_secondary_saved_generation
            && checkpoint.research_secondary_saved_sha256 == prior.research_secondary_saved_sha256;
        const bool special_sound = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x832c && !prior.next_target
            && checkpoint.next_instruction == 0x8332 && !checkpoint.next_target;
        const bool special_release = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x8332 && !prior.next_target && !prior.secondary_special_wait_released
            && checkpoint.next_instruction == 0x8332 && !checkpoint.next_target
            && checkpoint.secondary_special_wait_released;
        const bool special_press = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x8332 && !prior.next_target && prior.secondary_special_wait_released
            && checkpoint.next_instruction == 0x8335 && !checkpoint.next_target;
        const bool special_restore = prior.secondary_special_active && checkpoint.secondary_special_active
            && prior.next_instruction == 0x8335 && !prior.next_target
            && checkpoint.next_instruction == 0x8338 && !checkpoint.next_target;
        const bool special_return = prior.secondary_special_active && !checkpoint.secondary_special_active
            && prior.next_instruction == 0x8338 && !prior.next_target
            && ((checkpoint.map_research_panel && checkpoint.secondary_assignment_return_active
                    && checkpoint.next_instruction == 0x7fd0 && checkpoint.next_target == 0x0bd7)
                || (prior.cx == 0x8233 && (prior.dx == 0x109 || prior.dx == 0x183)
                    && checkpoint.map_resource_panel && checkpoint.resource_phase == 5 && checkpoint.cx == 0x8180
                    && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76));
        const bool prefix = prior.secondary_list_active && checkpoint.secondary_list_active
            && prior.next_instruction == 0x9fcd && prior.next_target == 0x9dd5
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::template_stream
            && checkpoint.f4_draw.return_instruction == 0x9e30 && checkpoint.helper_segment;
        const bool stream = is_millennium_dos_secondary_stream_transition(prior, checkpoint);
        const bool wait = prior.secondary_list_active && checkpoint.secondary_list_active
            && prior.next_instruction == 0x9ea6 && prior.next_target == 0x0b76
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.f4_draw.return_instruction == 0x9fd8 && checkpoint.helper_segment;
        const bool cursor = prior.secondary_list_active && checkpoint.secondary_list_active
            && prior.next_instruction == 0x9fe0 && prior.next_target == 0x0bdf
            && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0x9fe1
            && checkpoint.ax == 0x9fe1;
        const bool assignment = prior.secondary_list_active && !checkpoint.secondary_list_active
            && !prior.secondary_special_active && !checkpoint.secondary_special_active
            && prior.next_instruction == 0x9ff1 && !prior.next_target && checkpoint.map_research_panel
            && checkpoint.next_instruction == 0x7fd0 && checkpoint.next_target == 0x0bd7
            && (checkpoint.ax == 0 || (checkpoint.ax >= 8 && checkpoint.ax < 46))
            && checkpoint.secondary_assignment_return_active;
        const bool selected_status = prior.secondary_list_active && !checkpoint.secondary_list_active
            && !prior.secondary_special_active && !checkpoint.secondary_special_active
            && prior.next_instruction == 0x9f1d && !prior.next_target && checkpoint.map_research_panel
            && checkpoint.next_instruction == 0x7fd0 && checkpoint.next_target == 0x0bd7
            && checkpoint.secondary_assignment_return_active && !checkpoint.ax;
        const bool navigation_return = prior.secondary_list_active && checkpoint.secondary_list_active
            && prior.f4_navigation_active && !checkpoint.f4_navigation_active
            && prior.next_instruction == 0x067b && prior.next_target == 0x05f7 && prior.remaining == 1
            && prior.f4_navigation_draw.return_instruction == 0xa143
            && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0x9fe1
            && checkpoint.ax == 0x9fe1 && !checkpoint.remaining && checkpoint.si == prior.si;
        const bool navigation_begin = prior.secondary_list_active && checkpoint.secondary_list_active
            && !prior.f4_navigation_active && checkpoint.f4_navigation_active
            && prior.next_instruction == 0xa0d6 && !prior.next_target
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.helper_segment && checkpoint.remaining == 1
            && checkpoint.f4_navigation_draw.return_instruction == 0xa13b;
        if (start || completed_return || special_screen || special_rectangle || special_text
            || special_sound || special_release || special_press || special_restore || special_return
            || prefix || stream || wait || cursor || assignment || selected_status || navigation_return || navigation_begin) {
            post_gx_sequence_ = checkpoint; return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x7422 && !post_gx_sequence_->next_target
        && post_gx_sequence_->cx == 0x7415 && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.next_instruction == 0x7425 && checkpoint.next_target == 0x4d2c && checkpoint.ax == 0x22
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x7425 && post_gx_sequence_->next_target == 0x4d2c
        && post_gx_sequence_->ax == 0x22 && post_gx_sequence_->cx == 0x7415
        && post_gx_sequence_->map_navigation && checkpoint.map_navigation
        && checkpoint.next_instruction == 0x4d33 && !checkpoint.next_target && checkpoint.ax == 0x22
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && (post_gx_sequence_->cx == 0x7415 || post_gx_sequence_->cx == 0x7511
            || post_gx_sequence_->cx == 0x7519) && checkpoint.cx == post_gx_sequence_->cx
        && post_gx_sequence_->map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool begin = prior.next_instruction == 0x741f && prior.next_target == 0xd0c9
            && ((checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                || (checkpoint.next_instruction == 0x7422 && !checkpoint.next_target && !checkpoint.ax));
        const bool video = prior.next_instruction == 0x0129 && prior.next_target == 0x91 && prior.ax == 0x13
            && checkpoint.next_instruction == 0xcf98 && checkpoint.next_target == 0x95 && checkpoint.ax == 0x10;
        const bool sound = prior.next_instruction == 0xcf98 && prior.next_target == 0x95 && prior.ax == 0x10
            && checkpoint.next_instruction == 0x7422 && !checkpoint.next_target && !checkpoint.ax;
        if (begin || video || sound) { post_gx_sequence_ = checkpoint; return; }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x76e8 && post_gx_sequence_->next_target == 0x7415
        && post_gx_sequence_->cx == 0x7415 && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation
        && ((checkpoint.next_instruction == 0x741f && checkpoint.next_target == 0xd0c9)
            || (checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0xa0d6 && !post_gx_sequence_->next_target
        && post_gx_sequence_->map_navigation && !post_gx_sequence_->completed_draw_phase
        && !post_gx_sequence_->f4_navigation_active && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation
        && ((checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                && !checkpoint.f4_navigation_active)
            || (checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                && checkpoint.f4_navigation_active && checkpoint.helper_segment && checkpoint.remaining == 1
                && checkpoint.f4_navigation_draw.target == 0x0666
                && checkpoint.f4_navigation_draw.return_instruction == 0xa13b))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared && post_gx_sequence_
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.research_secondary_saved_generation == checkpoint.generation
        && checkpoint.research_secondary_saved_segment == post_gx_sequence_->research_secondary_saved_segment
        && checkpoint.research_secondary_saved_offset == post_gx_sequence_->research_secondary_saved_offset
        && checkpoint.research_secondary_saved_sha256.size() == 64
        && checkpoint.research_secondary_saved_sha256 == post_gx_sequence_->research_secondary_saved_sha256) {
        const auto& prior = *post_gx_sequence_;
        const auto cursor_valid = [](const MillenniumDosPostGxSequenceCheckpoint& s) {
            if (s.completed_draw_index > 23) return false;
            switch (s.completed_draw_phase) {
            case 1: return s.completed_draw_target == 0x05f7 && s.completed_draw_return == 0x9da5
                && s.completed_draw_argument == 0x7c12;
            case 2: return s.completed_draw_target == 0x0666 && s.completed_draw_return == 0x9da9
                && s.completed_draw_index < 23;
            case 3: return s.completed_draw_target == 0x0b76 && s.completed_draw_return == 0x9dca;
            case 4: return s.completed_draw_target == 0x0b76 && s.completed_draw_return == 0x76ec;
            case 5: return s.completed_draw_target == 0x0bdf && s.completed_draw_return == 0x76ef;
            default: return false;
            }
        };
        const bool start = !prior.completed_draw_phase && prior.next_instruction == 0x4d5f
            && prior.next_target == 0x4e4f && prior.si == 0x4a4e && prior.ax == 1
            && checkpoint.completed_draw_phase == 1 && checkpoint.completed_draw_index == 0
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7;
        const bool stream = (prior.completed_draw_phase == 1 || prior.completed_draw_phase == 2)
            && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
            && ((checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && (checkpoint.completed_draw_phase == prior.completed_draw_phase
                        || (prior.completed_draw_phase == 1 && checkpoint.completed_draw_phase == 2)
                        || (prior.completed_draw_phase == 2 && checkpoint.completed_draw_phase == 1)))
                || (prior.completed_draw_phase == 2 && checkpoint.completed_draw_phase == 3
                    && checkpoint.next_instruction == 0x9dca && checkpoint.next_target == 0x0b76));
        const bool wait = (prior.completed_draw_phase == 3 && prior.next_instruction == 0x9dca
                && prior.next_target == 0x0b76 && checkpoint.completed_draw_phase == 4
                && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
            || (prior.completed_draw_phase == 4 && prior.next_instruction == 0x76e9
                && prior.next_target == 0x0b76 && checkpoint.completed_draw_phase == 5
                && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf)
            || (prior.completed_draw_phase == 5 && prior.next_instruction == 0x76ec
                && prior.next_target == 0x0bdf && checkpoint.completed_draw_phase == 5
                && checkpoint.next_instruction == 0x76ef && !checkpoint.next_target);
        const bool done = prior.completed_draw_phase == 5 && prior.next_instruction == 0x76ef
            && !prior.next_target && !checkpoint.completed_draw_phase
            && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb;
        if (((start || stream || wait) && cursor_valid(checkpoint)) || done) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_target == 0x9ebc
        && ((post_gx_sequence_->next_instruction == 0x9f1a && checkpoint.next_instruction == 0x9f1d)
            || (post_gx_sequence_->next_instruction == 0x9fee && checkpoint.next_instruction == 0x9ff1))
        && !checkpoint.next_target && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.research_secondary_saved_generation == checkpoint.generation
        && checkpoint.research_secondary_saved_generation == post_gx_sequence_->research_secondary_saved_generation
        && checkpoint.research_secondary_saved_segment == post_gx_sequence_->research_secondary_saved_segment
        && checkpoint.research_secondary_saved_offset == post_gx_sequence_->research_secondary_saved_offset
        && checkpoint.research_secondary_saved_sha256.size() == 64
        && checkpoint.research_secondary_saved_sha256 == post_gx_sequence_->research_secondary_saved_sha256) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x760f
        && ((post_gx_sequence_->next_target == 0x9f03 && post_gx_sequence_->ax == 0x9f03)
            || (post_gx_sequence_->secondary_list_active && post_gx_sequence_->next_target == 0x9fe1
                && post_gx_sequence_->ax == 0x9fe1))
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_navigation == post_gx_sequence_->map_navigation
        && checkpoint.ax == post_gx_sequence_->ax
        && ((checkpoint.next_instruction == 0xa0d6 && !checkpoint.next_target)
            || ((checkpoint.next_instruction == (post_gx_sequence_->next_target == 0x9fe1 ? 0x9fee : 0x9f1a))
                && checkpoint.next_target == 0x9ebc)
            || (post_gx_sequence_->next_target == 0x9f03 && checkpoint.next_instruction == 0x9fee
                && checkpoint.next_target == 0x9ebc))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x4d53
        && post_gx_sequence_->next_target == 0x06cf && post_gx_sequence_->si == 0x4a4e
        && post_gx_sequence_->ax == 1 && checkpoint.next_instruction == 0x4d5f
        && checkpoint.next_target == 0x4e4f && checkpoint.si == 0x4a4e && checkpoint.ax == 1
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_navigation && post_gx_sequence_->map_navigation) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x4d33
        && !post_gx_sequence_->next_target && post_gx_sequence_->ax == 0x11
        && checkpoint.next_instruction == 0x4d53 && checkpoint.next_target == 0x06cf
        && checkpoint.ax == 1 && checkpoint.si == 0x4a4e
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_navigation && post_gx_sequence_->map_navigation) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0xbe31
        && post_gx_sequence_->next_target == 0x4d2c && post_gx_sequence_->ax == 0x15
        && post_gx_sequence_->busy_bulletin_active && post_gx_sequence_->map_navigation
        && checkpoint.next_instruction == 0x4d33 && !checkpoint.next_target
        && checkpoint.busy_bulletin_active && checkpoint.map_navigation && checkpoint.ax == 0x15
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x9d22
        && post_gx_sequence_->next_target == 0x4d2c && post_gx_sequence_->ax == 0x11
        && checkpoint.next_instruction == 0x4d33 && !checkpoint.next_target
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_navigation && post_gx_sequence_->map_navigation) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x76e8
        && post_gx_sequence_->next_target == 0x9d19 && post_gx_sequence_->cx == 0x9d19
        && checkpoint.next_instruction == 0x9d22 && checkpoint.next_target == 0x4d2c
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && checkpoint.map_navigation && post_gx_sequence_->map_navigation
        && !checkpoint.map_research_panel && checkpoint.ax == 0x11) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->map_research_panel && post_gx_sequence_->map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.map_research_panel) {
        const auto& prior = *post_gx_sequence_;
        const bool prepare = prior.next_instruction == 0x7fcd && prior.next_target == 0xd0c9 && prior.ax == 0x106
            && ((checkpoint.next_instruction == 0x129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                || (checkpoint.next_instruction == 0x7fd0 && checkpoint.next_target == 0xbd7));
        const bool retrace = prior.next_instruction == 0x129 && prior.next_target == 0x91 && prior.ax == 0x13
            && checkpoint.next_instruction == 0xcf98 && checkpoint.next_target == 0x95 && checkpoint.ax == 0x0e;
        const bool sound = prior.next_instruction == 0xcf98 && prior.next_target == 0x95 && prior.ax == 0x0e
            && checkpoint.next_instruction == 0x7fd0 && checkpoint.next_target == 0xbd7;
        const bool cursor = prior.next_instruction == 0x7fd0 && prior.next_target == 0xbd7
            && checkpoint.next_instruction == 0x7fd9 && checkpoint.next_target == 0x4c89 && checkpoint.ax == 7
            && !checkpoint.secondary_assignment_return_active;
        const bool outline = prior.next_instruction == 0x7fd9 && prior.next_target == 0x4c89 && prior.ax == 7
            && checkpoint.next_instruction == 0x7fea && checkpoint.next_target == 0x06a6 && checkpoint.ax == 0x1615;
        const bool position = prior.next_instruction == 0x7fea && prior.next_target == 0x06a6 && prior.ax == 0x1615
            && checkpoint.next_instruction == 0x7ff0 && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12;
        const bool text_setup = prior.next_instruction == 0x7ff0 && prior.next_target == 0x05e9 && prior.ax == 0x7c12
            && checkpoint.next_instruction == 0x801f && checkpoint.next_target == 0x0666 && checkpoint.ax != 0;
        const bool empty_text = prior.next_instruction == 0x801f && prior.next_target == 0x0666 && prior.ax == 0xbf
            && checkpoint.next_instruction == 0x80b1 && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12;
        const bool project_text = prior.next_instruction == 0x801f && prior.next_target == 0x0666
            && (prior.ax == 0x42 || prior.ax == 0x43 || prior.ax == 0x45 || prior.ax == 0x46 || prior.ax == 0x47)
            && checkpoint.next_instruction == 0x8032 && checkpoint.next_target == 0x4d2c && checkpoint.ax == 0x13;
        const bool active_project_text = prior.next_instruction == 0x801f && prior.next_target == 0x0666
            && (prior.ax == 0x42 || prior.ax == 0x43 || prior.ax == 0x45 || prior.ax == 0x46 || prior.ax == 0x47)
            && checkpoint.next_instruction == 0x80b1 && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12;
        const bool screen = prior.next_instruction == 0x8032 && prior.next_target == 0x4d2c && prior.ax == 0x13
            && checkpoint.next_instruction == 0x8038 && checkpoint.next_target == 0x073c && checkpoint.ax == 0x0a17;
        const bool position_label = prior.next_instruction == 0x8038 && prior.next_target == 0x073c && prior.ax == 0x0a17
            && checkpoint.next_instruction == 0x803e && checkpoint.next_target == 0x0666 && checkpoint.ax == 0x100;
        const bool requirements = prior.next_instruction == 0x803e && prior.next_target == 0x0666 && prior.ax == 0x100
            && checkpoint.next_instruction == 0x8055 && checkpoint.next_target == 0x7c68 && checkpoint.ax == 0x0b17;
        const bool requirements_return = prior.next_instruction == 0x8055 && prior.next_target == 0x7c68 && prior.ax == 0x0b17
            && checkpoint.map_research_panel
            && ((checkpoint.next_instruction == 0x80b1 && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12)
                || (checkpoint.next_instruction == 0x7fa1 && checkpoint.next_target == 0x0666
                    && checkpoint.ax == 0x012c && !checkpoint.remaining));
        const bool debit_status_position = prior.next_instruction == 0x809a && !prior.next_target
            && !prior.ax && prior.remaining == 90 && checkpoint.next_instruction == 0x80b1
            && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12;
        const bool empty_status_position = prior.next_instruction == 0x809a && !prior.next_target
            && !prior.ax && !prior.remaining && checkpoint.next_instruction == 0x80b1
            && checkpoint.next_target == 0x05e9 && checkpoint.ax == 0x7c12;
        const bool empty_position = prior.next_instruction == 0x80b1 && prior.next_target == 0x05e9 && prior.ax == 0x7c12
            && checkpoint.next_instruction == 0x80b5 && checkpoint.next_target == 0x06f6
            && (checkpoint.ax == 0 || checkpoint.ax == 10);
        const bool show = prior.next_instruction == 0x8142 && prior.next_target == 0x0b76 && prior.ax == 3
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
            && checkpoint.status_video_segment == 0xa000;
        const bool wait = prior.next_instruction == 0x76e9 && prior.next_target == 0x0b76
            && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf;
        const bool held = ((prior.next_instruction == 0x8142 && prior.ax == 3)
                || prior.next_instruction == 0x76e9)
            && prior.next_target == 0x0b76 && checkpoint.next_instruction == prior.next_instruction
            && checkpoint.next_target == prior.next_target && checkpoint.ax == prior.ax;
        const bool number_position = prior.next_instruction == 0x80b5 && prior.next_target == 0x06f6
            && checkpoint.next_instruction == 0x80bb && checkpoint.next_target == 0x073c && checkpoint.ax == 0x1815;
        const bool number = prior.next_instruction == 0x80bb && prior.next_target == 0x073c && prior.ax == 0x1815
            && checkpoint.next_instruction == 0x80c1 && checkpoint.next_target == 0x06e2;
        const bool status = prior.next_instruction == 0x80c1 && prior.next_target == 0x06e2
            && checkpoint.next_instruction == 0x8118 && checkpoint.next_target == 0x0666 && checkpoint.ax == 0x121;
        const bool status_color = prior.next_instruction == 0x8118 && prior.next_target == 0x0666 && prior.ax == 0x121
            && checkpoint.next_instruction == 0x811f && checkpoint.next_target == 0x0666 && checkpoint.ax <= 0x128
            && checkpoint.ax >= 0x121;
        const bool cursor_wait = prior.next_instruction == 0x811f && prior.next_target == 0x0666
            && checkpoint.next_instruction == 0x8142 && checkpoint.next_target == 0x0b76 && checkpoint.ax == 3;
        const bool idle = prior.next_instruction == 0x80c1 && prior.next_target == 0x06e2
            && checkpoint.next_instruction == 0x8107 && checkpoint.next_target == 0x0666
            && (checkpoint.ax == 0x129 || checkpoint.ax == 0x120);
        const bool idle_return = prior.next_instruction == 0x8107 && prior.next_target == 0x0666
            && (prior.ax == 0x129 || prior.ax == 0x120)
            && checkpoint.next_instruction == 0x810b && checkpoint.next_target == 0x5a9c
            && checkpoint.ax <= 13;
        // A nonzero selector enters the separate GX display path. Only the
        // zero selector returns directly from $5a9c to $8142.
        const bool idle_cursor = prior.next_instruction == 0x810b && prior.next_target == 0x5a9c && prior.ax == 0
            && checkpoint.next_instruction == 0x8142 && checkpoint.next_target == 0x0b76 && checkpoint.ax == 3;
        if (prepare || retrace || sound || cursor || outline || position || text_setup || empty_text || project_text || active_project_text
            || screen || position_label || requirements || requirements_return || debit_status_position || empty_status_position || empty_position
            || show || wait || held || number_position || number || status || status_color || cursor_wait
            || idle || idle_return || idle_cursor) {
            post_gx_sequence_ = checkpoint; return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->map_research_panel
        && post_gx_sequence_->map_navigation && post_gx_sequence_->next_instruction == 0x7fc7
        && post_gx_sequence_->next_target == 0x0666 && post_gx_sequence_->ax == 0xd6
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.map_research_panel
        && checkpoint.next_instruction == 0x7fcd && checkpoint.next_target == 0xd0c9 && checkpoint.ax == 0x106) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->map_research_panel && post_gx_sequence_->map_navigation
        && checkpoint.map_research_panel && checkpoint.map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && post_gx_sequence_->eon_owned && !post_gx_sequence_->original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        const bool first_retrace = prior.next_instruction == 0x7fa1 && prior.next_target == 0x0666
            && prior.ax == 0x012c && !prior.remaining
            && checkpoint.next_instruction == 0x7faa && checkpoint.next_target == 0x0124
            && checkpoint.ax == 0x13 && !checkpoint.remaining;
        const bool next_retrace = prior.next_instruction == 0x7faa && prior.next_target == 0x0124
            && prior.ax == 0x13 && prior.remaining < 89
            && checkpoint.next_instruction == 0x7faa && checkpoint.next_target == 0x0124
            && checkpoint.ax == 0x13 && checkpoint.remaining == prior.remaining + 1U;
        const bool restore = prior.next_instruction == 0x7faa && prior.next_target == 0x0124
            && prior.ax == 0x13 && prior.remaining == 89
            && checkpoint.next_instruction == 0x7faf && checkpoint.next_target == 0x4bf7
            && !checkpoint.ax && checkpoint.remaining == 90;
        const bool status_update = prior.next_instruction == 0x7faf && prior.next_target == 0x4bf7
            && !prior.ax && prior.remaining == 90
            && checkpoint.next_instruction == 0x8092 && checkpoint.next_target == 0x863c
            && !checkpoint.ax && checkpoint.remaining == 90;
        const bool complete = prior.next_instruction == 0x8092 && prior.next_target == 0x863c
            && !prior.ax && prior.remaining == 90
            && checkpoint.next_instruction == 0x809a && !checkpoint.next_target && !checkpoint.ax
            && checkpoint.remaining == 90;
        if (first_retrace || next_retrace || restore || status_update || complete) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->map_research_list
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        const bool poll = prior.next_instruction == 0x760f && prior.next_target == 0x9ece
            && !prior.research_list_selection_phase && !prior.f4_navigation_active
            && ((checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb)
                || (checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f4_navigation_active && checkpoint.helper_segment
                    && checkpoint.remaining == 1 && checkpoint.f4_navigation_draw.target == 0x0666)
                || (checkpoint.research_list_selection_phase == 1 && checkpoint.map_navigation
                    && checkpoint.next_instruction == 0x9ebf && checkpoint.next_target == 0x0bd7));
        const bool hide = prior.research_list_selection_phase == 1
            && prior.next_instruction == 0x9ebf && prior.next_target == 0x0bd7
            && checkpoint.research_list_selection_phase == 1
            && checkpoint.next_instruction == 0x9ec2 && checkpoint.next_target == 0x0b0c;
        const bool hide_return = prior.research_list_selection_phase == 1
            && prior.next_instruction == 0x9ec2 && prior.next_target == 0x0b0c
            && ((checkpoint.research_list_selection_phase == 2
                    && checkpoint.next_instruction == 0x9edb && checkpoint.next_target == 0x9ebc)
                || (checkpoint.research_list_selection_phase == 1
                    && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                    && checkpoint.ax == 0x13)
                || (checkpoint.research_list_selection_phase == 3
                    && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                    && checkpoint.ax == 0x13));
        const bool video = (prior.research_list_selection_phase == 1
                || prior.research_list_selection_phase == 3 || prior.research_list_selection_phase == 4)
            && prior.next_instruction == 0x0129 && prior.next_target == 0x91
            && checkpoint.research_list_selection_phase == prior.research_list_selection_phase
            && checkpoint.next_instruction == 0xcf98 && checkpoint.next_target == 0x95;
        const bool sound = (prior.research_list_selection_phase == 1 || prior.research_list_selection_phase == 4)
            && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
            && checkpoint.research_list_selection_phase == 2
            && checkpoint.next_instruction == 0x9edb && checkpoint.next_target == 0x9ebc;
        const bool first_sound = prior.research_list_selection_phase == 3
            && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
            && checkpoint.research_list_selection_phase == 4
            && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
            && checkpoint.ax == 0x13;
        const bool selection = prior.research_list_selection_phase == 2
            && prior.next_instruction == 0x9edb && prior.next_target == 0x9ebc
            && !checkpoint.map_research_list && checkpoint.map_analysis_panel
            && checkpoint.map_navigation && checkpoint.next_instruction == 0x7e53
            && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x0e;
        if (poll || hide || hide_return || video || sound || first_sound || selection) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if ((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
            || state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned)
        && post_gx_sequence_ && post_gx_sequence_->map_research_panel
        && post_gx_sequence_->next_instruction == 0x7fb6 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_ega_return_ && ((!post_gx_ega_return_->value_changed
                && post_gx_ega_return_->next_instruction == 0x5b94)
            || (post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && (post_gx_final_video_return_->returned_ax == 0x34
                    || (post_gx_final_video_return_->returned_ax == 0x100
                        && post_gx_ega_return_->ax == 2 && post_gx_changed_dispatch_
                        && post_gx_changed_dispatch_->prior_ax == 2))
                && post_gx_final_video_return_->next_address == 0xd52b))
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.map_research_panel
        && checkpoint.next_instruction == 0x7fc7 && checkpoint.next_target == 0x0666 && checkpoint.ax == 0xd6) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (post_gx_sequence_ && post_gx_sequence_->map_research_list
        && post_gx_sequence_->next_instruction == 0x4cb6 && post_gx_ega_return_
        && ((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && !post_gx_ega_return_->value_changed && post_gx_ega_return_->next_instruction == 0x5b94)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && post_gx_final_video_return_->returned_ax == 0x34
                && post_gx_final_video_return_->next_address == 0xd52b))
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_research_list
        && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
        && checkpoint.f4_draw.return_instruction == 0x9e30 && checkpoint.helper_offset == 0x7c12) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && post_gx_sequence_->status_update_dispatch
        && post_gx_sequence_->status_update_selector_one && checkpoint.status_update_dispatch
        && checkpoint.status_update_selector_one) {
        const auto& prior = *post_gx_sequence_;
        if (!prior.status_sprite_restore_phase && prior.next_instruction == 0x7b75
            && prior.next_target == 0x6bc2 && checkpoint.status_sprite_restore_phase == 1
            && checkpoint.next_instruction == 0x6bca && !checkpoint.next_target) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool entry = !prior.research_timer_phase && prior.next_instruction == 0x7b75
            && prior.next_target == 0x6bc2 && checkpoint.research_timer_phase == 1
            && checkpoint.next_instruction == 0x87d4 && !checkpoint.next_target;
        const bool first = prior.research_timer_phase == 1 && prior.next_instruction == 0x87d4
            && !prior.next_target && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20
            && ((checkpoint.research_timer_phase == 2 && checkpoint.next_instruction == 0x8846
                    && !checkpoint.next_target)
                || (checkpoint.research_timer_phase == 3 && checkpoint.next_instruction == 0x8823
                    && checkpoint.next_target == 0xbcf4 && checkpoint.research_timer_project));
        const bool sound = prior.research_timer_phase == 3 && prior.next_instruction == 0x8823
            && prior.next_target == 0xbcf4 && checkpoint.research_timer_phase == 2
            && checkpoint.next_instruction == 0x8846 && !checkpoint.next_target
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20
            && checkpoint.research_timer_project == prior.research_timer_project;
        const bool returned = prior.research_timer_phase == 2 && prior.next_instruction == 0x8846
            && !prior.next_target && !checkpoint.research_timer_phase
            && checkpoint.next_instruction == 0x7be2 && !checkpoint.next_target;
        const bool saturated_returned = prior.research_timer_phase == 2 && prior.next_instruction == 0x8846
            && !prior.next_target && checkpoint.research_timer_phase == 6
            && checkpoint.next_instruction == 0xb2b4 && !checkpoint.next_target
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20;
        const bool kind_one = prior.research_timer_phase == 2 && prior.next_instruction == 0x8846
            && !prior.next_target && checkpoint.research_timer_phase == 4
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20
            && checkpoint.research_timer_project && (checkpoint.si == 0x8c02 || checkpoint.si == 0x8be6)
            && ((checkpoint.next_instruction == 0x89a4 && checkpoint.next_target == 0x8b09
                    && checkpoint.research_timer_slot)
                || (checkpoint.next_instruction == 0x89a0 && !checkpoint.next_target
                    && !checkpoint.research_timer_slot));
        const bool kind_one_initialized = prior.research_timer_phase == 4 && prior.next_instruction == 0x89a4
            && prior.next_target == 0x8b09 && (prior.si == 0x8c02 || prior.si == 0x8be6)
            && checkpoint.research_timer_phase == 5
            && checkpoint.next_instruction == 0x890b && checkpoint.next_target == 0xbcf4
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20
            && checkpoint.research_timer_project == prior.research_timer_project
            && checkpoint.research_timer_slot == prior.research_timer_slot
            && checkpoint.si == static_cast<std::uint16_t>(0x281bU + prior.research_timer_project);
        const bool kind_two = prior.research_timer_phase == 2 && prior.next_instruction == 0x8846
            && !prior.next_target && checkpoint.research_timer_phase == 5
            && checkpoint.next_instruction == 0x890b && checkpoint.next_target == 0xbcf4
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20
            && checkpoint.research_timer_project && !checkpoint.research_timer_slot
            && checkpoint.si == static_cast<std::uint16_t>(0x281bU + checkpoint.research_timer_project);
        const bool kind_one_returned = prior.research_timer_phase == 5 && prior.next_instruction == 0x890b
            && prior.next_target == 0xbcf4 && checkpoint.research_timer_phase == 6
            && checkpoint.next_instruction == 0xb2b4 && !checkpoint.next_target
            && checkpoint.research_timer_project == prior.research_timer_project
            && checkpoint.research_timer_saved_da20 == prior.research_timer_saved_da20;
        const bool object_scan = prior.research_timer_phase == 6 && prior.next_instruction == 0xb2b4
            && !prior.next_target && ((checkpoint.research_timer_phase == 0 && checkpoint.next_instruction == 0x7be2
                    && !checkpoint.next_target)
                || (checkpoint.research_timer_phase == 7
                    && ((checkpoint.next_instruction == 0xb2fb && !checkpoint.next_target)
                        || (checkpoint.next_instruction == 0xb2f8 && !checkpoint.next_target)
                        || ((checkpoint.next_instruction == 0xc4a5 || checkpoint.next_instruction == 0xc4f3)
                            && checkpoint.next_target == 0xb72b))));
        const bool resumed_scan = prior.research_timer_phase == 7
            && (prior.next_instruction == 0xb2f8 || prior.next_instruction == 0xb38c)
            && !prior.next_target && ((checkpoint.research_timer_phase == 0 && checkpoint.next_instruction == 0x7be2
                    && !checkpoint.next_target)
                || (checkpoint.research_timer_phase == 7
                    && ((checkpoint.next_instruction == 0xb2fb && !checkpoint.next_target)
                        || (checkpoint.next_instruction == 0xb2f8 && !checkpoint.next_target)
                        || ((checkpoint.next_instruction == 0xc4a5 || checkpoint.next_instruction == 0xc4f3)
                            && checkpoint.next_target == 0xb72b))));
        const bool moved_object = prior.research_timer_phase == 7 && prior.next_instruction == 0xb2fb
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && (checkpoint.next_instruction == 0xb38c || checkpoint.next_instruction == 0xb371)
            && !checkpoint.next_target
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool arrived_object = prior.research_timer_phase == 7 && prior.next_instruction == 0xb371
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb43f && checkpoint.next_target == 0xbcf4
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation
            && (checkpoint.ax == 7 || checkpoint.ax == 0x87);
        const bool arrival_sound = prior.research_timer_phase == 7 && prior.next_instruction == 0xb43f
            && prior.next_target == 0xbcf4 && (prior.ax == 7 || prior.ax == 0x87)
            && checkpoint.research_timer_phase == 7 && checkpoint.next_instruction == 0xb38c
            && !checkpoint.next_target && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool probe_arrival = prior.research_timer_phase == 7 && prior.next_instruction == 0xb371
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb38c && !checkpoint.next_target && !checkpoint.ax
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool colony_arrival = prior.research_timer_phase == 7 && prior.next_instruction == 0xb371
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb529 && !checkpoint.next_target
            && (checkpoint.ax & 0xffU) == 0x65 && (checkpoint.ax >> 8U) <= 4
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool colony_count = prior.research_timer_phase == 7 && prior.next_instruction == 0xb529
            && !prior.next_target && (prior.ax & 0xffU) == 0x65 && (prior.ax >> 8U) <= 4
            && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb536 && !checkpoint.next_target
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation
            && checkpoint.ax >= 2 && checkpoint.ax <= 28;
        const bool colony_record = prior.research_timer_phase == 7 && prior.next_instruction == 0xb536
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb5c6 && checkpoint.next_target == 0xbcf4
            && checkpoint.ax == 3 && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool colony_sound = prior.research_timer_phase == 7 && prior.next_instruction == 0xb5c6
            && prior.next_target == 0xbcf4 && prior.ax == 3 && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb38c && !checkpoint.next_target && checkpoint.ax == 0
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool removed_object = prior.research_timer_phase == 7 && prior.next_instruction == 0xb2fb
            && !prior.next_target && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb339 && checkpoint.next_target == 0xbcf4 && checkpoint.ax == 6
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool removal_sound = prior.research_timer_phase == 7 && prior.next_instruction == 0xb339
            && prior.next_target == 0xbcf4 && prior.ax == 6 && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb2f8 && !checkpoint.next_target
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        const bool activity_direction = prior.research_timer_phase == 7
            && (prior.next_instruction == 0xc4a5 || prior.next_instruction == 0xc4f3)
            && prior.next_target == 0xb72b && checkpoint.research_timer_phase == 7
            && checkpoint.next_instruction == 0xb2f8 && !checkpoint.next_target
            && checkpoint.si == prior.si && checkpoint.generation == prior.generation;
        if (entry || first || sound || returned || saturated_returned || kind_one || kind_one_initialized || kind_two || kind_one_returned
            || object_scan || resumed_scan || moved_object || arrived_object || arrival_sound || activity_direction
            || removed_object || removal_sound || probe_arrival || colony_arrival || colony_count || colony_record || colony_sound) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (post_gx_sequence_ && post_gx_sequence_->map_analysis_panel
        && post_gx_sequence_->analysis_research && post_gx_sequence_->analysis_phase == 8
        && post_gx_sequence_->next_instruction == 0x5ac1 && post_gx_sequence_->next_target == 0x5b1f
        && (post_gx_sequence_->ax == 0x4a || post_gx_sequence_->ax == 0x55 || post_gx_sequence_->ax == 0x57) && post_gx_ega_return_
        && ((state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned
                && !post_gx_ega_return_->value_changed && post_gx_ega_return_->next_instruction == 0x5b94)
            || (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
                && post_gx_ega_return_->value_changed && post_gx_final_video_return_
                && post_gx_final_video_return_->returned_ax == 0x34
                && post_gx_final_video_return_->next_address == 0xd52b))
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_navigation && checkpoint.map_analysis_panel
        && checkpoint.analysis_research && checkpoint.analysis_phase == 8
        && checkpoint.next_instruction == 0x7f64 && !checkpoint.next_target) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        if (prior.map_resource_panel && prior.resource_phase == 5 && prior.next_instruction == 0x76e9
            && prior.next_target == 0x0b76 && checkpoint.map_navigation && checkpoint.map_resource_panel
            && checkpoint.resource_phase == 4 && checkpoint.cx == 0x8180
            && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool begin_toggle = prior.next_instruction == 0x76e8
            && (prior.next_target == 0x8233 || prior.next_target == 0x833c)
            && prior.cx == prior.next_target && !prior.map_navigation
            && checkpoint.map_navigation && checkpoint.map_resource_panel
            && checkpoint.resource_phase == 4 && checkpoint.next_instruction == 0x8260
            && checkpoint.next_target == 0x0b76 && checkpoint.cx == prior.cx;
        const bool resume_toggle = prior.map_navigation && prior.map_resource_panel
            && prior.resource_phase == 4 && prior.next_instruction == 0x8260 && prior.next_target == 0x0b76
            && checkpoint.map_navigation && checkpoint.map_resource_panel && checkpoint.resource_phase == 3
            && checkpoint.next_instruction == 0x820d && !checkpoint.next_target && checkpoint.cx == 0x8180;
        if (begin_toggle || resume_toggle) { post_gx_sequence_ = checkpoint; return; }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool selected = (!prior.map_navigation || (!prior.map_hover_phase && checkpoint.ax >= 4
                && (checkpoint.ax - 4U) % 0x50U == 0 && (checkpoint.ax - 4U) / 0x50U < 32))
            && prior.next_instruction == 0x76e8
            && prior.next_target == 0xaf50 && prior.cx == 0xaf50
            && checkpoint.next_instruction == 0xaf6e && checkpoint.next_target == 0x4e80
            && checkpoint.cx == prior.cx;
        const bool cleared = prior.map_navigation && prior.next_instruction == 0xaf6e
            && prior.next_target == 0x4e80 && checkpoint.next_instruction == 0xaf71
            && checkpoint.next_target == 0xae3a;
        const bool icon = prior.map_navigation && prior.next_instruction == 0xaf71
            && prior.next_target == 0xae3a && checkpoint.next_instruction == 0xae40
            && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x71;
        if (selected || cleared || icon) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        if (prior.map_resource_panel && checkpoint.map_resource_panel && checkpoint.map_navigation) {
            const auto from = prior.next_instruction, to = checkpoint.next_instruction;
            const bool status = (prior.resource_phase == 3 && checkpoint.resource_phase == 3
                    && ((prior.resource_stage == 0 && from == 0x820d && !prior.next_target
                            && checkpoint.resource_stage == 1 && to == 0x821f && checkpoint.next_target == 0x0666
                            && (checkpoint.ax == 0xc4 || checkpoint.ax == 0xc5)
                            && checkpoint.resource_status_index == checkpoint.ax)
                        || (prior.resource_stage == 1 && from == 0x821f && prior.next_target == 0x0666
                            && checkpoint.resource_stage == 2 && to == 0x069f && checkpoint.next_target == 0x05f7
                            && checkpoint.resource_status_index == prior.resource_status_index)
                        || (prior.resource_stage == 2 && from == 0x069f && prior.next_target == 0x05f7
                            && checkpoint.resource_status_index == prior.resource_status_index
                            && checkpoint.resource_stage == 2 && to == 0x069f && checkpoint.next_target == 0x05f7
                            && checkpoint.helper_offset > prior.helper_offset)))
                || (prior.resource_phase == 3 && checkpoint.resource_phase == 4 && !checkpoint.resource_stage
                    && prior.resource_stage == 2 && from == 0x069f && prior.next_target == 0x05f7
                    && to == 0x8222 && !checkpoint.next_target && checkpoint.ax == 0x0109
                    && checkpoint.resource_status_drawn == (prior.resource_status_index == 0xc4 ? 2 : 3))
                || (prior.resource_phase == 4 && checkpoint.resource_phase == 4
                    && ((from == 0x8222 && !prior.next_target && prior.ax == 0x0109
                            && ((to == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                                || (to == 0x8228 && !checkpoint.next_target && checkpoint.ax == 0x0109)))
                        || (from == 0x0129 && prior.next_target == 0x91 && prior.ax == 0x13
                            && to == 0xcf98 && checkpoint.next_target == 0x95 && checkpoint.ax == 0x0e)
                        || (from == 0xcf98 && prior.next_target == 0x95 && prior.ax == 0x0e
                            && to == 0x8228 && !checkpoint.next_target)
                        || (from == 0x8228 && !prior.next_target && to == 0x8230
                            && checkpoint.next_target == 0x0bdf && checkpoint.status_video_segment == 0xa000)));
            if (status) { post_gx_sequence_ = checkpoint; return; }
            const bool text = prior.resource_phase >= 1 && prior.resource_phase <= 2
                && checkpoint.resource_phase >= 1 && checkpoint.resource_phase <= 3
                && prior.resource_row < 15 && checkpoint.resource_row < 15
                && ((prior.resource_stage == 0 && checkpoint.resource_stage == 1
                        && prior.resource_phase == 1 && (from == 0x81b4 || from == 0x7c41)
                        && to == 0x7c46 && checkpoint.next_target == 0x068a)
                    || (prior.resource_stage == 1 && checkpoint.resource_stage == 2
                        && from == 0x7c46 && prior.next_target == 0x068a && to == 0x069f
                        && checkpoint.next_target == 0x05f7 && !checkpoint.resource_glyph)
                    || (prior.resource_stage == 2 && from == 0x069f && prior.next_target == 0x05f7
                        && ((checkpoint.resource_stage == 2 && to == 0x069f && checkpoint.next_target == 0x05f7
                                && checkpoint.resource_glyph == prior.resource_glyph + 1U
                                && checkpoint.resource_drawn[prior.resource_row] == prior.resource_glyph + 1U)
                            || (checkpoint.resource_stage == 3 && to == 0x7c51 && !checkpoint.next_target
                                && !checkpoint.resource_glyph)))
                    || (prior.resource_stage == 3 && checkpoint.resource_stage == 4 && !checkpoint.resource_glyph
                        && ((prior.resource_phase == 1 && from == 0x7c51 && to == 0x7c58)
                            || (prior.resource_phase == 2 && (from == 0x81b7 || from == 0x81e7) && to == 0x81fa))
                        && checkpoint.next_target == 0x06e2)
                    || (prior.resource_stage == 4 && prior.next_target == 0x06e2
                        && ((checkpoint.resource_stage == 4 && to == from && checkpoint.next_target == 0x06e2
                                && checkpoint.resource_glyph == prior.resource_glyph + 1U)
                            || (!checkpoint.next_target && !checkpoint.resource_glyph
                                && ((checkpoint.resource_phase == 1 && checkpoint.resource_stage == 0 && to == 0x7c41)
                                    || (checkpoint.resource_phase == 2 && checkpoint.resource_stage == 3
                                        && (to == 0x81b7 || to == 0x81e7))
                                    || (checkpoint.resource_phase == 3 && to == 0x820d)))))
                    || (prior.resource_phase == 2 && prior.resource_stage == 3
                        && (from == 0x81b7 || from == 0x81e7) && !checkpoint.next_target
                        && ((checkpoint.resource_phase == 2 && to == 0x81e7)
                            || (checkpoint.resource_phase == 3 && to == 0x820d))));
            if (text) { post_gx_sequence_ = checkpoint; return; }
        }
        if (prior.energy_status_selector_phase || checkpoint.energy_status_selector_phase) {
            const auto a = prior.energy_status_selector_phase;
            const auto b = checkpoint.energy_status_selector_phase;
            const bool valid = (prior.cx == 0x834e || prior.cx == 0x9d19 || prior.cx == 0x9dcb || prior.cx == 0x7f75
                || prior.cx == 0x7fb0 || prior.cx == 0x7339) && checkpoint.cx == prior.cx
                && prior.status_video_segment == 0xa000 && checkpoint.status_video_segment == 0xa000
                && ((a == 0 && (b == 1 || (b == 3 && (prior.cx == 0x7f75 || prior.cx == 0x9dcb)))
                        && prior.next_instruction == 0x76e5 && prior.next_target == 0xd104
                        && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                    || ((a == 1 || a == 2 || a == 3) && b == a && prior.next_instruction == 0x0129
                        && prior.next_target == 0x91 && prior.ax == 0x13 && checkpoint.next_instruction == 0xcf98
                        && checkpoint.next_target == 0x95 && checkpoint.ax == 0x0e)
                    || ((a == 1 || (a == 3 && (prior.cx == 0x7f75 || prior.cx == 0x9dcb)))
                        && b == 2 && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
                        && prior.ax == 0x0e && checkpoint.next_instruction == 0x0129
                        && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                    || (a == 2 && b == 0 && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
                        && prior.ax == 0x0e && checkpoint.next_instruction == 0x76e8
                        && checkpoint.next_target == prior.cx
                        && (prior.cx != 0x9d19 || checkpoint.map_navigation)));
            if (!valid) throw std::runtime_error("Rejected detached energy status selector phase");
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.map_planet_panel && checkpoint.map_planet_panel && checkpoint.map_navigation) {
            const auto from = prior.next_instruction, to = checkpoint.next_instruction;
            const bool planet_sound = prior.planet_decimal_field == 2 && checkpoint.planet_decimal_field == 2
                && ((from == 0x8506 && !prior.next_target && prior.ax == 0x44
                        && ((to == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                            || (to == 0x850c && !checkpoint.next_target && checkpoint.ax == 0x0105)))
                    || (from == 0x0129 && prior.next_target == 0x91 && prior.ax == 0x13
                        && to == 0xcf98 && checkpoint.next_target == 0x95 && checkpoint.ax == 0x0e)
                    || (from == 0xcf98 && prior.next_target == 0x95 && prior.ax == 0x0e
                        && to == 0x850c && !checkpoint.next_target)
                    || (from == 0x850c && !prior.next_target && to == 0x8514
                        && checkpoint.next_target == 0x0bdf && checkpoint.status_video_segment == 0xa000));
            if (planet_sound) { post_gx_sequence_ = checkpoint; return; }
            const bool cursor = (from == 0x8471 && prior.next_target == 0x0bd7
                    && to == 0x8474 && !checkpoint.next_target && checkpoint.ax == prior.ax)
                || (from == 0x8474 && !prior.next_target && to == 0x8477
                    && checkpoint.next_target == 0x068a && checkpoint.ax == 0xd0);
            if (cursor) { post_gx_sequence_ = checkpoint; return; }
            const unsigned a = prior.planet_text_phase, b = checkpoint.planet_text_phase;
            const unsigned label = prior.planet_label, glyph = prior.planet_glyph;
            const bool stream = to == 0x069f && checkpoint.next_target == 0x05f7;
            const bool same_stream = from == 0x069f && prior.next_target == 0x05f7;
            const bool start = a == 0 && b == 1 && from == 0x8477 && prior.next_target == 0x068a
                && prior.ax == 0xd0 && !label && !glyph && stream;
            const bool color = ((a == 1 && b == 2) || (a == 2 && b == 3))
                && !label && !glyph && !checkpoint.planet_label && !checkpoint.planet_glyph && same_stream && stream;
            const bool position = a == 3 && b == 4 && label < 5 && !glyph
                && checkpoint.planet_label == label && !checkpoint.planet_glyph && same_stream && stream;
            const bool character = a == 4 && b == 4 && label < 5 && glyph < 10
                && checkpoint.planet_label == label && checkpoint.planet_glyph == glyph + 1U
                && checkpoint.planet_drawn[label] == glyph + 1U && same_stream && stream;
            const bool line = a == 4 && glyph == 10 && label < 5 && checkpoint.planet_label == label + 1U
                && !checkpoint.planet_glyph && checkpoint.planet_drawn[label] == 11 && same_stream
                && ((label < 4 && b == 3 && stream)
                    || (label == 4 && b == 5 && to == 0x847a && !checkpoint.next_target));
            const bool numeric = a == 5 && b == 5 && label == 5 && !glyph && from == 0x847a
                && !prior.next_target && to == 0x8489 && checkpoint.next_target == 0x05f1;
            const bool first_number = a == 5 && b == 5 && label == 5 && !glyph
                && checkpoint.planet_label == 5 && !checkpoint.planet_glyph
                && ((from == 0x8489 && prior.next_target == 0x05f1
                        && to == 0x8497 && checkpoint.next_target == 0x070a && checkpoint.ax <= 9)
                    || (from == 0x8497 && prior.next_target == 0x070a && prior.ax <= 9
                        && to == 0x84a2 && checkpoint.next_target == 0x05f1 && checkpoint.ax == prior.ax)
                    || (from == 0x84a2 && prior.next_target == 0x05f1
                        && to == 0x84ab && checkpoint.next_target == 0x068a
                        && ((checkpoint.ax >= 0xe0 && checkpoint.ax <= 0xef) || checkpoint.ax == 0xf1)));
            bool decimal = false;
            if (a == 5 && b == 5 && label == 5 && !glyph && checkpoint.planet_label == 5
                && !checkpoint.planet_glyph && prior.planet_indexed_drawn == checkpoint.planet_indexed_drawn
                && prior.planet_indexed_background == checkpoint.planet_indexed_background
                && prior.planet_indexed_second_background == checkpoint.planet_indexed_second_background
                && prior.planet_life_index >= 0x70 && prior.planet_life_index <= 0x76
                && checkpoint.planet_life_index == prior.planet_life_index
                && prior.planet_indexed_drawn[1]
                    == millennium_dos_planet_life_text[prior.planet_life_index - 0x70U].size
                && (prior.planet_indexed_drawn[0] == 4 || prior.planet_indexed_drawn[0] == 18)) {
                const auto field = prior.planet_decimal_field, next_field = checkpoint.planet_decimal_field;
                if (from == 0x84c4 && !prior.next_target && prior.ax == prior.planet_life_index && field == 0 && next_field == 1
                    && to == 0x84d6 && checkpoint.next_target == 0x06e2
                    && checkpoint.ax <= 25500 && checkpoint.ax % 100U == 0
                    && checkpoint.helper_segment == checkpoint.game_segment && checkpoint.helper_offset == 0x7c18)
                    decimal = true;
                if (from == 0x84d9 && !prior.next_target && field == 1 && next_field == 2
                    && to == 0x84e6 && checkpoint.next_target == 0x06e2
                    && checkpoint.helper_segment == checkpoint.game_segment && checkpoint.helper_offset == 0x7c18)
                    decimal = true;
                const bool number = field == next_field && (field == 1 || field == 2)
                    && prior.helper_segment == prior.game_segment && prior.helper_offset == 0x7c18
                    && checkpoint.helper_segment == prior.helper_segment && checkpoint.helper_offset == prior.helper_offset
                    && checkpoint.ax == prior.ax;
                if (number) {
                    if ((from == (field == 1 ? 0x84d6 : 0x84e6) && prior.next_target == 0x06e2
                            && to == 0x06f3 && checkpoint.next_target == 0x0715)
                        || (from == 0x06f3 && prior.next_target == 0x0715 && to == 0x06fd
                            && checkpoint.next_target == 0x0715)
                        || (from == 0x06fd && prior.next_target == 0x0715 && to == 0x0707
                            && checkpoint.next_target == 0x0715)
                        || (from == 0x0707 && prior.next_target == 0x0715 && to == 0x0712
                            && checkpoint.next_target == 0x077e)
                        || (from == 0x0712 && prior.next_target == 0x077e
                            && to == (field == 1 ? 0x84d9 : 0x84e9) && !checkpoint.next_target))
                        decimal = true;
                }
                if (field == 2 && next_field == 2) {
                    if ((from == 0x84e9 && !prior.next_target && to == 0x8503
                            && checkpoint.next_target == 0x5ab3 && !checkpoint.ax)
                        || (from == 0x8503 && prior.next_target == 0x5ab3 && !prior.ax
                            && to == 0x5ab8 && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x44))
                        decimal = true;
                }
            }
            bool indexed = false;
            if (a == 5 && b == 5 && label == 5 && !glyph && checkpoint.planet_label == 5
                && !checkpoint.planet_glyph) {
                const bool iron = prior.ax == 0xeb;
                const bool human = prior.ax >= 0x70 && prior.ax <= 0x76
                    && prior.planet_life_index == prior.ax;
                const unsigned slot = iron ? 0U : 1U;
                const auto life = millennium_dos_planet_life_text[
                    human ? prior.planet_life_index - 0x70U : 0U];
                const unsigned size = iron ? 4U : life.size, begin = iron ? 0x0f3fU : life.offset;
                const auto& counts = prior.planet_indexed_drawn;
                const auto& backgrounds = prior.planet_indexed_background;
                const bool unchanged = checkpoint.planet_indexed_drawn == counts
                    && checkpoint.planet_indexed_background == backgrounds;
                const bool stream = from == 0x069f && prior.next_target == 0x05f7
                    && prior.helper_segment && checkpoint.helper_segment == prior.helper_segment
                    && checkpoint.ax == prior.ax && checkpoint.planet_life_index == prior.planet_life_index;
                if ((iron || human) && unchanged
                    && from == (iron ? 0x84ab : 0x84c1) && prior.next_target == 0x068a
                    && to == 0x069f && checkpoint.next_target == 0x05f7
                    && checkpoint.helper_segment && checkpoint.helper_offset == begin
                    && !counts[slot] && backgrounds[slot].empty()) indexed = true;
                if ((iron || human) && stream && prior.helper_offset == begin + counts[slot]
                    && counts[slot] < size && to == 0x069f && checkpoint.next_target == 0x05f7
                    && checkpoint.helper_offset == prior.helper_offset + 1U
                    && checkpoint.planet_indexed_drawn[slot] == counts[slot] + 1U
                    && checkpoint.planet_indexed_drawn[1U - slot] == counts[1U - slot]
                    && checkpoint.planet_indexed_background[1U - slot] == backgrounds[1U - slot]
                    && (counts[slot] ? checkpoint.planet_indexed_background[slot] == backgrounds[slot]
                        : checkpoint.planet_indexed_background[slot].size() == size * 16U * 8U))
                    indexed = true;
                if ((iron || human) && stream && unchanged && counts[slot] == size
                    && prior.helper_offset == begin + size && checkpoint.helper_offset == begin + size + 1U
                    && to == (iron ? 0x84ae : 0x84c4) && !checkpoint.next_target) indexed = true;
                if (unchanged && from == 0x84ae && !prior.next_target && prior.ax == 0xeb
                    && counts[0] == 4 && backgrounds[0].size() == 512 && !counts[1]
                    && backgrounds[1].empty() && to == 0x84c1 && checkpoint.next_target == 0x068a
                    && checkpoint.ax >= 0x70 && checkpoint.ax <= 0x76
                    && checkpoint.planet_life_index == checkpoint.ax
                    && checkpoint.helper_segment == checkpoint.game_segment
                    && checkpoint.helper_offset == 0x7c18) indexed = true;
                if (prior.ax == 0xf1 && checkpoint.ax == 0xf1) {
                    const bool second_unchanged = checkpoint.planet_indexed_second_background
                        == prior.planet_indexed_second_background;
                    if (from == 0x84ab && prior.next_target == 0x068a && to == 0x069f
                        && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment
                        && checkpoint.helper_offset == 0x0f70 && unchanged && second_unchanged
                        && !counts[0] && !counts[1] && backgrounds[0].empty()
                        && backgrounds[1].empty() && prior.planet_indexed_second_background.empty()) indexed = true;
                    if (from == 0x069f && prior.next_target == 0x05f7 && prior.helper_segment
                        && checkpoint.helper_segment == prior.helper_segment && !counts[1]
                        && backgrounds[1].empty()) {
                        const unsigned at = prior.helper_offset;
                        const bool control = (at == 0x0f70 && checkpoint.helper_offset == 0x0f72)
                            || ((at == 0x0f72 || at == 0x0f7e) && checkpoint.helper_offset == at + 3U);
                        const bool glyph_step = ((at >= 0x0f75 && at < 0x0f7e)
                                || (at >= 0x0f81 && at < 0x0f8a))
                            && checkpoint.helper_offset == at + 1U;
                        if (to == 0x069f && checkpoint.next_target == 0x05f7
                            && ((control && unchanged && second_unchanged)
                                || (glyph_step && checkpoint.planet_indexed_drawn[0] == counts[0] + 1U
                                    && checkpoint.planet_indexed_drawn[1] == 0
                                    && (at == 0x0f75 ? checkpoint.planet_indexed_background[0].size() == 1152
                                        : checkpoint.planet_indexed_background[0] == backgrounds[0])
                                    && (at == 0x0f81 ? checkpoint.planet_indexed_second_background.size() == 1152
                                        : second_unchanged)))) indexed = true;
                        if (at == 0x0f8a && to == 0x84ae && !checkpoint.next_target && unchanged
                            && second_unchanged && counts[0] == 18 && backgrounds[0].size() == 1152
                            && prior.planet_indexed_second_background.size() == 1152
                            && checkpoint.helper_offset == 0x0f8b) indexed = true;
                    }
                }
                if (prior.ax == 0xf1 && from == 0x84ae && !prior.next_target && unchanged
                    && checkpoint.planet_indexed_second_background == prior.planet_indexed_second_background
                    && counts[0] == 18 && backgrounds[0].size() == 1152
                    && prior.planet_indexed_second_background.size() == 1152
                    && to == 0x84c1 && checkpoint.next_target == 0x068a
                    && checkpoint.ax >= 0x70 && checkpoint.ax <= 0x76
                    && checkpoint.planet_life_index == checkpoint.ax
                    && checkpoint.helper_segment == checkpoint.game_segment
                    && checkpoint.helper_offset == 0x7c18) indexed = true;
            }
            if (start || color || position || character || line || numeric || first_number || indexed || decimal) {
                if ((character || line) && (!checkpoint.planet_drawn[label]
                    || (glyph == 0 && checkpoint.planet_background[label].size() != 176U * 8U)))
                    throw std::runtime_error("Rejected detached planet glyph presentation");
                post_gx_sequence_ = checkpoint; return;
            }
        }
        if (prior.map_energy_panel && prior.map_navigation && prior.energy_phase == 9
            && prior.energy_number_stage == 8 && prior.next_instruction == 0x8439
            && prior.next_target == 0x0bdf && !checkpoint.map_energy_panel
            && checkpoint.map_navigation && !checkpoint.energy_phase && !checkpoint.energy_number_stage
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
            && checkpoint.status_video_segment == 0xa000) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.map_energy_panel && checkpoint.map_energy_panel && checkpoint.map_navigation) {
            const auto phase = prior.energy_phase, next = checkpoint.energy_phase;
            if (phase == 9 && next == 9) {
                if (prior.energy_number_stage == 8 && checkpoint.energy_number_stage == 8) {
                    const auto from = prior.next_instruction, to = checkpoint.next_instruction;
                    const bool sound = (from == 0x842b && !prior.next_target
                            && ((to == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                                || (to == 0x8431 && !checkpoint.next_target && checkpoint.ax == 0x0104)))
                        || (from == 0x0129 && prior.next_target == 0x91
                            && to == 0xcf98 && checkpoint.next_target == 0x95 && checkpoint.ax == 0x0e)
                        || (from == 0xcf98 && prior.next_target == 0x95 && to == 0x8431 && !checkpoint.next_target)
                        || (from == 0x8431 && !prior.next_target && to == 0x8439 && checkpoint.next_target == 0x0bdf);
                    if (sound) { post_gx_sequence_ = checkpoint; return; }
                }
                const auto a = prior.energy_number_stage, b = checkpoint.energy_number_stage;
                const auto row = prior.energy_number_row, detail = prior.energy_number_detail;
                const auto glyph = prior.energy_number_glyph;
                const auto instruction = checkpoint.next_instruction, target = checkpoint.next_target;
                constexpr std::array<std::uint16_t, 5> calls{0x83c2, 0x83f0, 0x8400, 0x8412, 0x8422};
                const bool valid_number = (a == 0 && b == 1 && prior.next_instruction == 0x8382
                        && instruction == 0x839d && target == 0x05e9 && !checkpoint.energy_number_row)
                    || (a == 1 && b == 2 && row < 10 && checkpoint.energy_number_row == row
                        && instruction == 0x83a5 && target == 0x06f6 && !checkpoint.energy_number_glyph)
                    || (a == 2 && b == 2 && row < 10 && checkpoint.energy_number_row == row
                        && checkpoint.energy_number_glyph == glyph + 1U
                        && instruction == 0x83a5 && target == 0x06f6)
                    || (a == 2 && row < 10 && checkpoint.energy_number_row == row + 1U
                        && !checkpoint.energy_number_glyph
                        && ((row < 9 && b == 1 && instruction == 0x839d && target == 0x05e9)
                            || (row == 9 && b == 3 && instruction == 0x83b4 && !target)))
                    || (a == 3 && b == 4 && detail < calls.size()
                        && checkpoint.energy_number_detail == detail && instruction == calls[detail] && target == 0x05f1)
                    || (a == 4 && detail < calls.size() && checkpoint.energy_number_detail == detail
                        && !checkpoint.energy_number_glyph
                        && (((detail == 1 || detail == 3) && b == 6
                                && instruction == (detail == 1 ? 0x83f4 : 0x8416) && target == 0x06e2)
                            || ((detail == 0 || detail == 2 || detail == 4) && b == 7
                                && instruction == (detail == 0 ? 0x83e4 : detail == 2 ? 0x8406 : 0x8428)
                                && target == 0x068a)))
                    || (a == 7 && b == 5 && instruction == 0x069f && target == 0x05f7)
                    || (a == 5 && b == 5 && (detail == 0 || detail == 2 || detail == 4)
                        && checkpoint.energy_number_detail == detail && checkpoint.energy_number_glyph == glyph + 1U
                        && glyph + 1U < (detail == 0 ? 14U : 2U) && instruction == 0x069f && target == 0x05f7)
                    || (a == 5 && checkpoint.energy_number_detail == detail + 1U && !checkpoint.energy_number_glyph
                        && !target && ((detail == 0 && b == 3 && instruction == 0x83e7)
                            || (detail == 2 && b == 3 && instruction == 0x8409)
                            || (detail == 4 && b == 8 && instruction == 0x842b)))
                    || (a == 6 && b == 6 && (detail == 1 || detail == 3)
                        && checkpoint.energy_number_detail == detail && checkpoint.energy_number_glyph == glyph + 1U
                        && instruction == (detail == 1 ? 0x83f4 : 0x8416) && target == 0x06e2)
                    || (a == 6 && b == 3 && (detail == 1 || detail == 3)
                        && checkpoint.energy_number_detail == detail + 1U && !checkpoint.energy_number_glyph
                        && instruction == (detail == 1 ? 0x83f7 : 0x8419) && !target);
                if (valid_number) { post_gx_sequence_ = checkpoint; return; }
            }
            const bool valid = (!phase && prior.next_instruction == 0x836d && next == 1
                    && checkpoint.next_instruction == 0x069f && checkpoint.next_target == 0x05f7)
                || (phase == 1 && next == 1 && checkpoint.next_instruction == 0x069f
                    && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment == prior.helper_segment
                    && (checkpoint.helper_offset > prior.helper_offset
                        || (checkpoint.helper_offset == prior.helper_offset
                            && checkpoint.energy_repeat == prior.energy_repeat + 1U)))
                || (phase == 1 && next == 2 && checkpoint.next_instruction == 0x8373
                    && checkpoint.next_target == 0x068a)
                || (phase == 2 && next == 3 && checkpoint.next_instruction == 0x069f
                    && checkpoint.next_target == 0x05f7)
                || (phase == 3 && next == 3 && checkpoint.next_instruction == 0x069f
                    && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment == prior.helper_segment
                    && checkpoint.helper_offset > prior.helper_offset)
                || (phase == 3 && next == 4 && checkpoint.next_instruction == 0x8379
                    && checkpoint.next_target == 0x0bd7)
                || (phase == 4 && next == 5 && checkpoint.next_instruction == 0x837c
                    && checkpoint.next_target == 0x863c)
                || (phase == 5 && next == 6 && checkpoint.next_instruction == 0x837f
                    && checkpoint.next_target == 0x5af1)
                || (phase == 6 && next == 7 && checkpoint.next_instruction == 0x5b05
                    && checkpoint.next_target == 0x44a6 && checkpoint.ax == 0x89 && checkpoint.si == 0x5ae9);
            if (valid) { post_gx_sequence_ = checkpoint; return; }
        }
        if (prior.map_analysis_panel && checkpoint.map_analysis_panel && checkpoint.map_navigation) {
            const auto phase = prior.analysis_phase, next = checkpoint.analysis_phase;
            const bool valid = (!phase && prior.next_instruction == 0x7e56 && !prior.next_target
                    && next == 1 && checkpoint.next_instruction == 0x7e5c && checkpoint.next_target == 0x073c)
                || (!phase && prior.next_instruction == 0x7e56 && !prior.next_target
                    && next == 8 && checkpoint.analysis_research && !prior.analysis_research
                    && checkpoint.next_instruction == 0x7f5e && !checkpoint.next_target)
                || (phase == 1 && prior.next_instruction == 0x7e5c && next == 2
                    && checkpoint.next_instruction == 0x7e61 && checkpoint.next_target == 0x06cf)
                || (phase == 2 && prior.next_instruction == 0x7e61 && next == 3
                    && checkpoint.next_instruction == 0x7e66 && checkpoint.next_target == 0x06c3)
                || (phase == 3 && next == 4 && checkpoint.next_target == 0x068a
                    && checkpoint.next_instruction == (prior.analysis_short ? 0x7e97 : 0x7e7e))
                || ((phase == 4 || phase == 5) && next == phase && checkpoint.next_instruction == 0x069f
                    && checkpoint.next_target == 0x05f7)
                || (phase == 4 && prior.next_instruction == 0x069f && next == 5 && prior.analysis_short
                    && checkpoint.next_instruction == 0x7e9d && checkpoint.next_target == 0x068a)
                || (phase == 4 && prior.next_instruction == 0x069f && next == 8 && !prior.analysis_short
                    && checkpoint.next_instruction == 0x7f6a && !checkpoint.next_target)
                || (phase == 5 && prior.next_instruction == 0x069f && next == 6
                    && checkpoint.next_instruction == 0x0700 && !checkpoint.next_target)
                || (phase == 6 && next == 7 && checkpoint.next_instruction == 0x0700 && !checkpoint.next_target)
                || (phase == 7 && next == 8 && checkpoint.next_instruction == 0x7f6a && !checkpoint.next_target)
                || (phase == 8 && prior.next_instruction == 0x7f6a && next == 9
                    && checkpoint.next_instruction == 0x7f72 && checkpoint.next_target == 0x0bdf)
                || (phase == 8 && next == 8 && prior.analysis_research && checkpoint.analysis_research
                    && ((prior.next_instruction == 0x7f5e && !prior.next_target
                            && checkpoint.next_instruction == 0x5ac1 && checkpoint.next_target == 0x5b1f
                            && (checkpoint.ax == 0x4a || checkpoint.ax == 0x55 || checkpoint.ax == 0x57))
                        || (prior.next_instruction == 0x7f64 && !prior.next_target
                            && ((checkpoint.next_instruction == 0x7f6a && !checkpoint.next_target)
                                || (checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                                    && checkpoint.ax == 0x13)))
                        || (prior.next_instruction == 0x0129 && prior.next_target == 0x91
                            && checkpoint.next_instruction == 0xcf98 && checkpoint.next_target == 0x95
                            && checkpoint.ax == 0x0e)
                        || (prior.next_instruction == 0xcf98 && prior.next_target == 0x95
                            && checkpoint.next_instruction == 0x7f6a && !checkpoint.next_target)))
                || (phase == 9 && prior.next_instruction == 0x7f72 && next == 10
                    && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
                || (phase == 10 && prior.next_instruction == 0x76e9 && next == 11
                    && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf)
                || (phase == 11 && prior.next_instruction == 0x76ec && next == 12
                    && checkpoint.next_instruction == 0x76ef && !checkpoint.next_target);
            if (valid) { post_gx_sequence_ = checkpoint; return; }
        }
        if (prior.map_function_five && prior.map_navigation && checkpoint.map_navigation) {
            const auto phase = prior.f5_bulletin_wait_phase;
            const auto next_phase = checkpoint.f5_bulletin_wait_phase;
            const bool waiting = (prior.next_instruction == 0xbeae && !prior.next_target && phase == 0
                    && next_phase == 1 && checkpoint.next_instruction == 0x759c && checkpoint.next_target == 0x0b9d)
                || (prior.next_instruction == 0x759c && prior.next_target == 0x0b9d
                    && ((phase == 1 && (next_phase == 1 || next_phase == 2)
                            && checkpoint.next_instruction == 0x759c && checkpoint.next_target == 0x0b9d)
                        || (phase == 2 && next_phase == 2 && checkpoint.next_instruction == 0x759c
                            && checkpoint.next_target == 0x0b9d)
                        || (phase == 2 && next_phase == 3 && checkpoint.next_instruction == 0x759f
                            && checkpoint.next_target == 0x4bf7)))
                || (prior.next_instruction == 0x759f && prior.next_target == 0x4bf7 && phase == 3
                    && next_phase == 4 && checkpoint.next_instruction == 0x75a2 && checkpoint.next_target == 0x0b76)
                || (prior.next_instruction == 0x75a2 && prior.next_target == 0x0b76 && phase == 4
                    && ((next_phase == 4 && checkpoint.next_instruction == 0x75a2 && checkpoint.next_target == 0x0b76)
                        || (next_phase == 5 && checkpoint.next_instruction == 0x76e9
                            && checkpoint.next_target == 0x0b76 && !checkpoint.map_function_five)));
            if (waiting && checkpoint.map_function_five == (next_phase != 5)) {
                post_gx_sequence_ = checkpoint; return;
            }
        }
        if ((prior.map_function_five || prior.busy_bulletin_active)
            && checkpoint.map_function_five == prior.map_function_five
            && checkpoint.busy_bulletin_active == prior.busy_bulletin_active && prior.map_navigation
            && ((prior.next_instruction == 0xbe3c && !prior.next_target && prior.ax == 0x15f
                    && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f5_bulletin_prompt && checkpoint.helper_segment
                    && checkpoint.remaining == 1 && checkpoint.ax == 0x186)
                || (prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                    && prior.f5_bulletin_prompt && prior.remaining == 1 && !checkpoint.f5_bulletin_prompt
                    && checkpoint.next_instruction == 0xbeae && !checkpoint.next_target && !checkpoint.remaining))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool bulletin_row_start = (prior.next_instruction == 0xbe3c || prior.next_instruction == 0xbea0
                    || prior.next_instruction == 0xbea2)
                && ((checkpoint.f5_bulletin_prompt && checkpoint.ax == 0x186
                        && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                        && prior.bulletin_record_row == 7 && !prior.bulletin_record_phase)
                    || (checkpoint.bulletin_record_row == (prior.next_instruction == 0xbe3c
                            ? 0U : prior.bulletin_record_row + 1U)
                        && checkpoint.bulletin_record_row < 8
                        && ((checkpoint.bulletin_record_phase == 1 && checkpoint.next_instruction == 0x067b
                                && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment)
                            || (!checkpoint.bulletin_record_phase && checkpoint.next_instruction == 0xbea2
                                && !checkpoint.next_target)
                            || (!checkpoint.bulletin_record_phase && checkpoint.next_instruction == 0xbea0
                                && !checkpoint.next_target && !checkpoint.remaining
                                && !checkpoint.helper_segment && !checkpoint.stream_call_depth))));
        const bool bulletin_row_suffix = prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                    && prior.bulletin_record_phase == 1 && checkpoint.bulletin_record_phase == 2
                    && checkpoint.bulletin_record_row == prior.bulletin_record_row
                    && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.helper_segment == prior.helper_segment
                    && (checkpoint.ax == 0x150 || checkpoint.ax == 0x151);
        const bool bulletin_row_end = prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                    && prior.bulletin_record_phase == 2 && !checkpoint.bulletin_record_phase
                    && checkpoint.bulletin_record_row == prior.bulletin_record_row
                    && checkpoint.next_instruction == 0xbea0 && !checkpoint.next_target;
        const bool bulletin_wait_start = prior.next_instruction == 0xbeae && !prior.next_target
                    && checkpoint.next_instruction == 0x73f4 && checkpoint.next_target == 0x0b9d
                    && !checkpoint.busy_bulletin_wait_phase;
        if ((prior.busy_bulletin_active || prior.map_function_five)
            && checkpoint.busy_bulletin_active == prior.busy_bulletin_active
            && checkpoint.map_function_five == prior.map_function_five && prior.map_navigation
            && (bulletin_row_start || bulletin_row_suffix || bulletin_row_end || bulletin_wait_start)) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if ((prior.map_function_five || (prior.busy_bulletin_active && (prior.map_function_nine != prior.map_function_ten)))
            && checkpoint.map_function_five == prior.map_function_five
            && checkpoint.busy_bulletin_active == prior.busy_bulletin_active && prior.map_navigation
            && ((prior.next_instruction == 0xbe39 && prior.next_target == 0x0666 && prior.ax == 0x15f
                    && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f5_bulletin_heading && checkpoint.helper_segment && checkpoint.remaining == 1)
                || (prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                    && prior.f5_bulletin_heading && prior.remaining == 1 && !checkpoint.f5_bulletin_heading
                    && checkpoint.next_instruction == 0xbe3c && !checkpoint.next_target && !checkpoint.remaining))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if ((prior.map_function_five || (prior.busy_bulletin_active && (prior.map_function_nine != prior.map_function_ten)))
            && checkpoint.map_function_five == prior.map_function_five
            && checkpoint.busy_bulletin_active == prior.busy_bulletin_active && prior.map_navigation
            && prior.next_instruction == 0xbe31 && prior.next_target == 0x4d2c && prior.ax == 0x15
            && checkpoint.next_instruction == 0xbe39 && checkpoint.next_target == 0x0666
            && checkpoint.ax == 0x15f) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.map_function_five && checkpoint.map_function_five && prior.map_navigation
            && prior.next_instruction == 0xbe2b && prior.next_target == 0xbeaf
            && checkpoint.f5_inner_active && !prior.f5_inner_active
            && checkpoint.f5_inner_saved_segment && !(checkpoint.f5_inner_selector & 0x80U)
            && checkpoint.next_instruction == 0xbecd && checkpoint.next_target == 0x0682
            && checkpoint.ax == 0x160) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.f5_inner_active && checkpoint.f5_inner_active && prior.map_function_five
            && checkpoint.map_function_five && prior.map_navigation
            && prior.f5_inner_selector == checkpoint.f5_inner_selector
            && prior.f5_inner_saved_segment == checkpoint.f5_inner_saved_segment
            && prior.f5_inner_saved_offset == checkpoint.f5_inner_saved_offset
            && ((prior.next_instruction == 0xbecd && prior.next_target == 0x0682
                    && checkpoint.next_instruction == 0xbed3 && !checkpoint.next_target)
                || (prior.next_instruction == 0xbed3 && !prior.next_target
                    && checkpoint.next_instruction == 0xbee7 && checkpoint.next_target == 0x05e1
                    && checkpoint.helper_segment)
                || (prior.next_instruction == 0xbee7 && prior.next_target == 0x05e1
                    && checkpoint.next_instruction == 0xbeea && !checkpoint.next_target)
                || (prior.next_instruction == 0xbeea && !prior.next_target
                    && checkpoint.next_instruction == 0xbefa && !checkpoint.next_target
                    && checkpoint.helper_segment))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool f4_cancel =
            ((prior.map_function_five || (prior.busy_bulletin_active && (prior.map_function_nine != prior.map_function_ten)))
                && prior.next_instruction == 0xbe2b && prior.next_target == 0xbeaf
                && checkpoint.map_function_five == prior.map_function_five
                && checkpoint.map_function_nine == prior.map_function_nine
                && checkpoint.map_function_ten == prior.map_function_ten && ((checkpoint.next_instruction == 0xbe31
                        && checkpoint.next_target == 0x4d2c && checkpoint.ax == 0x15)
                    || (checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)))
            || (prior.map_function_five && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
                && prior.ax == 0x0e && checkpoint.map_function_five && checkpoint.next_instruction == 0xbe31
                && checkpoint.next_target == 0x4d2c && checkpoint.ax == 0x15)
            || (prior.next_instruction == 0x76e8 && prior.next_target == 0x7597 && prior.cx == 0x7597
                && !prior.map_navigation && checkpoint.map_navigation && checkpoint.next_instruction == 0xbe2b
                && checkpoint.next_target == 0x52f9 && (checkpoint.ax & 0xffU) == 2)
            || (prior.f4_cancel_phase == 12 && prior.next_instruction == 0xbaae && prior.next_target == 0xba5e
                && !checkpoint.f4_cancel_phase && checkpoint.map_function_four && checkpoint.map_navigation
                && checkpoint.next_instruction == 0xba61 && checkpoint.next_target == 0x4d2c && checkpoint.ax == 5)
            || ((prior.f4_cancel_phase == 8 || prior.f4_cancel_phase == 9)
                && prior.next_instruction == 0xbaa5 && prior.next_target == 0x0b9d
                && ((checkpoint.f4_cancel_phase == prior.f4_cancel_phase
                        && checkpoint.next_instruction == 0xbaa5 && checkpoint.next_target == 0x0b9d)
                    || (prior.f4_cancel_phase == 8 && checkpoint.f4_cancel_phase == 9
                        && checkpoint.next_instruction == 0xbaa5 && checkpoint.next_target == 0x0b9d)
                    || (prior.f4_cancel_phase == 9 && checkpoint.f4_cancel_phase == 10
                        && checkpoint.next_instruction == 0xbaa8 && checkpoint.next_target == 0x4bf7)))
            || (prior.f4_cancel_phase == 10 && prior.next_instruction == 0xbaa8 && prior.next_target == 0x4bf7
                && checkpoint.f4_cancel_phase == 11 && checkpoint.next_instruction == 0xbaab
                && checkpoint.next_target == 0x0b76)
            || (prior.f4_cancel_phase == 11 && prior.next_instruction == 0xbaab && prior.next_target == 0x0b76
                && ((checkpoint.f4_cancel_phase == 11 && checkpoint.next_instruction == 0xbaab
                        && checkpoint.next_target == 0x0b76)
                    || (checkpoint.f4_cancel_phase == 12 && checkpoint.next_instruction == 0xbaae
                        && checkpoint.next_target == 0xba5e)))
            || (prior.next_instruction == 0x9ea6 && prior.next_target == 0x0b76
                && checkpoint.next_instruction == 0x760f && checkpoint.next_target == 0xba77)
            || (prior.next_instruction == 0x760f && prior.next_target == 0xba77
                && !prior.f4_cancel_phase && checkpoint.f4_cancel_phase == 4
                && checkpoint.next_instruction == 0xba98 && checkpoint.next_target == 0x4d36)
            || (prior.f4_cancel_phase == 4 && prior.next_instruction == 0xba98 && prior.next_target == 0x4d36
                && checkpoint.f4_cancel_phase == 4 && checkpoint.next_instruction == 0x4d3a
                && checkpoint.next_target == 0x0bd7)
            || (prior.f4_cancel_phase == 4 && prior.next_instruction == 0x4d3a && prior.next_target == 0x0bd7
                && checkpoint.f4_cancel_phase == 5 && checkpoint.next_instruction == 0xba98
                && checkpoint.next_target == 0x4d36)
            || (prior.f4_cancel_phase == 5 && prior.next_instruction == 0xba98 && prior.next_target == 0x4d36
                && checkpoint.f4_cancel_phase == 6 && checkpoint.next_instruction == 0xbb18
                && checkpoint.next_target == 0x05f1)
            || (prior.f4_cancel_phase == 6 && prior.next_instruction == 0xbb18 && prior.next_target == 0x05f1
                && checkpoint.f4_cancel_phase == 7 && checkpoint.next_instruction == 0xbb1e
                && checkpoint.next_target == 0x073c && checkpoint.f4_text_call == 1)
            || (prior.f4_cancel_phase == 7 && checkpoint.f4_cancel_phase == 7
                && (((prior.next_instruction == 0xbb1e && prior.next_target == 0x073c)
                        || (prior.next_instruction == 0xbb2a && prior.next_target == 0x068a)
                        || (prior.next_instruction == 0xbb36 && prior.next_target == 0x073c))
                    && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7))
            || (prior.f4_cancel_phase == 7 && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                && ((checkpoint.f4_cancel_phase == 7 && checkpoint.next_instruction == 0x067b
                        && checkpoint.next_target == 0x05f7 && checkpoint.f4_text_call == prior.f4_text_call)
                    || (checkpoint.f4_cancel_phase == 7 && checkpoint.next_instruction == 0xbb2a
                        && checkpoint.next_target == 0x068a && prior.f4_text_call == 1 && checkpoint.f4_text_call == 2)
                    || (checkpoint.f4_cancel_phase == 7 && checkpoint.next_instruction == 0xbb36
                        && checkpoint.next_target == 0x073c && prior.f4_text_call == 2 && checkpoint.f4_text_call == 3)
                    || (checkpoint.f4_cancel_phase == 8 && checkpoint.next_instruction == 0xbaa5
                        && checkpoint.next_target == 0x0b9d && prior.f4_text_call == 3)))
            || (prior.next_instruction == 0x760f && prior.next_target == 0xba77
                && !prior.f4_cancel_phase && checkpoint.f4_cancel_phase == 1
                && checkpoint.next_instruction == 0x9ebf && checkpoint.next_target == 0x0bd7)
            || (prior.f4_cancel_phase == 1 && checkpoint.f4_cancel_phase == 1
                && ((prior.next_instruction == 0x9ebf && prior.next_target == 0x0bd7
                        && checkpoint.next_instruction == 0x9ec2 && checkpoint.next_target == 0x0b0c)
                    || (prior.next_instruction == 0x9ec2 && prior.next_target == 0x0b0c
                        && ((checkpoint.next_instruction == 0xbaba && checkpoint.next_target == 0x4bf7)
                            || (checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                                && !checkpoint.status_action_video && checkpoint.ax == 0x13)))))
            || (prior.f4_cancel_phase == 1 && prior.next_instruction == 0xcf98 && prior.next_target == 0x95
                && !prior.status_action_video && checkpoint.f4_cancel_phase == 1
                && !checkpoint.status_action_video && checkpoint.next_instruction == 0xbaba
                && checkpoint.next_target == 0x4bf7)
            || (prior.f4_cancel_phase == 1 && prior.next_instruction == 0xbaba && prior.next_target == 0x4bf7
                && checkpoint.f4_cancel_phase == 2 && checkpoint.next_instruction == 0xbac2
                && checkpoint.next_target == 0x09fa)
            || (prior.f4_cancel_phase == 2 && prior.next_instruction == 0xbac2 && prior.next_target == 0x09fa
                && ((checkpoint.f4_cancel_phase == 2 && checkpoint.next_instruction == 0xbac2
                        && checkpoint.next_target == 0x09fa)
                    || (checkpoint.f4_cancel_phase == 3 && checkpoint.f4_navigation_active
                        && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7)))
            || (prior.f4_cancel_phase == 3 && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
                && !checkpoint.f4_cancel_phase && !checkpoint.f4_navigation_active
                && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf);
        if (f4_cancel) { post_gx_sequence_ = checkpoint; return; }
        if (prior.next_instruction == 0x760f && prior.next_target == 0xba77
            && !prior.f4_navigation_active
            && ((checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                    && !checkpoint.f4_navigation_active)
                || (checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f4_navigation_active && checkpoint.helper_segment && checkpoint.remaining == 1
                    && checkpoint.f4_navigation_draw.target == 0x0666
                    && checkpoint.f4_navigation_draw.return_instruction == 0xa13b))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (prior.next_instruction == 0x067b && prior.next_target == 0x05f7 && prior.f4_navigation_active
            && ((checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.f4_navigation_active && checkpoint.helper_segment && checkpoint.remaining == 1
                    && prior.f4_navigation_draw.return_instruction == 0xa13b
                    && checkpoint.f4_navigation_draw.return_instruction == 0xa143)
                || (checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                    && !checkpoint.f4_navigation_active))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool f4_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x72f9
            && prior.cx == 0x72f9 && !prior.map_navigation && checkpoint.map_navigation
            && checkpoint.map_function_four && checkpoint.next_instruction == 0xba61
            && checkpoint.next_target == 0x4d2c && checkpoint.ax == 5;
        const bool f4_prefix = prior.map_function_four && checkpoint.map_function_four
            && prior.next_instruction == 0xba61 && prior.next_target == 0x4d2c
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.f4_draw.return_instruction == 0x9e30 && checkpoint.helper_offset == 0x7c12;
        const bool f4_draw = ((prior.map_function_four && checkpoint.map_function_four)
                || (prior.map_research_list && checkpoint.map_research_list)
                || (prior.cx == 0xb01b && checkpoint.cx == 0xb01b
                    && prior.map_navigation && checkpoint.map_navigation))
            && prior.next_instruction == 0x067b && prior.next_target == 0x05f7
            && !prior.stream_call_depth && !checkpoint.stream_call_depth
            && ((checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.helper_segment && checkpoint.remaining == 1
                    && (((prior.map_research_list || prior.cx == 0xb01b) && prior.f4_draw.return_instruction == 0x9e30
                            && checkpoint.f4_draw.return_instruction == 0x9e7b
                            && prior.f4_draw.index == 0 && checkpoint.f4_draw.index == 0)
                        || (prior.f4_draw.return_instruction == 0x9e30
                            && checkpoint.f4_draw.return_instruction == 0x9e3f)
                        || (prior.f4_draw.return_instruction == 0x9e3f
                            && checkpoint.f4_draw.return_instruction == 0x9e7b)
                        || (prior.f4_draw.return_instruction == 0x9e7b
                            && checkpoint.f4_draw.return_instruction == 0x9e7f
                            && checkpoint.f4_draw.index == prior.f4_draw.index)
                        || (prior.f4_draw.return_instruction == 0x9e7f
                            && checkpoint.f4_draw.return_instruction == 0x9e7b
                            && checkpoint.f4_draw.index == prior.f4_draw.index + 1U)))
                || (prior.f4_draw.return_instruction == 0x9e7f
                    && prior.f4_draw.index == (prior.cx == 0xb01b ? 38 : prior.map_research_list ? 4 : 37)
                    && checkpoint.next_instruction == 0x9ea6 && checkpoint.next_target == 0x0b76
                    && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::wait));
        const bool research_wait = prior.cx == 0xb01b && checkpoint.cx == 0xb01b
            && prior.map_navigation && checkpoint.map_navigation && prior.next_instruction == 0x067b
            && prior.next_target == 0x05f7 && prior.f4_draw.return_instruction == 0x9e30
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.f4_draw.return_instruction == 0x9e3f
            || (prior.cx == 0xb01b && checkpoint.cx == 0xb01b
            && prior.map_navigation && checkpoint.map_navigation && prior.next_instruction == 0x9ea6
            && prior.next_target == 0x0b76
            && ((checkpoint.next_instruction == 0x9ea6 && checkpoint.next_target == 0x0b76)
                || (checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
                || (checkpoint.next_instruction == 0x75f3 && !checkpoint.next_target
                    && checkpoint.f4_draw.call == MillenniumDosF4DrawCall::complete
                    && checkpoint.f4_draw.index == 39)));
        const bool f4_wait = (prior.map_function_four || prior.map_research_list) && prior.next_instruction == 0x9ea6
            && prior.next_target == 0x0b76
            && ((checkpoint.map_function_four && checkpoint.next_instruction == 0x9ea6
                    && checkpoint.next_target == 0x0b76)
                || (!checkpoint.map_function_four && checkpoint.next_instruction == 0x76e9
                    && checkpoint.next_target == 0x0b76));
        if (f4_entry || f4_prefix || f4_draw || f4_wait || research_wait) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool f9_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x7339
            && prior.cx == 0x7339 && !prior.map_navigation && checkpoint.map_navigation
            && checkpoint.map_function_nine && ((checkpoint.next_instruction == 0x0129
                    && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                || (checkpoint.next_instruction == 0x7346 && !checkpoint.next_target));
        const bool f9_step = prior.map_function_nine && checkpoint.map_function_nine
            && checkpoint.map_navigation
            && ((prior.next_instruction == 0x0129 && prior.next_target == 0x91
                    && checkpoint.next_instruction == 0xd0fe && checkpoint.next_target == 0xcfd4)
                || (prior.next_instruction == 0xd0fe && prior.next_target == 0xcfd4
                    && checkpoint.next_instruction == 0x7346 && !checkpoint.next_target)
                || (prior.next_instruction == 0x7346
                    && ((checkpoint.next_instruction == 0x7948 && !checkpoint.next_target && checkpoint.ax < 9)
                        || (checkpoint.next_instruction == 0x7a67 && !checkpoint.next_target
                            && checkpoint.ax == 0x89)
                        || (checkpoint.next_instruction == 0x737e && checkpoint.next_target == 0x4124)))
                || (prior.next_instruction == 0x7a9c && prior.map_high_navigation
                    && checkpoint.next_instruction == 0x7362 && !checkpoint.next_target
                    && !checkpoint.map_high_navigation)
                || (prior.next_instruction == 0x7362
                    && ((checkpoint.next_instruction == 0x7948 && !checkpoint.next_target && checkpoint.ax < 9)
                        || (checkpoint.next_instruction == 0x737e && checkpoint.next_target == 0x4124)))
                || (prior.next_instruction == 0x799a && !prior.status_sprite_restore_phase
                    && checkpoint.next_instruction == 0x737e
                    && checkpoint.next_target == 0x4124)
                || (prior.next_instruction == 0x737e && prior.next_target == 0x4124
                    && checkpoint.next_instruction == 0x73cc && checkpoint.next_target == 0x7bcb)
                || (prior.next_instruction == 0x73cc && prior.next_target == 0x7bcb
                    && checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0)
                || (prior.next_instruction == 0x73cf && prior.next_target == 0xa2a0
                    && checkpoint.next_instruction == 0xa2e7 && checkpoint.next_target == 0xbcf4
                    && checkpoint.ax == 4)
                || (prior.next_instruction == 0xa2e7 && prior.next_target == 0xbcf4
                    && checkpoint.next_instruction == 0xa2e7 && !checkpoint.next_target && checkpoint.ax == 4)
                || (prior.next_instruction == 0xa2e7 && !prior.next_target && prior.ax == 4
                    && checkpoint.next_instruction == 0xad2a && checkpoint.next_target == 0xabe6)
                || (prior.next_instruction == 0xad2a && prior.next_target == 0xabe6
                    && checkpoint.next_instruction == 0xad2a && !checkpoint.next_target)
                || (prior.next_instruction == 0xad2a && !prior.next_target
                    && checkpoint.next_instruction == 0xa319 && !checkpoint.next_target)
                || (prior.next_instruction == 0x73cf && prior.next_target == 0xa2a0
                    && checkpoint.next_instruction == 0x73d2 && !checkpoint.next_target));
        const bool f9_release = prior.map_function_nine && prior.next_instruction == 0x73d2
            && checkpoint.map_navigation && !checkpoint.map_function_nine
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        const bool f9_wait = prior.map_function_nine && prior.next_instruction == 0x73d2
            && checkpoint.map_function_nine && checkpoint.map_navigation
            && ((checkpoint.next_instruction == 0x73cc && checkpoint.next_target == 0x7bcb)
                || (checkpoint.next_instruction == 0x73d2 && !checkpoint.next_target));
        const bool f10_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x7384
            && prior.cx == 0x7384 && checkpoint.map_navigation
            && checkpoint.map_function_ten && ((checkpoint.next_instruction == 0x0129
                    && checkpoint.next_target == 0x91 && checkpoint.ax == 0x13)
                || (checkpoint.next_instruction == 0x7391 && !checkpoint.next_target));
        const bool f10_step = prior.map_function_ten && checkpoint.map_function_ten
            && checkpoint.map_navigation
            && ((prior.next_instruction == 0x0129 && prior.next_target == 0x91
                    && checkpoint.next_instruction == 0xd0fe && checkpoint.next_target == 0xcfd4)
                || (prior.next_instruction == 0xd0fe && prior.next_target == 0xcfd4
                    && checkpoint.next_instruction == 0x7391 && !checkpoint.next_target)
                || (prior.next_instruction == 0x7391 && checkpoint.next_instruction == 0x7948
                    && !checkpoint.next_target && checkpoint.ax == 1)
                || (prior.next_instruction == 0x7391 && checkpoint.next_instruction == 0x7948
                    && !checkpoint.next_target && checkpoint.ax < 9)
                || (prior.next_instruction == 0x7391 && checkpoint.next_instruction == 0x73c9
                    && checkpoint.next_target == 0x4140)
                || (prior.next_instruction == 0x799a && !prior.status_sprite_restore_phase
                    && checkpoint.next_instruction == 0x73c9
                    && checkpoint.next_target == 0x4140)
                || (prior.next_instruction == 0x73c9 && prior.next_target == 0x4140
                    && checkpoint.next_instruction == 0x73cc && checkpoint.next_target == 0x7bcb)
                || (prior.next_instruction == 0x73cc && prior.next_target == 0x7bcb
                    && checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0)
                || (prior.next_instruction == 0x73cf && prior.next_target == 0xa2a0
                    && checkpoint.next_instruction == 0xa2e7 && checkpoint.next_target == 0xbcf4
                    && checkpoint.ax == 4)
                || (prior.next_instruction == 0xa2e7 && prior.next_target == 0xbcf4
                    && checkpoint.next_instruction == 0xa2e7 && !checkpoint.next_target && checkpoint.ax == 4)
                || (prior.next_instruction == 0xa2e7 && !prior.next_target && prior.ax == 4
                    && checkpoint.next_instruction == 0xad2a && checkpoint.next_target == 0xabe6)
                || (prior.next_instruction == 0xad2a && prior.next_target == 0xabe6
                    && checkpoint.next_instruction == 0xad2a && !checkpoint.next_target)
                || (prior.next_instruction == 0xad2a && !prior.next_target
                    && checkpoint.next_instruction == 0xa319 && !checkpoint.next_target)
                || (prior.next_instruction == 0x73cf && prior.next_target == 0xa2a0
                    && checkpoint.next_instruction == 0x73d2 && !checkpoint.next_target));
        const bool f10_release = prior.map_function_ten && prior.next_instruction == 0x73d2
            && checkpoint.map_navigation && !checkpoint.map_function_ten
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        const bool f10_wait = prior.map_function_ten && prior.next_instruction == 0x73d2
            && checkpoint.map_function_ten && checkpoint.map_navigation
            && ((checkpoint.next_instruction == 0x73cc && checkpoint.next_target == 0x7bcb)
                || (checkpoint.next_instruction == 0x73d2 && !checkpoint.next_target));
        const bool busy_bulletin = prior.map_navigation && checkpoint.map_navigation
            && (prior.map_function_nine != prior.map_function_ten)
            && prior.map_function_nine == checkpoint.map_function_nine
            && prior.map_function_ten == checkpoint.map_function_ten
            && ((prior.next_instruction == 0x73d2 && !prior.next_target
                    && checkpoint.next_instruction == 0x73f1 && checkpoint.next_target == 0xbe28
                    && checkpoint.busy_bulletin_wait_phase == 0)
                || (prior.next_instruction == 0x73f1 && prior.next_target == 0xbe28
                    && checkpoint.busy_bulletin_active
                    && checkpoint.next_instruction == 0xbe2b && checkpoint.next_target == 0x52f9)
                || (prior.next_instruction == 0x73f4 && prior.next_target == 0x0b9d
                    && ((checkpoint.next_instruction == 0x73f4 && checkpoint.next_target == 0x0b9d
                            && checkpoint.busy_bulletin_wait_phase <= 2)
                        || (checkpoint.next_instruction == 0x73fe && checkpoint.next_target == 0x0ae3
                            && checkpoint.busy_bulletin_wait_phase == 3)))
                || (prior.next_instruction == 0x73fe && prior.next_target == 0x0ae3
                    && checkpoint.next_instruction == 0x7401 && checkpoint.next_target == 0x4bf7));
        const bool busy_bulletin_return = prior.map_navigation && checkpoint.map_navigation
            && (prior.map_function_nine != prior.map_function_ten)
            && prior.next_instruction == 0x7401 && prior.next_target == 0x4bf7
            && !checkpoint.map_function_nine && !checkpoint.map_function_ten
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
            && checkpoint.busy_bulletin_wait_phase == 0;
        const bool calendar_pending = prior.map_navigation
            && (prior.map_function_nine != prior.map_function_ten)
            && prior.next_instruction == 0x73cc && prior.next_target == 0x7bcb
            && checkpoint.map_navigation && checkpoint.status_update_dispatch
            && !checkpoint.status_update_selector_one && checkpoint.next_instruction == 0x7be2
            && !checkpoint.next_target;
        if (f9_entry || f9_step || f9_release || f9_wait || f10_entry || f10_step || f10_release
            || f10_wait || busy_bulletin || busy_bulletin_return || calendar_pending) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        const bool f8_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x7306
            && prior.cx == 0x7306 && !prior.map_navigation && checkpoint.map_navigation
            && checkpoint.map_function_eight && checkpoint.next_instruction == 0x7a67
            && !checkpoint.next_target && checkpoint.ax == 0x89;
        const bool f8_return = prior.map_function_eight && prior.map_high_navigation
            && prior.next_instruction == 0x7a99 && prior.next_target == 0x5b1f
            && checkpoint.map_navigation && checkpoint.map_function_eight && !checkpoint.map_high_navigation
            && checkpoint.next_instruction == 0x7312 && checkpoint.next_target == 0x09fa;
        const bool f8_release = prior.map_function_eight && prior.next_instruction == 0x7312
            && prior.next_target == 0x09fa && checkpoint.map_navigation && !checkpoint.map_function_eight
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        const bool f8_wait = prior.map_function_eight && prior.next_instruction == 0x7312
            && prior.next_target == 0x09fa && checkpoint.map_function_eight
            && checkpoint.map_navigation && checkpoint.next_instruction == 0x7312
            && checkpoint.next_target == 0x09fa;
        if (f8_entry || f8_return || f8_release || f8_wait) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && post_gx_sequence_->map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && ((post_gx_sequence_->next_instruction == 0x792a && post_gx_sequence_->next_target == 0x4e80
                && checkpoint.next_instruction == 0x793a && checkpoint.next_target == 0x3ecd
                && checkpoint.remaining == post_gx_sequence_->remaining && checkpoint.si)
            || (post_gx_sequence_->next_instruction == 0x793a && post_gx_sequence_->next_target == 0x3ecd
                && post_gx_sequence_->remaining && checkpoint.remaining + 1U == post_gx_sequence_->remaining
                && ((checkpoint.next_instruction == 0x7985 && !checkpoint.next_target && !checkpoint.remaining)
                    || (checkpoint.next_instruction == 0x792a && checkpoint.next_target == 0x4e80 && checkpoint.remaining)
                    || (checkpoint.next_instruction == 0x7943 && checkpoint.next_target == 0x5b1f && checkpoint.remaining)))
            || (post_gx_sequence_->next_instruction == 0x76ec && post_gx_sequence_->next_target == 0x0bdf
                && checkpoint.next_instruction == 0x76ef && !checkpoint.next_target && checkpoint.map_navigation)
            || (post_gx_sequence_->map_planet_panel && post_gx_sequence_->planet_decimal_field == 2
                && post_gx_sequence_->next_instruction == 0x8514 && post_gx_sequence_->next_target == 0x0bdf
                && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
                && checkpoint.map_navigation && checkpoint.map_planet_panel)
            || (post_gx_sequence_->map_resource_panel && post_gx_sequence_->resource_phase == 4
                && post_gx_sequence_->next_instruction == 0x8230 && post_gx_sequence_->next_target == 0x0bdf
                && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76
                && checkpoint.map_navigation && checkpoint.map_resource_panel)
            || (post_gx_sequence_->next_instruction == 0x76ef && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                && !checkpoint.map_navigation))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed && checkpoint.map_navigation) {
        const auto& prior = *post_gx_sequence_;
        const bool base_probe_click = prior.cx == 0x8cf9
            && ((prior.next_instruction == 0x76e8 && prior.next_target == 0x8cf9
                    && ((checkpoint.next_instruction == 0x8d18 && checkpoint.next_target == 0x0b76)
                        || (checkpoint.next_instruction == 0x8d4f && !checkpoint.next_target)))
                || (prior.next_instruction == 0x8d18 && prior.next_target == 0x0b76
                    && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76));
        const bool base_probe_detail = prior.cx == 0x8cf9
            && ((prior.next_instruction == 0x8d4f && !prior.next_target
                    && checkpoint.next_instruction == 0x8d55 && checkpoint.next_target == 0x5b1f
                    && checkpoint.ax == 0x10 && !checkpoint.remaining)
                || (prior.next_instruction == 0x8d67 && prior.next_target == 0x5a7b
                    && ((checkpoint.next_instruction == 0x5b04 && !checkpoint.next_target
                            && checkpoint.ax == 0x7bU + prior.ax && checkpoint.si == 0x58feU + 4U * prior.ax)
                        || (!prior.ax && checkpoint.next_instruction == 0x8d6a && checkpoint.next_target == 0x9462))));
        const bool base_empty_slot = prior.map_navigation && prior.cx == 0x8528
            && prior.next_instruction == 0x8562 && prior.next_target == 0x068a && prior.ax >= 0xa8 && prior.ax <= 0xaf
            && (prior.ax == 0xa8 || prior.remaining == 0xb0U - prior.ax)
            && checkpoint.next_instruction == 0x85a5 && !checkpoint.next_target
            && checkpoint.ax == 0xb9 && checkpoint.dx == prior.ax + 1U
            && checkpoint.remaining == 0xb0U - prior.ax;
        const bool base_slot_loop = prior.cx == 0x8528 && prior.next_instruction == 0x85a5
            && !prior.next_target && prior.ax == 0xb9 && prior.remaining >= 1 && prior.remaining <= 8
            && prior.dx == 0xb1U - prior.remaining && checkpoint.remaining + 1U == prior.remaining
            && (checkpoint.remaining
                ? (checkpoint.next_instruction == 0x8562 && checkpoint.next_target == 0x068a
                    && checkpoint.ax == prior.dx)
                : (checkpoint.next_instruction == 0x85ab && checkpoint.next_target == 0x0bd7
                    && checkpoint.ax == 0xb9));
        const bool base_release = prior.cx == 0x8528
            && ((prior.next_instruction == 0x85ab && prior.next_target == 0x0bd7
                    && !prior.remaining && checkpoint.next_instruction == 0x85c9 && checkpoint.next_target == 0x0b76)
                || (prior.next_instruction == 0x85c9 && prior.next_target == 0x0b76
                    && checkpoint.next_instruction == 0x85d1 && checkpoint.next_target == 0x0bdf)
                || (prior.next_instruction == 0x85d1 && prior.next_target == 0x0bdf
                    && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76));
        const bool base_view_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x8528
            && prior.cx == 0x8528 && !prior.map_navigation && checkpoint.map_navigation
            && checkpoint.next_instruction == 0x852e && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x0f && !checkpoint.remaining;
        const bool base_status_animation = prior.map_navigation && prior.cx == 0x85d4
            && prior.next_instruction == 0x8603 && !prior.next_target && prior.ax <= 1
            && !prior.remaining && !prior.stream_call_depth && checkpoint.cx == prior.cx
            && checkpoint.next_target == 0x5b1f && !checkpoint.remaining && !checkpoint.stream_call_depth
            && ((checkpoint.next_instruction == 0xa1cb && checkpoint.ax == 0x8b)
                || (prior.ax == 1 && checkpoint.next_instruction == 0xa1bf && checkpoint.ax == 0x6c));
        const bool base_status_fields = prior.map_navigation && prior.cx == 0x85d4
            && prior.next_instruction == 0xa265 && !prior.next_target && prior.ax == 0xc8
            && !prior.remaining && !prior.stream_call_depth && checkpoint.cx == prior.cx
            && checkpoint.next_instruction == 0x8603 && !checkpoint.next_target && checkpoint.ax <= 1
            && !checkpoint.remaining && !checkpoint.stream_call_depth;
        const bool base_status_heading = prior.map_navigation && prior.cx == 0x85d4
            && prior.next_instruction == 0x85f9 && !prior.next_target && prior.ax == 0x72
            && !prior.remaining && !prior.stream_call_depth && checkpoint.cx == prior.cx
            && checkpoint.next_instruction == 0xa265 && !checkpoint.next_target && checkpoint.ax == 0xc8
            && !checkpoint.remaining && !checkpoint.stream_call_depth;
        const bool base_status_position = prior.map_navigation && prior.cx == 0x85d4
            && prior.next_instruction == 0x85e8 && !prior.next_target && prior.ax == 0x72
            && !prior.remaining && !prior.stream_call_depth && checkpoint.cx == prior.cx
            && checkpoint.next_instruction == 0x85f9 && !checkpoint.next_target
            && checkpoint.ax == prior.ax && !checkpoint.remaining && !checkpoint.stream_call_depth;
        const bool base_status_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x85d4
            && prior.cx == 0x85d4 && !prior.map_navigation && checkpoint.map_navigation
            && checkpoint.next_instruction == 0x85da && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x72 && !checkpoint.remaining;
        const bool research_panel_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x7fb0
            && prior.cx == 0x7fb0 && (!prior.map_navigation || prior.map_research_panel)
            && checkpoint.map_research_panel
            && checkpoint.next_instruction == 0x7fb6 && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x6e && checkpoint.remaining == 1;
        const bool analysis_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x7e42
            && prior.cx == 0x7e42 && !prior.map_navigation && checkpoint.map_analysis_panel
            && checkpoint.next_instruction == 0x7e53 && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x0e;
        const bool research_list_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x9dcb
            && prior.cx == 0x9dcb && !prior.map_navigation && checkpoint.map_research_list
            && checkpoint.next_instruction == 0x4cb6 && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x68 && checkpoint.remaining == 1;
        const bool energy_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x834e
            && prior.cx == 0x834e && !prior.map_navigation && checkpoint.map_energy_panel
            && checkpoint.next_instruction == 0x8366 && checkpoint.next_target == 0x5b1f
            && checkpoint.ax == 0x0b;
        const bool planet_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x843c
            && prior.cx == 0x843c && !prior.map_navigation && !prior.map_planet_panel
            && checkpoint.map_planet_panel && !checkpoint.map_energy_panel && !checkpoint.map_analysis_panel
            && checkpoint.next_instruction == 0x843f && checkpoint.next_target == 0x5b1f
            && checkpoint.cx == 0x843c && checkpoint.ax == 0x0c;
        const bool resource_entry = prior.next_instruction == 0x76e8 && prior.next_target == 0x8180
            && prior.cx == 0x8180 && !prior.map_navigation && !prior.map_resource_panel
            && checkpoint.map_resource_panel && !checkpoint.resource_phase
            && checkpoint.cx == 0x8180 && checkpoint.ax == 0x0d
            && checkpoint.next_instruction == 0x819c && checkpoint.next_target == 0x5b1f;
        const bool energy_transition = prior.map_energy_panel && prior.next_instruction == 0x836a
            && prior.next_target == 0x82b7 && checkpoint.map_energy_panel
            && checkpoint.next_instruction == 0x836d && checkpoint.next_target == 0x068a
            && checkpoint.ax == 0xd1;
        const bool entered = prior.next_instruction == 0x76e8 && prior.next_target == 0x79fa
            && prior.cx == 0x79fa && checkpoint.next_instruction == 0x79fa && !checkpoint.next_target;
        const bool selected = prior.map_navigation && prior.next_instruction == 0x79fa
            && ((checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
                || ((checkpoint.next_instruction == 0x7948 || checkpoint.next_instruction == 0x7a67
                        || checkpoint.next_instruction == 0x7728)
                    && !checkpoint.next_target));
        const bool dispatched = prior.map_navigation && prior.next_instruction == 0x7948
            && ((checkpoint.next_instruction == 0x7943 && checkpoint.next_target == 0x5b1f && checkpoint.remaining)
                || (checkpoint.next_instruction == 0x792a && checkpoint.next_target == 0x4e80 && checkpoint.remaining)
                || ((checkpoint.next_instruction == 0x7985 || checkpoint.next_instruction == 0x799a)
                    && !checkpoint.next_target && !checkpoint.remaining));
        const bool released = prior.map_navigation && prior.next_instruction == 0x76e9
            && checkpoint.next_instruction == 0x76ec && checkpoint.next_target == 0x0bdf;
        const bool returned = prior.map_navigation && prior.next_instruction == 0x799a
            && !prior.status_sprite_restore_phase
            && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76;
        const bool panel_return = prior.map_navigation && prior.next_instruction == 0x7789
            && !prior.next_target && checkpoint.next_instruction == 0x76e9
            && checkpoint.next_target == 0x0b76;
        const bool high_entry = prior.next_instruction == 0x7a67 && !prior.next_target
            && !prior.map_high_navigation && checkpoint.map_high_navigation
            && checkpoint.next_instruction == 0x7948 && !checkpoint.next_target && checkpoint.ax == 9;
        const bool high_return = prior.map_high_navigation && checkpoint.map_high_navigation
            && !prior.status_sprite_restore_phase
            && ((prior.next_instruction == 0x799a && checkpoint.next_instruction == 0x7a89
                    && !checkpoint.next_target)
                || (prior.next_instruction == 0x7a89 && !prior.next_target
                    && ((checkpoint.next_instruction == 0x7a99 && checkpoint.next_target == 0x5b1f)
                        || (checkpoint.next_instruction == 0x7a9c && !checkpoint.next_target))));
        if (base_probe_click || base_probe_detail || base_empty_slot || base_slot_loop || base_release || base_view_entry || base_status_entry || base_status_position || base_status_heading || base_status_fields || base_status_animation || research_panel_entry || research_list_entry || analysis_entry || energy_entry || planet_entry || resource_entry || energy_transition || entered || selected || dispatched || released || returned || panel_return || high_entry || high_return) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        const auto& prior = *post_gx_sequence_;
        if (prior.next_instruction == 0x067b && prior.next_target == 0x05f7
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.si == prior.si && checkpoint.ax == prior.ax && checkpoint.remaining == prior.remaining) {
            auto frames = prior.stream_return_frames;
            bool valid = false;
            if (prior.stream_call_depth < frames.size()
                && checkpoint.stream_call_depth == prior.stream_call_depth + 1U) {
                frames[prior.stream_call_depth] = (static_cast<std::uint32_t>(prior.helper_segment) << 16U)
                    | static_cast<std::uint16_t>(prior.helper_offset + 3U);
                valid = true;
            } else if (prior.stream_call_depth && prior.stream_call_depth <= frames.size()
                && checkpoint.stream_call_depth + 1U == prior.stream_call_depth) {
                const auto frame = frames[prior.stream_call_depth - 1U];
                valid = checkpoint.helper_segment == static_cast<std::uint16_t>(frame >> 16U)
                    && checkpoint.helper_offset == static_cast<std::uint16_t>(frame);
                frames[prior.stream_call_depth - 1U] = 0;
            }
            if (valid && frames == checkpoint.stream_return_frames && checkpoint.helper_segment) {
                post_gx_sequence_ = checkpoint;
                return;
            }
        }
        const auto phase = prior.status_sprite_restore_phase;
        const bool start_pass = (phase == 1 && prior.next_instruction == 0x6bca)
            || (phase == 2 && prior.next_instruction == 0x6bde);
        const bool pass_finished = checkpoint.status_sprite_restore_phase == phase + 1U
            && ((phase == 1 && checkpoint.next_instruction == 0x6bde && !checkpoint.next_target)
                || (phase == 2 && checkpoint.next_instruction == 0x6be7 && checkpoint.next_target == 0x5bf5));
        const bool copied = prior.next_instruction == 0x09fd
            && ((post_gx_ega_copy_ && post_gx_ega_copy_->next_instruction == 0x09fd)
                || (post_gx_mcga_copy_ && post_gx_mcga_copy_->return_ip == 0x6b12));
        if ((phase == 1 || phase == 2) && checkpoint.si == prior.si
            && ((start_pass && pass_finished) || (copied && prior.remaining == 1 && pass_finished)
                || (start_pass && checkpoint.status_sprite_restore_phase == phase
                    && checkpoint.next_instruction == 0x6b0f && checkpoint.next_target == 0x0124
                    && checkpoint.remaining))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (phase == 3 && checkpoint.status_sprite_restore_phase == 3
            && ((prior.next_instruction == 0x6be7 && prior.next_target == 0x5bf5
                    && (checkpoint.next_instruction == 0x799a || checkpoint.next_instruction == 0x5cb5)
                    && !checkpoint.next_target && checkpoint.helper_offset == 0x5b95)
                || (prior.next_instruction == 0x799a && checkpoint.next_instruction == 0x6bea
                    && checkpoint.next_target == 0x0eea))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (phase == 3 && prior.next_instruction == 0x6bea
            && prior.status_update_selector_one && checkpoint.status_sprite_restore_phase == 4
            && checkpoint.next_instruction == 0x7b75 && checkpoint.next_target == 0x6bc2) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (phase == 3 && prior.next_instruction == 0x6bea && prior.next_target == 0x0eea
            && prior.status_update_dispatch && !prior.status_update_selector_one
            && checkpoint.status_update_dispatch && !checkpoint.status_update_selector_one
            && checkpoint.si == prior.status_sprite_restore_si && !checkpoint.status_sprite_restore_si
            && checkpoint.status_sprite_restore_phase == 4
            && checkpoint.next_instruction == 0x7b8c && checkpoint.next_target == 0x86c7) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (phase == 3 && prior.next_instruction == 0x6bea
            && !checkpoint.status_sprite_restore_phase
            && ((checkpoint.next_instruction == 0x7be2 && !checkpoint.next_target && prior.status_update_dispatch)
                || (checkpoint.next_instruction == 0xd3c6 && checkpoint.next_target == 0x11a4
                    && !prior.status_update_dispatch && checkpoint.ax == 0xffff))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared
        && post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.eon_owned && !checkpoint.original_execution_observed
        && ((post_gx_sequence_->next_instruction == 0x76e8 && post_gx_sequence_->next_target == 0x7f75
                && checkpoint.next_instruction == 0x7f85 && checkpoint.next_target == 0xd0c9
                && checkpoint.cx == 0x7f75 && !checkpoint.ax)
            || (post_gx_sequence_->next_instruction == 0x7f85 && post_gx_sequence_->next_target == 0xd0c9
                && ((checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                            && checkpoint.ax == 0x13 && (checkpoint.status_action_video
                                || (checkpoint.map_navigation && (checkpoint.cx == 0xb886 || checkpoint.cx == 0xb88a))))
                    || (checkpoint.next_instruction == 0x7f85 && checkpoint.next_target == 0x0bd7)))
            || (post_gx_sequence_->next_instruction == 0xcf98 && post_gx_sequence_->ax == 0x10
                && post_gx_sequence_->status_action_video && post_gx_sequence_->cx == 0x7f75
                && checkpoint.next_instruction == 0x7f85 && checkpoint.next_target == 0x0bd7
                && checkpoint.ax == 0 && !checkpoint.status_action_video)
            || (post_gx_sequence_->status_update_dispatch
                && post_gx_sequence_->status_animation_stage == MillenniumDosStatusAnimationStage::table_timer_returned
                && post_gx_sequence_->next_instruction == 0x7bf9 && !post_gx_sequence_->next_target
                && checkpoint.status_animation_stage == MillenniumDosStatusAnimationStage::none
                && !checkpoint.status_animation_saved_increment && !checkpoint.status_update_dispatch
                && checkpoint.status_callsite == MillenniumDosStatusCallsite::none
                && ((post_gx_sequence_->status_callsite == MillenniumDosStatusCallsite::main_loop
                        && checkpoint.next_instruction == 0xd3db && checkpoint.next_target == 0x0f05)
                    || (post_gx_sequence_->status_callsite == MillenniumDosStatusCallsite::map_loop
                        && checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0)))
            || (post_gx_sequence_->status_update_dispatch
                && ((post_gx_sequence_->next_instruction == 0xa367 && !post_gx_sequence_->next_target
                        && post_gx_sequence_->status_callsite != MillenniumDosStatusCallsite::none
                        && checkpoint.status_callsite == MillenniumDosStatusCallsite::none
                        && !checkpoint.status_update_dispatch && !checkpoint.status_update_selector_one
                        && ((post_gx_sequence_->status_callsite == MillenniumDosStatusCallsite::main_loop
                                && checkpoint.next_instruction == 0xd3db && checkpoint.next_target == 0x0f05)
                            || (post_gx_sequence_->status_callsite == MillenniumDosStatusCallsite::map_loop
                                && checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0)))
                    || (post_gx_sequence_->next_instruction == 0xa3b7 && !post_gx_sequence_->next_target
                        && checkpoint.next_instruction == 0xa352 && checkpoint.next_target == 0x0bd7
                        && checkpoint.status_update_dispatch
                        && checkpoint.status_callsite == post_gx_sequence_->status_callsite)
                    || (post_gx_sequence_->next_instruction == 0xa3b6 && !post_gx_sequence_->next_target
                        && checkpoint.next_instruction == 0xa367 && !checkpoint.next_target
                        && checkpoint.status_update_dispatch
                        && checkpoint.status_callsite == post_gx_sequence_->status_callsite)
                    || (post_gx_sequence_->next_instruction == 0xa386 && !post_gx_sequence_->next_target
                        && checkpoint.status_update_dispatch
                        && checkpoint.status_callsite == post_gx_sequence_->status_callsite
                        && ((checkpoint.next_instruction == 0xa367 && !checkpoint.next_target)
                            || (checkpoint.next_instruction == 0xa3b7 && !checkpoint.next_target)
                            || (checkpoint.next_instruction == 0xa3b6 && checkpoint.next_target == 0x0666)))
                    || (post_gx_sequence_->next_instruction == 0xa380 && !post_gx_sequence_->next_target
                        && checkpoint.next_instruction == 0xa386 && !checkpoint.next_target
                        && checkpoint.status_update_dispatch)
                    || (post_gx_sequence_->next_instruction == 0xa37a && !post_gx_sequence_->next_target
                        && post_gx_sequence_->si == 0xa368 && checkpoint.next_instruction == 0xa380
                        && !checkpoint.next_target && checkpoint.status_update_dispatch)
                    || (post_gx_sequence_->next_instruction == 0xa352 && post_gx_sequence_->next_target == 0x0bd7
                        && checkpoint.next_instruction == 0xa355 && checkpoint.next_target == 0x0b0c)
                    || (post_gx_sequence_->next_instruction == 0xa355 && post_gx_sequence_->next_target == 0x0b0c
                        && checkpoint.next_instruction == 0xa358 && checkpoint.next_target == 0xacfe)
                    || (post_gx_sequence_->next_instruction == 0xa358 && post_gx_sequence_->next_target == 0xacfe
                        && checkpoint.next_instruction == 0xa35b && checkpoint.next_target == 0xa248)
                    || (post_gx_sequence_->next_instruction == 0xa344 && post_gx_sequence_->next_target == 0xa553
                        && checkpoint.next_instruction == 0xa352 && checkpoint.next_target == 0x0bd7)))
            || (post_gx_sequence_->next_instruction == 0x7f85 && post_gx_sequence_->next_target == 0x0bd7
                && checkpoint.next_instruction == 0x7f88 && checkpoint.next_target == 0x0b0c)
            || (post_gx_sequence_->next_instruction == 0x7f88 && post_gx_sequence_->next_target == 0x0b0c
                && checkpoint.next_instruction == 0x7f8b && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x7f8b && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                && checkpoint.status_panel_init_phase == 4 && checkpoint.helper_segment && checkpoint.ax == 0x2f)
            || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->status_panel_init_phase == 4
                && checkpoint.next_instruction == 0x7728 && !checkpoint.next_target
                && !checkpoint.status_panel_init_phase && !checkpoint.remaining)
            || (post_gx_sequence_->next_instruction == 0x7728 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x774d && checkpoint.next_target == 0x5b1f
                && (checkpoint.ax == 1 || checkpoint.ax == 0x6d))
            || (post_gx_sequence_->next_instruction == 0x7750 && post_gx_sequence_->next_target == 0x7d60
                && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                && checkpoint.status_panel_init_phase == 1 && checkpoint.ax == 0xa0 && checkpoint.helper_segment)
            || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->status_panel_init_phase == 1
                && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                && checkpoint.status_panel_init_phase == 2 && checkpoint.helper_segment)
            || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->status_panel_init_phase == 2
                && checkpoint.next_instruction == 0x7d86 && !checkpoint.next_target
                && !checkpoint.status_panel_init_phase)
            || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->status_panel_init_phase == 3
                && checkpoint.next_instruction == 0x777f && checkpoint.next_target == 0x0b0c
                && !checkpoint.status_panel_init_phase)
            || (post_gx_sequence_->next_instruction == 0x7d86 && !post_gx_sequence_->next_target
                && ((checkpoint.next_instruction == 0x7da8 && checkpoint.next_target == 0x5ac4
                        && checkpoint.status_panel_init_level <= 2)
                    || (checkpoint.next_instruction == 0x7753 && !checkpoint.next_target)))
            || (post_gx_sequence_->next_instruction == 0x7dab && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7dca && checkpoint.next_target == 0x5ac4
                && checkpoint.ax == 2 && checkpoint.status_panel_init_level <= 2)
            || (post_gx_sequence_->next_instruction == 0x7dcd && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7df1 && checkpoint.next_target == 0x5ac4
                && checkpoint.ax == 3 && checkpoint.status_panel_init_level <= 2)
            || (post_gx_sequence_->next_instruction == 0x7df4 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7e07 && checkpoint.next_target == 0x5ac4
                && checkpoint.ax == 1 && checkpoint.status_panel_init_level <= 2)
            || (post_gx_sequence_->next_instruction == 0x7e0a && !post_gx_sequence_->next_target
                && ((checkpoint.next_instruction == 0x7753 && !checkpoint.next_target)
                    || (checkpoint.next_instruction == 0x7e29 && checkpoint.next_target == 0x5ac4
                        && checkpoint.ax == 4 && checkpoint.status_panel_init_level <= 2)))
            || (post_gx_sequence_->next_instruction == 0x7e2c && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7e3e && checkpoint.next_target == 0x5ac4
                && checkpoint.ax == 5 && checkpoint.status_panel_init_level <= 2)
            || (post_gx_sequence_->next_instruction == 0x7e41 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7753 && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x7753 && !post_gx_sequence_->next_target
                && ((checkpoint.next_instruction == 0x777f && checkpoint.next_target == 0x0b0c)
                    || (checkpoint.next_instruction == 0x7771 && checkpoint.next_target == 0x4d36
                        && checkpoint.ax == 0x1f)))
            || (post_gx_sequence_->next_instruction == 0x7771 && post_gx_sequence_->next_target == 0x4d36
                && checkpoint.next_instruction == 0x4e17 && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x4e17 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x7774 && !checkpoint.next_target)
            || (post_gx_sequence_->next_instruction == 0x7774 && !post_gx_sequence_->next_target
                && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                && checkpoint.status_panel_init_phase == 3 && checkpoint.ax == 0x15c)
            || (post_gx_sequence_->next_instruction == 0x777f && post_gx_sequence_->next_target == 0x0b0c
                && checkpoint.next_instruction == 0x7782 && checkpoint.next_target == 0x09fa)
            || (post_gx_sequence_->next_instruction == 0x7782 && post_gx_sequence_->next_target == 0x09fa
                && ((checkpoint.next_instruction == 0x7782 && checkpoint.next_target == 0x09fa)
                    || (checkpoint.next_instruction == 0x7789 && !checkpoint.next_target)))
            || (post_gx_sequence_->next_instruction == 0x7789 && !post_gx_sequence_->next_target
                && ((post_gx_sequence_->map_navigation
                        && checkpoint.next_instruction == 0x76e9 && checkpoint.next_target == 0x0b76)
                    || (!post_gx_sequence_->map_navigation
                        && checkpoint.next_instruction == 0x6fa2 && checkpoint.next_target == 0x09fa)))
            || (post_gx_sequence_->next_instruction == 0x6fa2 && post_gx_sequence_->next_target == 0x09fa
                && ((checkpoint.next_instruction == 0x6fa2 && checkpoint.next_target == 0x09fa)
                    || (checkpoint.next_instruction == 0x6fa9 && !checkpoint.next_target)))
            || (post_gx_sequence_->next_instruction == 0x6fa9 && !post_gx_sequence_->next_target
                && post_gx_sequence_->status_action_return && !checkpoint.next_target
                && ((checkpoint.next_instruction == 0x76ef && checkpoint.status_action_return)
                    || (checkpoint.next_instruction == 0x6fa9 && checkpoint.status_action_return)))
            || (post_gx_sequence_->next_instruction == 0x76ef && !post_gx_sequence_->next_target
                && post_gx_sequence_->status_action_return && checkpoint.next_instruction == 0xd3d8
                && checkpoint.next_target == 0x7bcb && !checkpoint.status_action_return))) {
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_resource_panel && post_gx_sequence_->map_navigation
        && !post_gx_sequence_->resource_phase
        && ((post_gx_sequence_->next_instruction == 0x819c && post_gx_sequence_->ax == 0x0d)
            || (post_gx_sequence_->next_instruction == 0x81a7 && post_gx_sequence_->ax == 0x70))
        && post_gx_sequence_->next_target == 0x5b1f && post_gx_ega_return_
        && post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
        && !post_gx_final_video_return_->driver_boundary
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_resource_panel && checkpoint.map_navigation
        && ((post_gx_sequence_->next_instruction == 0x819c && checkpoint.next_instruction == 0x81a7
                && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x70 && !checkpoint.resource_phase)
            || (checkpoint.next_instruction == 0x81b4 && checkpoint.next_target == 0x7c2c
                && checkpoint.resource_phase == 1 && !checkpoint.resource_row && !checkpoint.resource_stage))) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_planet_panel && post_gx_sequence_->map_navigation
        && post_gx_sequence_->planet_decimal_field == 2 && post_gx_sequence_->next_instruction == 0x5ab8
        && post_gx_sequence_->next_target == 0x5b1f && post_gx_sequence_->ax == 0x44
        && post_gx_ega_return_ && post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
        && !post_gx_final_video_return_->driver_boundary
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_planet_panel && checkpoint.map_navigation
        && checkpoint.next_instruction == 0x8506 && !checkpoint.next_target && checkpoint.ax == 0x44) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_planet_panel && post_gx_sequence_->map_navigation
        && post_gx_sequence_->next_instruction == 0x843f && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_ega_return_ && post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
        && !post_gx_final_video_return_->driver_boundary
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_planet_panel && checkpoint.map_navigation
        && checkpoint.next_instruction == 0x8471 && checkpoint.next_target == 0x0bd7) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_energy_panel
        && post_gx_sequence_->next_instruction == 0x8366 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_ega_return_ && post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 3
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
        && !post_gx_final_video_return_->driver_boundary
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_energy_panel
        && checkpoint.next_instruction == 0x836a && checkpoint.next_target == 0x82b7) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_analysis_panel && post_gx_sequence_->map_navigation
        && post_gx_sequence_->next_instruction == 0x7e53 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_changed_dispatch_ && post_gx_changed_dispatch_->prior_ax == 1
        && post_gx_mcga_workspace_ && post_gx_mcga_workspace_->next_address == 0xd52b
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x100
        && !post_gx_final_video_return_->driver_boundary && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_analysis_panel && checkpoint.map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.next_instruction == 0x7e56 && !checkpoint.next_target && checkpoint.ax == 1) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_sequence_ && post_gx_sequence_->map_analysis_panel
        && post_gx_sequence_->next_instruction == 0x7e53 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_ega_return_ && post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
        && post_gx_final_video_return_ && post_gx_final_video_return_->returned_ax == 0x34
        && !post_gx_final_video_return_->driver_boundary
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
        && !checkpoint.original_execution_observed && checkpoint.map_analysis_panel
        && checkpoint.next_instruction == 0x7e56 && !checkpoint.next_target) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_final_video_return_ && post_gx_changed_dispatch_ && post_gx_ega_return_
        && post_gx_sequence_ && (post_gx_sequence_->map_function_ten || post_gx_sequence_->map_function_nine)
        && post_gx_sequence_->next_instruction == 0x7943 && post_gx_sequence_->next_target == 0x5b1f
        && post_gx_changed_dispatch_->prior_ax == 1 && post_gx_ega_return_->value_changed
        && post_gx_ega_return_->ax == 1 && (post_gx_final_video_return_->returned_ax == 0x34
            || (post_gx_final_video_return_->returned_ax == 0x100 && post_gx_mcga_workspace_
                && post_gx_mcga_workspace_->next_address == 0xd52b))
        && !post_gx_final_video_return_->driver_boundary && checkpoint.eon_owned
        && !checkpoint.original_execution_observed
        && checkpoint.map_function_ten == post_gx_sequence_->map_function_ten
        && checkpoint.map_function_nine == post_gx_sequence_->map_function_nine && checkpoint.map_navigation
        && checkpoint.generation == post_gx_sequence_->generation
        && checkpoint.game_segment == post_gx_sequence_->game_segment
        && checkpoint.generation == post_gx_final_video_return_->generation
        && checkpoint.game_segment == post_gx_final_video_return_->game_segment
        && checkpoint.remaining + 1U == post_gx_sequence_->remaining
        && ((checkpoint.remaining && checkpoint.si == post_gx_sequence_->si + 1U
                && ((checkpoint.next_instruction == 0x7943 && checkpoint.next_target == 0x5b1f)
                    || (checkpoint.next_instruction == 0x792a && checkpoint.next_target == 0x4e80)))
            || (!checkpoint.remaining && checkpoint.si == post_gx_sequence_->si
                && checkpoint.next_instruction == 0x7985 && !checkpoint.next_target))) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_final_video_returned
        && post_gx_final_video_return_ && post_gx_changed_dispatch_
        && post_gx_changed_dispatch_->prior_ax == 3 && post_gx_sequence_
        && post_gx_sequence_->next_instruction == 0x774d
        && checkpoint.generation == post_gx_final_video_return_->generation
        && checkpoint.game_segment == post_gx_final_video_return_->game_segment
        && checkpoint.next_instruction == 0x7750 && checkpoint.next_target == 0x7d60
        && checkpoint.ax == 0x40 && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_drawing_prefix_executed
        && post_gx_table_prefix_ && post_gx_table_prefix_->status_animation_phase
        && checkpoint.generation == post_gx_table_prefix_->generation
        && checkpoint.game_segment == post_gx_table_prefix_->game_segment
        && ((post_gx_table_prefix_->status_animation_phase == 1
                && ((checkpoint.next_instruction == 0x61a9 && !checkpoint.next_target
                        && !checkpoint.status_update_selector_one)
                    || (checkpoint.next_instruction == 0x7b75 && checkpoint.next_target == 0x6bc2
                        && checkpoint.status_update_selector_one && checkpoint.status_update_dispatch)))
            || (post_gx_table_prefix_->status_animation_phase == 2
                && checkpoint.next_instruction == 0x7b82 && checkpoint.next_target == 0x6bc2))
        && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared) {
        if (post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed
            && checkpoint.status_update_dispatch && !checkpoint.status_update_selector_one
            && checkpoint.next_instruction == 0xa37a && !checkpoint.next_target && checkpoint.si == 0xa368
            && ((post_gx_sequence_->next_instruction == 0xd3d8 && post_gx_sequence_->next_target == 0x7bcb)
                || (post_gx_sequence_->next_instruction == 0x73cc && post_gx_sequence_->next_target == 0x7bcb
                    && post_gx_sequence_->map_function_nine != post_gx_sequence_->map_function_ten)
                || (post_gx_sequence_->next_instruction == 0x7be2 && post_gx_sequence_->status_update_dispatch)
                || (post_gx_sequence_->next_instruction == 0x7bf6 && post_gx_sequence_->status_update_dispatch))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed
            && checkpoint.status_update_dispatch && checkpoint.next_instruction == 0xa344
            && checkpoint.next_target == 0xa553
            && ((post_gx_sequence_->next_instruction == 0xd3d8 && post_gx_sequence_->next_target == 0x7bcb)
                || (post_gx_sequence_->next_instruction == 0x73cc && post_gx_sequence_->next_target == 0x7bcb
                    && post_gx_sequence_->map_function_nine != post_gx_sequence_->map_function_ten)
                || (post_gx_sequence_->next_instruction == 0x7be2 && post_gx_sequence_->status_update_dispatch))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed
            && ((post_gx_sequence_->next_instruction == 0x7b82 && post_gx_sequence_->next_target == 0x6bc2
                    && ((checkpoint.next_instruction == 0x6bca && !checkpoint.next_target)
                        || (checkpoint.next_instruction == 0xd3c6 && checkpoint.next_target == 0x11a4
                            && checkpoint.ax == 0xffff && !post_gx_sequence_->status_update_dispatch)
                        || (post_gx_sequence_->status_update_dispatch && checkpoint.next_instruction == 0x7be2
                            && !checkpoint.next_target && checkpoint.status_update_dispatch)))
                || (post_gx_sequence_->next_instruction == 0x7b75 && post_gx_sequence_->next_target == 0x6bc2
                    && post_gx_sequence_->status_update_selector_one && checkpoint.next_instruction == 0x7be2
                    && !checkpoint.next_target && checkpoint.status_update_selector_one)
                || (post_gx_sequence_->next_instruction == 0xd3c6 && post_gx_sequence_->next_target == 0x11a4
                    && checkpoint.next_instruction == 0x11b7 && checkpoint.next_target == 0x0666
                    && checkpoint.status_input_stream && checkpoint.remaining == 1
                    && (checkpoint.ax == 0x018e || checkpoint.ax == 0x018f))
                || (post_gx_sequence_->next_instruction == 0x11b7 && post_gx_sequence_->status_input_stream
                    && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
                    && checkpoint.helper_segment && checkpoint.status_input_stream
                    && checkpoint.remaining == 1 && checkpoint.ax == post_gx_sequence_->ax)
                || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->status_input_stream
                    && ((post_gx_sequence_->console_toggle_stream && checkpoint.next_instruction == 0xd3d2
                            && checkpoint.next_target == 0x0ebb && !checkpoint.console_toggle_stream)
                        || (!post_gx_sequence_->console_toggle_stream && checkpoint.next_instruction == 0xd3c9
                            && checkpoint.next_target == 0x0b0c))
                    && !checkpoint.remaining && !checkpoint.status_input_stream)
                || (post_gx_sequence_->next_instruction == 0xd3c9 && post_gx_sequence_->next_target == 0x0b0c
                    && checkpoint.next_instruction == 0xd3cc && checkpoint.next_target == 0x0ea4)
                || (post_gx_sequence_->next_instruction == 0xd3cc && post_gx_sequence_->next_target == 0x0ea4
                    && checkpoint.next_instruction == 0xd3cf && checkpoint.next_target == 0x0b5b)
                || (post_gx_sequence_->next_instruction == 0xd3cf && post_gx_sequence_->next_target == 0x0b5b
                    && checkpoint.next_instruction == 0xd3d5 && checkpoint.next_target == 0x7601)
                || (post_gx_sequence_->next_instruction == 0xd3d5 && post_gx_sequence_->next_target == 0x7601
                    && checkpoint.next_instruction == 0x760f && (checkpoint.next_target == checkpoint.ax
                        || (checkpoint.next_target == 0x7610 && checkpoint.ax == 0xafdd
                            && checkpoint.map_navigation && checkpoint.target_order_map_alias)))
                || (post_gx_sequence_->next_instruction == 0x760f && post_gx_sequence_->next_target == 0x7610
                    && ((checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb)
                        || (checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                            && checkpoint.ax == 0x13 && checkpoint.map_navigation
                            && (checkpoint.cx == 0xb886 || checkpoint.cx == 0xb88a))
                        || (checkpoint.next_instruction == 0x769d && checkpoint.next_target == 0x0666
                            && checkpoint.map_hover_phase == 1)
                        || (checkpoint.next_instruction == 0x76dc && checkpoint.next_target == 0x0bd7
                            && checkpoint.cx
                            && ((checkpoint.cx != 0x7511 && checkpoint.cx != 0x7519)
                                || checkpoint.map_navigation))))
                || (post_gx_sequence_->next_instruction == 0x76dc && post_gx_sequence_->next_target == 0x0bd7
                    && checkpoint.next_instruction == 0x76e5 && checkpoint.next_target == 0xd104)
                || (post_gx_sequence_->next_instruction == 0x76e5 && post_gx_sequence_->next_target == 0xd104
                    && ((checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x0091
                            && checkpoint.ax == 0x13)
                        || (checkpoint.next_instruction == 0x76e8 && checkpoint.next_target == post_gx_sequence_->cx
                            && (checkpoint.ax == 1 || (checkpoint.ax == 0x0104 && post_gx_sequence_->cx == 0x834e)
                                || (checkpoint.ax == 0x0106 && post_gx_sequence_->cx == 0x9d19
                                    && checkpoint.map_navigation)
                                || (checkpoint.ax == 0x0106 && (post_gx_sequence_->cx == 0x7f75
                                    || post_gx_sequence_->cx == 0x7fb0))))))
                || (post_gx_sequence_->next_instruction == 0x0129 && post_gx_sequence_->next_target == 0x91
                    && post_gx_sequence_->ax == 0x13 && checkpoint.next_instruction == 0xcf98
                    && checkpoint.next_target == 0x95
                    && checkpoint.ax == (post_gx_sequence_->status_action_video ? 0x10 : 0x0e))
                || (post_gx_sequence_->next_instruction == 0xcf98 && post_gx_sequence_->next_target == 0x95
                    && checkpoint.ax == 0 && ((post_gx_sequence_->ax == 0x0e
                        && checkpoint.next_instruction == 0x76e8 && checkpoint.next_target == post_gx_sequence_->cx)
                    || (post_gx_sequence_->ax == 0x10 && post_gx_sequence_->status_action_video
                        && checkpoint.next_instruction == 0x6f9f && checkpoint.next_target == 0x771d)
                    || (post_gx_sequence_->ax == 0x0e && post_gx_sequence_->cx == 0x6f9a
                        && checkpoint.next_instruction == 0x6f9f && checkpoint.next_target == 0x771d)))
                || (post_gx_sequence_->next_instruction == 0x76e8 && post_gx_sequence_->next_target == 0x6f9a
                    && checkpoint.next_instruction == 0x76e5 && checkpoint.next_target == 0xd104
                    && checkpoint.status_action_return)
                || (post_gx_sequence_->next_instruction == 0x76e8 && post_gx_sequence_->next_target == 0x6f9a
                    && checkpoint.next_instruction == 0x0129 && checkpoint.next_target == 0x91
                    && checkpoint.ax == 0x13 && checkpoint.status_action_video)
                || (post_gx_sequence_->next_instruction == 0x6f9f && post_gx_sequence_->next_target == 0x771d
                    && checkpoint.next_instruction == 0x774d && checkpoint.next_target == 0x5b1f
                    && checkpoint.ax == 1)
            || (((post_gx_sequence_->next_instruction == 0xd3d8 && post_gx_sequence_->next_target == 0x7bcb)
                        || (post_gx_sequence_->next_instruction == 0x73cc
                            && post_gx_sequence_->next_target == 0x7bcb
                            && post_gx_sequence_->map_navigation
                            && (post_gx_sequence_->map_function_nine != post_gx_sequence_->map_function_ten))
                        || (post_gx_sequence_->next_instruction == 0x7be2 && post_gx_sequence_->status_update_dispatch))
                    && ((checkpoint.next_instruction == 0xd3db && checkpoint.next_target == 0x0f05
                            && !checkpoint.status_update_dispatch)
                        || (post_gx_sequence_->next_instruction == 0x7be2
                            && post_gx_sequence_->map_navigation
                            && (post_gx_sequence_->map_function_nine != post_gx_sequence_->map_function_ten)
                            && checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0
                            && !checkpoint.status_update_dispatch)
                        || ((post_gx_sequence_->next_instruction == 0xd3d8
                                || post_gx_sequence_->next_instruction == 0x73cc)
                            && checkpoint.next_instruction == 0x7be2 && !checkpoint.next_target
                            && checkpoint.status_update_dispatch && !checkpoint.status_update_selector_one)
                        || ((post_gx_sequence_->next_instruction == 0xd3d8
                                || post_gx_sequence_->next_instruction == 0x73cc)
                            && checkpoint.next_instruction == 0x7be1
                            && (checkpoint.next_target == 0x7b7f || checkpoint.next_target == 0x7b72
                                || checkpoint.next_target == 0x7b86)
                            && checkpoint.status_update_dispatch
                            && checkpoint.status_update_selector_one == (checkpoint.next_target == 0x7b72))))
                || (post_gx_sequence_->next_instruction == 0xd3db && post_gx_sequence_->next_target == 0x0f05
                    && ((checkpoint.next_instruction == 0xd3d2 && checkpoint.next_target == 0x0ebb)
                        || (checkpoint.next_instruction == 0xd3c6 && checkpoint.next_target == 0x11a4
                            && checkpoint.console_toggle_stream)
                        || (checkpoint.next_instruction == 0xd40c && checkpoint.next_target == 0x76f0)))
                || (post_gx_sequence_->next_instruction == 0xd40c && post_gx_sequence_->next_target == 0x76f0
                    && checkpoint.next_instruction == 0xd3d2 && checkpoint.next_target == 0x0ebb)
                || ((post_gx_sequence_->next_instruction == 0x769d || post_gx_sequence_->next_instruction == 0x76c9)
                    && post_gx_sequence_->map_hover_phase && checkpoint.next_instruction == 0x067b
                    && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment
                    && checkpoint.map_hover_phase == post_gx_sequence_->map_hover_phase)
                || (post_gx_sequence_->next_instruction == 0x067b && post_gx_sequence_->map_hover_phase
                    && ((checkpoint.next_instruction == 0x76c9 && checkpoint.next_target == 0x0666
                            && checkpoint.map_hover_phase == 2)
                        || (checkpoint.next_instruction == 0xd3d8 && checkpoint.next_target == 0x7bcb
                            && !checkpoint.map_hover_phase)))
                || (post_gx_sequence_->next_instruction == 0xd3d2 && post_gx_sequence_->next_target == 0x0ebb
                    && ((checkpoint.next_instruction == 0xd3d5 && checkpoint.next_target == 0x7601)
                        || (checkpoint.next_instruction == 0x0ecd && checkpoint.next_target == 0x0124)))
                || (post_gx_sequence_->next_instruction == 0x0ecd && post_gx_sequence_->next_target == 0x0124
                    && checkpoint.next_instruction == 0xd3d2 && checkpoint.next_target == 0x0ebb))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x7be2
            && !post_gx_sequence_->next_target && post_gx_sequence_->status_update_dispatch
            && !post_gx_sequence_->calendar_display_active && checkpoint.calendar_display_active
            && checkpoint.status_update_dispatch && checkpoint.next_instruction == 0x4f3b
            && checkpoint.next_target == 0x52f9 && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x4f3b
            && post_gx_sequence_->next_target == 0x52f9 && post_gx_sequence_->calendar_display_active
            && checkpoint.calendar_display_active && checkpoint.status_update_dispatch
            && checkpoint.next_instruction == 0x531d && !checkpoint.next_target
            && checkpoint.status_video_segment && checkpoint.status_pixel_shift < 4
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x7bf6
            && post_gx_sequence_->next_target == 0xa337 && post_gx_sequence_->status_update_dispatch
            && !post_gx_sequence_->calendar_display_active && !checkpoint.calendar_display_active
            && !checkpoint.status_update_dispatch && !checkpoint.status_update_selector_one
            && ((post_gx_sequence_->map_function_ten || post_gx_sequence_->map_function_nine)
                ? (checkpoint.next_instruction == 0x73cf && checkpoint.next_target == 0xa2a0)
                : (checkpoint.next_instruction == 0xd3db && checkpoint.next_target == 0x0f05))
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x531d
            && !post_gx_sequence_->next_target && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && (post_gx_sequence_->calendar_display_active
                ? (checkpoint.calendar_display_active && checkpoint.status_update_dispatch
                    && checkpoint.next_instruction == 0x4f3b && !checkpoint.next_target)
                : (post_gx_sequence_->map_function_five || post_gx_sequence_->busy_bulletin_active)
                ? checkpoint.next_instruction == 0xbe2b && checkpoint.next_target == 0xbeaf
                : checkpoint.next_instruction == 0xd3b1 && checkpoint.next_target == 0x7b7f)
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x4f3b
            && !post_gx_sequence_->next_target && post_gx_sequence_->calendar_display_active
            && !checkpoint.calendar_display_active && checkpoint.status_update_dispatch
            && checkpoint.next_instruction == 0x7bf6 && checkpoint.next_target == 0xa337
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && (post_gx_sequence_->next_instruction == 0xd3ae
                || ((post_gx_sequence_->map_function_five || post_gx_sequence_->busy_bulletin_active)
                    && post_gx_sequence_->next_instruction == 0xbe2b))
            && post_gx_sequence_->next_target == 0x52f9
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x531d && !checkpoint.next_target
            && checkpoint.status_video_segment && checkpoint.status_pixel_shift < 4
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x799a
            && !post_gx_sequence_->next_target && !post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0xd3ae && checkpoint.next_target == 0x52f9
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x5dd1
            && !post_gx_sequence_->next_target && !post_gx_sequence_->special_text_remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x799a && !checkpoint.next_target
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && (post_gx_sequence_->next_instruction == 0x5d86
                || post_gx_sequence_->next_instruction == 0x5d94)
            && !post_gx_sequence_->next_target && !post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x5dc2 && checkpoint.next_target == 0x05f1
            && checkpoint.helper_segment == checkpoint.game_segment && checkpoint.helper_offset == 0x5caf
            && checkpoint.special_text_remaining && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && (post_gx_sequence_->next_instruction == 0x5dc2
                || post_gx_sequence_->next_instruction == 0x5dc7)
            && post_gx_sequence_->next_target == 0x05f1
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.helper_segment == post_gx_sequence_->helper_segment
            && checkpoint.helper_offset == post_gx_sequence_->helper_offset
            && checkpoint.special_text_phase == post_gx_sequence_->special_text_phase
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && (post_gx_sequence_->next_instruction == 0x5d1d
                || post_gx_sequence_->next_instruction == 0x5d2e)
            && !post_gx_sequence_->next_target && !post_gx_sequence_->remaining
            && post_gx_sequence_->cx && post_gx_sequence_->cx <= 255U
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x5d38 && checkpoint.next_target == 0x3ff4
            && checkpoint.remaining == post_gx_sequence_->cx
            && checkpoint.dx == (checkpoint.cx >> 1U) && checkpoint.eon_owned
            && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x5d38
            && post_gx_sequence_->next_target == 0x3ff4 && post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.next_instruction == 0x5d7f && checkpoint.next_target == 0x0124
            && checkpoint.ax == 6 && checkpoint.remaining == post_gx_sequence_->remaining
            && checkpoint.special_cursor == post_gx_sequence_->special_cursor
            && checkpoint.helper_segment == checkpoint.game_segment && checkpoint.helper_offset == 0x6a62
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x5cb5
            && post_gx_sequence_->ax == 9 && !post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && !checkpoint.remaining
            && !checkpoint.next_target && (checkpoint.next_instruction == 0x799a
                || (checkpoint.next_instruction == 0x5d1d && checkpoint.cx && checkpoint.helper_segment))
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x7997
            && post_gx_sequence_->next_target == 0x5bf5 && !post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && !checkpoint.remaining
            && (checkpoint.next_instruction == 0x799a || checkpoint.next_instruction == 0x5cb5)
            && !checkpoint.next_target && checkpoint.helper_segment == checkpoint.game_segment
            && checkpoint.helper_offset == 0x5b95 && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && (post_gx_sequence_->file_slot_redraw_phase == 3
                || post_gx_sequence_->file_slot_redraw_phase == 5)
            && post_gx_sequence_->next_instruction == 0x09fd && post_gx_sequence_->remaining == 1
            && ((post_gx_ega_copy_ && post_gx_ega_copy_->next_instruction == 0x09fd)
                || (post_gx_mcga_copy_ && post_gx_mcga_copy_->return_ip == 0x6b12))
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && ((post_gx_sequence_->file_slot_redraw_phase == 3
                    && checkpoint.file_slot_redraw_phase == 4 && checkpoint.next_instruction == 0x7480)
                || (post_gx_sequence_->file_slot_redraw_phase == 5
                    && checkpoint.file_slot_redraw_phase == 6 && checkpoint.next_instruction == 0x749e
                    && checkpoint.next_target == 0x5bf5))
            && !checkpoint.remaining && checkpoint.eon_owned
            && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint; return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x09fd
            && post_gx_ega_copy_ && post_gx_ega_copy_->next_instruction == 0x09fd
            && post_gx_sequence_->remaining && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.si == post_gx_sequence_->si
            && checkpoint.remaining == post_gx_sequence_->remaining - 1
            && (post_gx_sequence_->special_cursor
                ? checkpoint.next_instruction == (checkpoint.remaining ? 0x5d2e : 0x5d86)
                    && !checkpoint.next_target && checkpoint.special_cursor == post_gx_sequence_->special_cursor
                : (checkpoint.remaining
                    ? checkpoint.next_instruction == 0x6b0f && checkpoint.next_target == 0x0124
                        && checkpoint.helper_segment == checkpoint.game_segment && checkpoint.helper_offset == 0x6a62
                    : checkpoint.next_instruction == 0x7997 && checkpoint.next_target == 0x5bf5))
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x067b
            && post_gx_sequence_->special_text_phase
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && !checkpoint.next_target
            && ((post_gx_sequence_->special_text_phase == 1 && checkpoint.next_instruction == 0x5dc7
                    && checkpoint.special_text_phase == 2 && checkpoint.helper_segment
                    && checkpoint.special_text_index == post_gx_sequence_->special_text_index)
                || (post_gx_sequence_->special_text_phase == 2 && !checkpoint.special_text_phase
                    && checkpoint.special_text_index == post_gx_sequence_->special_text_index + 1U
                    && checkpoint.next_instruction == (checkpoint.special_text_remaining ? 0x5d94 : 0x5dd1)))
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x067b
            && post_gx_sequence_->next_target == 0x05f7
            && checkpoint.next_instruction == 0x067b && checkpoint.next_target == 0x05f7
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.helper_segment == post_gx_sequence_->helper_segment
            && (checkpoint.helper_offset == static_cast<std::uint16_t>(post_gx_sequence_->helper_offset + 1U)
                || checkpoint.helper_offset == static_cast<std::uint16_t>(post_gx_sequence_->helper_offset + 2U)
                || checkpoint.helper_offset == static_cast<std::uint16_t>(post_gx_sequence_->helper_offset + 3U)
                // The MCGA list executor commits an entire bounded stream,
                // including balanced $1a calls, before its outer terminator.
                || ((post_gx_sequence_->secondary_list_active
                        || post_gx_sequence_->completed_draw_phase)
                    && checkpoint.secondary_list_active == post_gx_sequence_->secondary_list_active
                    && checkpoint.completed_draw_phase == post_gx_sequence_->completed_draw_phase
                    && checkpoint.f4_navigation_active == post_gx_sequence_->f4_navigation_active
                    && checkpoint.helper_offset >= post_gx_sequence_->helper_offset
                    && static_cast<unsigned>(checkpoint.helper_offset - post_gx_sequence_->helper_offset) <= 256U))
            && checkpoint.si == post_gx_sequence_->si && checkpoint.ax == post_gx_sequence_->ax
            && checkpoint.remaining == post_gx_sequence_->remaining && checkpoint.eon_owned
            && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x067b
            && post_gx_sequence_->next_target == 0x05f7 && post_gx_sequence_->remaining
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && (checkpoint.remaining
                ? checkpoint.si == static_cast<std::uint16_t>(post_gx_sequence_->si + 2U)
                : checkpoint.si == post_gx_sequence_->si && checkpoint.ax == post_gx_sequence_->ax)
            && checkpoint.remaining == post_gx_sequence_->remaining - 1
                && checkpoint.next_instruction == (checkpoint.remaining ? 0x798e : 0x7994)
            && checkpoint.next_target == (checkpoint.remaining ? 0x0666 : 0x6a76)
            && checkpoint.eon_owned && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x7994
            && post_gx_sequence_->next_target == 0x6a76
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.si == post_gx_sequence_->si && checkpoint.eon_owned
            && !checkpoint.original_execution_observed
            && ((checkpoint.next_instruction == 0x7997 && checkpoint.next_target == 0x5bf5)
                || (checkpoint.next_instruction == 0x6b0f && checkpoint.next_target == 0x0124
                    && checkpoint.helper_segment && checkpoint.remaining))) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->next_instruction == 0x798e
            && post_gx_sequence_->next_target == 0x0666 && checkpoint.next_instruction == 0x067b
            && checkpoint.next_target == 0x05f7 && checkpoint.helper_segment
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.si == post_gx_sequence_->si && checkpoint.remaining == post_gx_sequence_->remaining
            && checkpoint.ax == post_gx_sequence_->ax && checkpoint.eon_owned
            && !checkpoint.original_execution_observed) {
            post_gx_sequence_ = checkpoint;
            return;
        }
        if (!post_gx_sequence_ || post_gx_sequence_->next_instruction != 0x7985
            || checkpoint.generation != post_gx_sequence_->generation
            || checkpoint.game_segment != post_gx_sequence_->game_segment
            || !checkpoint.eon_owned || checkpoint.original_execution_observed
            || !((checkpoint.next_instruction == 0x798e && checkpoint.next_target == 0x0666
                    && checkpoint.remaining && checkpoint.si == post_gx_sequence_->si + 3U)
                || (checkpoint.next_instruction == 0x799a && !checkpoint.next_target && !checkpoint.remaining)))
            throw std::runtime_error("Rejected detached post-GX stream prior="
                + std::to_string(post_gx_sequence_ ? post_gx_sequence_->next_instruction : 0)
                + "/" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->next_target : 0)
                + " si=" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->si : 0)
                + " remaining=" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->remaining : 0)
                + " cx=" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->cx : 0)
                + " nextcx=" + std::to_string(checkpoint.cx)
                + " map=" + std::to_string(post_gx_sequence_ && post_gx_sequence_->map_navigation)
                + " draw=" + std::to_string(post_gx_sequence_ ? post_gx_sequence_->f4_draw.return_instruction : 0)
                + " nextdraw=" + std::to_string(checkpoint.f4_draw.return_instruction)
                + " active=" + std::to_string(checkpoint.target_list_active)
                + " nextmap=" + std::to_string(checkpoint.map_navigation)
                + " drawcall=" + std::to_string(static_cast<int>(post_gx_sequence_->f4_draw.call))
                + " drawindex=" + std::to_string(post_gx_sequence_->f4_draw.index)
                + " state=" + std::to_string(static_cast<int>(state_))
                + " generation=" + std::to_string(post_gx_sequence_->generation) + "/" + std::to_string(checkpoint.generation)
                + " segment=" + std::to_string(post_gx_sequence_->game_segment) + "/" + std::to_string(checkpoint.game_segment)
                + " owned=" + std::to_string(checkpoint.eon_owned) + " original=" + std::to_string(checkpoint.original_execution_observed)
                + " proposed=" + std::to_string(checkpoint.next_instruction)
                + "/" + std::to_string(checkpoint.next_target)
                + " si=" + std::to_string(checkpoint.si)
                + " remaining=" + std::to_string(checkpoint.remaining));
        post_gx_sequence_ = checkpoint;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::startup_post_gx_ega_returned) {
        if (post_gx_sequence_ && post_gx_sequence_->map_resource_panel && post_gx_sequence_->map_navigation
            && !post_gx_sequence_->resource_phase && post_gx_sequence_->next_target == 0x5b1f
            && ((post_gx_sequence_->next_instruction == 0x819c && post_gx_sequence_->ax == 0x0d)
                || (post_gx_sequence_->next_instruction == 0x81a7 && post_gx_sequence_->ax == 0x70))
            && post_gx_ega_return_ && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_resource_panel && checkpoint.map_navigation
            && ((post_gx_sequence_->next_instruction == 0x819c && checkpoint.next_instruction == 0x81a7
                    && checkpoint.next_target == 0x5b1f && checkpoint.ax == 0x70 && !checkpoint.resource_phase)
                || (checkpoint.next_instruction == 0x81b4 && checkpoint.next_target == 0x7c2c
                    && checkpoint.resource_phase == 1 && !checkpoint.resource_row && !checkpoint.resource_stage))) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->map_planet_panel && post_gx_sequence_->map_navigation
            && post_gx_sequence_->planet_decimal_field == 2 && post_gx_sequence_->next_instruction == 0x5ab8
            && post_gx_sequence_->next_target == 0x5b1f && post_gx_sequence_->ax == 0x44
            && post_gx_ega_return_ && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_planet_panel && checkpoint.map_navigation
            && checkpoint.next_instruction == 0x8506 && !checkpoint.next_target && checkpoint.ax == 0x44) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->map_planet_panel && post_gx_sequence_->map_navigation
            && post_gx_ega_return_ && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
            && post_gx_sequence_->next_instruction == 0x843f && post_gx_sequence_->next_target == 0x5b1f
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_planet_panel && checkpoint.map_navigation
            && checkpoint.next_instruction == 0x8471 && checkpoint.next_target == 0x0bd7) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->map_energy_panel && post_gx_ega_return_
            && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 3
            && post_gx_ega_return_->previous_value == 3 && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_energy_panel
            && post_gx_sequence_->next_instruction == 0x5b05 && post_gx_sequence_->next_target == 0x44a6
            && ((post_gx_sequence_->energy_phase == 7 && checkpoint.energy_phase == 8
                    && checkpoint.next_instruction == 0x5b05 && checkpoint.next_target == 0x44a6
                    && checkpoint.ax == 0x8a && checkpoint.si == 0x5aed)
                || (post_gx_sequence_->energy_phase == 8 && checkpoint.energy_phase == 9
                    && checkpoint.next_instruction == 0x8382 && !checkpoint.next_target))) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->map_energy_panel && post_gx_ega_return_
            && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 3
            && post_gx_sequence_->next_instruction == 0x8366 && post_gx_sequence_->next_target == 0x5b1f
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_energy_panel
            && checkpoint.next_instruction == 0x836a && checkpoint.next_target == 0x82b7) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_sequence_->map_analysis_panel
            && post_gx_sequence_->next_instruction == 0x7e53 && post_gx_sequence_->next_target == 0x5b1f
            && post_gx_ega_return_ && !post_gx_ega_return_->value_changed && post_gx_ega_return_->ax == 1
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.map_analysis_panel
            && checkpoint.next_instruction == 0x7e56 && !checkpoint.next_target) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
            && post_gx_sequence_->next_instruction == 0x774d && post_gx_sequence_->next_target == 0x5b1f
            && (post_gx_sequence_->ax == 1 || post_gx_sequence_->ax == 0x6d)
            && post_gx_ega_return_->ax == 3 && post_gx_ega_return_->previous_value == 3
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && checkpoint.next_instruction == 0x7750
            && checkpoint.next_target == 0x7d60 && checkpoint.ax == 0x40) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
            && post_gx_sequence_->map_navigation && post_gx_sequence_->map_high_navigation
            && post_gx_sequence_->next_instruction == 0x7a99 && post_gx_sequence_->next_target == 0x5b1f
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment && checkpoint.eon_owned
            && !checkpoint.original_execution_observed && !checkpoint.map_high_navigation
            && checkpoint.map_function_eight == post_gx_sequence_->map_function_eight
            && checkpoint.next_instruction == (post_gx_sequence_->map_function_eight ? 0x7312 : 0x76e9)
            && checkpoint.next_target == (post_gx_sequence_->map_function_eight ? 0x09fa : 0x0b76)) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
            && post_gx_sequence_->next_instruction == 0x7943 && post_gx_sequence_->remaining > 1
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed
            && checkpoint.map_navigation == post_gx_sequence_->map_navigation
            && checkpoint.si == post_gx_sequence_->si + 1U
            && checkpoint.remaining == post_gx_sequence_->remaining - 1U
            && ((checkpoint.next_instruction == 0x7943 && checkpoint.next_target == 0x5b1f)
                || (checkpoint.next_instruction == 0x792a && checkpoint.next_target == 0x4e80))) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (post_gx_sequence_ && post_gx_ega_return_ && !post_gx_ega_return_->value_changed
            && checkpoint.generation == post_gx_sequence_->generation
            && checkpoint.game_segment == post_gx_sequence_->game_segment
            && checkpoint.eon_owned && !checkpoint.original_execution_observed && !checkpoint.next_target
            && ((post_gx_sequence_->next_instruction == 0x7da8 && checkpoint.next_instruction == 0x7dab)
                || (post_gx_sequence_->next_instruction == 0x7dca && checkpoint.next_instruction == 0x7dcd)
                || (post_gx_sequence_->next_instruction == 0x7df1 && checkpoint.next_instruction == 0x7df4)
                || (post_gx_sequence_->next_instruction == 0x7e07 && checkpoint.next_instruction == 0x7e0a)
                || (post_gx_sequence_->next_instruction == 0x7e29 && checkpoint.next_instruction == 0x7e2c)
                || (post_gx_sequence_->next_instruction == 0x7e3e && checkpoint.next_instruction == 0x7e41))) {
            post_gx_sequence_ = checkpoint;
            state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
            return;
        }
        if (!post_gx_sequence_ || !post_gx_ega_return_ || post_gx_ega_return_->value_changed
            || checkpoint.generation != post_gx_sequence_->generation
            || checkpoint.game_segment != post_gx_sequence_->game_segment
            || checkpoint.si != post_gx_sequence_->si || checkpoint.remaining != 0
            || checkpoint.next_instruction != 0x7985 || checkpoint.next_target != 0
            || !checkpoint.eon_owned || checkpoint.original_execution_observed)
            throw std::runtime_error("Rejected detached post-GX sequence return");
        post_gx_sequence_ = checkpoint;
        state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
        return;
    }
    if (state_ != MillenniumDosNativeProcessState::startup_post_gx_table_loop_executed
        || !post_gx_table_loop_ || checkpoint.generation != post_gx_table_loop_->generation
        || checkpoint.game_segment != post_gx_table_loop_->game_segment || !checkpoint.eon_owned
        || checkpoint.original_execution_observed
        || !((checkpoint.next_instruction == 0x7943 && checkpoint.next_target == 0x5b1f && checkpoint.remaining)
            || (checkpoint.next_instruction == 0x792a && checkpoint.next_target == 0x4e80 && checkpoint.remaining)
            || (checkpoint.next_instruction == 0xd3ae && checkpoint.next_target == 0)))
        throw std::runtime_error("Rejected detached post-GX sequence");
    post_gx_sequence_ = checkpoint;
    state_ = MillenniumDosNativeProcessState::startup_post_gx_sequence_prepared;
}

void MillenniumDosNativeProcess::observe_runtime_byte(
    const std::uint16_t instruction_address, const std::uint16_t runtime_address,
    const std::uint8_t value) {
    const auto expected = boundary();
    if (expected.kind != MillenniumDosNativeBoundaryKind::runtime_byte
        || expected.address != instruction_address
        || expected.runtime_byte_address != runtime_address) {
        throw std::runtime_error("Millennium DOS runtime-byte observation is detached from its read");
    }
    if (state_ == MillenniumDosNativeProcessState::gx_mode_byte) {
        gx_session_->observe_mode_byte(value);
        state_ = MillenniumDosNativeProcessState::gx_adapter_return;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::gx_post_overlay_mode_byte) {
        gx_session_->observe_post_overlay_mode_byte(value);
        state_ = MillenniumDosNativeProcessState::gx_post_overlay_private_interrupt;
        return;
    }
    throw std::runtime_error("Out-of-order Millennium DOS runtime-byte observation");
}

void MillenniumDosNativeProcess::observe_native_call_return(
    const std::uint16_t call_address, const std::uint16_t return_address) {
    const auto expected = boundary();
    if (expected.kind != MillenniumDosNativeBoundaryKind::native_call_return
        || expected.address != call_address
        || return_address != static_cast<std::uint16_t>(call_address + 3U)) {
        throw std::runtime_error("Millennium DOS call return is detached from its call site");
    }
    if (state_ == MillenniumDosNativeProcessState::gx_adapter_return) {
        gx_session_->observe_adapter_return();
        state_ = MillenniumDosNativeProcessState::gx_post_overlay_call_return;
        return;
    }
    if (state_ == MillenniumDosNativeProcessState::gx_post_overlay_call_return) {
        gx_session_->observe_post_overlay_call_return();
        state_ = gx_session_->observed_post_overlay_call_return_count() == 6
            ? MillenniumDosNativeProcessState::gx_post_overlay_mode_byte
            : MillenniumDosNativeProcessState::gx_post_overlay_call_return;
        return;
    }
    throw std::runtime_error("Out-of-order Millennium DOS call-return observation");
}

std::optional<std::uint8_t> MillenniumDosNativeProcess::runtime_byte(
    const std::uint16_t address) const {
    const auto found = runtime_bytes_.find(address);
    return found == runtime_bytes_.end() ? std::nullopt
                                        : std::optional<std::uint8_t>(found->second);
}

std::optional<std::uint8_t> MillenniumDosNativeProcess::gx_overlay_byte(
    const std::uint16_t offset) const {
    return gx_session_ ? gx_session_->overlay_byte(offset) : std::nullopt;
}

} // namespace eon
