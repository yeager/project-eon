#include "engine/millennium_dos_title_int15_eon_no_cassette_service.hpp"

#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <vector>

int main(int argc, char** argv) {
    assert(argc == 2);
    std::ifstream input(argv[1], std::ios::binary);
    assert(input);
    const std::vector<std::uint8_t> title(
        (std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    const auto result = eon::MillenniumDosTitleInt15EonNoCassetteService{}.execute(title);
    assert(result.accepted);
    assert(result.first_request_ax == 0x011b && result.first_request_bx == 0x1146);
    assert(result.first_result_ax == 0x8600
        && result.first_result_ax_known_mask == 0xff00 && result.first_carry);
    assert(result.first_result_flags_value == 1
        && result.first_result_flags_known_mask == 1);
    assert(result.second_request_ax == 0x011c && result.second_request_bx == 0x1146);
    assert(result.second_result_ax == 0x8600
        && result.second_result_ax_known_mask == 0xff00 && result.second_carry);
    assert(result.second_result_flags_value == 1
        && result.second_result_flags_known_mask == 1);
    assert(result.bx_preserved_by_eon_policy && result.other_bios_outputs_unknown);
    assert(result.eon_result_bx == 0x1146 && result.eon_result_bx_known_mask == 0xffff);
    assert(result.returned_ip == 0x1bf2 && result.stop_before_call == 0x1bf2);
    auto altered = title;
    altered[0x19b3] ^= 1;
    assert(!eon::MillenniumDosTitleInt15EonNoCassetteService{}
        .execute(altered).accepted);
}
