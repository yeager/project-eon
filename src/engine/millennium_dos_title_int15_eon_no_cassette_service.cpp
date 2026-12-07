#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"

#include "data/sha256.hpp"

#include <string_view>

namespace eon {
namespace {

constexpr std::string_view title_sha =
    "3cc57f2b12a0da44dd43220f44f06a05b9e3f009bcf008b7bb87622a5988cbe6";
constexpr std::string_view caller_sha =
    "dde8877e040d76e87057c69f7b6532402cbaf90ba3d34cb440ee4e70e14689b7";
constexpr std::string_view ret_sha =
    "ae3f4619b0413d70d3004b9131c3752153074e45725be13b9a148978895e359e";
constexpr std::string_view next_call_sha =
    "8e9933fc8751a312d2c247e94987439ae91db1d7e288c14190035b2d6c3da1c8";

bool matches(const std::span<const std::uint8_t> bytes, std::size_t offset,
    std::size_t length, std::string_view expected) {
    return offset <= bytes.size() && length <= bytes.size() - offset
        && to_hex(sha256(bytes.subspan(offset, length))) == expected;
}

} // namespace

MillenniumDosTitleInt15EonNoCassetteResult
MillenniumDosTitleInt15EonNoCassetteService::execute(
    const std::span<const std::uint8_t> exact_title) const {
    MillenniumDosTitleInt15EonNoCassetteResult result;
    if (exact_title.size() != 7022
        || to_hex(sha256(exact_title)) != title_sha
        || !matches(exact_title, 0x19b3, 16, caller_sha)
        || !matches(exact_title, 0x19c3, 1, ret_sha)
        || !matches(exact_title, 0x1af2, 3, next_call_sha)) {
        result.error = "requires the exact hash-bound English TITLES.EXE caller, RET, and stop-before call";
        return result;
    }

    // IBM PC/RBIL defines AH=86h with CF set for absent cassette hardware.
    // Eon explicitly preserves BX between calls because the caller overwrites
    // BL only; preservation of BH is an Eon policy, not a BIOS guarantee.
    result.first_request_bx = 0x1146;
    result.first_result_ax = 0x8600;
    result.first_result_ax_known_mask = 0xff00;
    result.first_result_flags_value = 0x0001;
    result.first_result_flags_known_mask = 0x0001;
    result.second_request_bx = 0x1146;
    result.second_result_ax = 0x8600;
    result.second_result_ax_known_mask = 0xff00;
    result.second_result_flags_value = 0x0001;
    result.second_result_flags_known_mask = 0x0001;
    result.eon_result_bx = 0x1146;
    result.eon_result_bx_known_mask = 0xffff;
    result.returned_ip = 0x1bf2;
    result.stop_before_call = 0x1bf2;
    result.first_carry = true;
    result.second_carry = true;
    result.bx_preserved_by_eon_policy = true;
    result.accepted = true;
    return result;
}

} // namespace eon
