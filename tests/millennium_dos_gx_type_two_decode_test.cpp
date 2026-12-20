#include "engine/millennium_dos_gx_type_two_decode.hpp"
#include "data/sha256.hpp"

#include <cassert>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <vector>

int main(int argc, char** argv) {
    std::vector<std::uint8_t> record(29, 0);
    record[1] = 15; // palette size
    record[4] = 2;
    record[0x16] = 8;
    record[0x18] = 1;
    record[5] = 1; // delta for code zero
    record[28] = 15;
    // Delta wraps 15 -> 0; literal $07; repeat 1+2; literal $02.
    record.insert(record.end(), {0xf0, 0x07, 0xe0, 0x01, 0x2f, 0x00});
    const auto decoded = eon::decode_millennium_dos_gx_type_two(record);
    assert((decoded.indices == std::vector<std::uint8_t>{15, 0, 7, 8, 8, 8, 8, 2}));
    const auto rejects = [](const auto& input) {
        try { static_cast<void>(eon::decode_millennium_dos_gx_type_two(input)); }
        catch (const std::runtime_error&) { return true; }
        return false;
    };
    auto invalid = record; invalid[4] = 1; assert(rejects(invalid));
    invalid = record; invalid.resize(30); assert(rejects(invalid));
    invalid = record; invalid[0x16] = 0; assert(rejects(invalid));
    std::vector<std::uint8_t> extended(29, 0);
    extended[4] = 2;
    extended[0x16] = 1;
    extended[0x18] = 3;
    extended[0x19] = 1; // 259 output bytes
    extended[28] = 42;
    extended.insert(extended.end(), {0xfe, 0x1f, 0x00, 0x00});
    const auto run = eon::decode_millennium_dos_gx_type_two(extended);
    assert(run.indices.size() == 259);
    for (const auto value : run.indices) assert(value == 42);
    extended.resize(31); assert(rejects(extended));
    if (argc > 1) {
        std::ifstream file(argv[1], std::ios::binary);
        const std::vector<std::uint8_t> gx{std::istreambuf_iterator<char>(file), {}};
        assert(gx.size() == 312748 && eon::to_hex(eon::sha256(gx)) ==
            "4adf9991226deab4749ac07ad637851994f57d11f6dc45f3f5ce862b5bc34c2f");
        const auto image = eon::decode_millennium_dos_gx_type_two(
            std::span(gx).subspan(6, 3461));
        assert(image.indices.size() == 7920);
        assert(image.next_source_byte == 2549 && !image.next_source_high_nibble);
        assert(eon::to_hex(eon::sha256(image.indices)) ==
            "c0ffac56689363df6c0ac5b63a4efe4cbd16ceb9997a2efdf9b5b9288c358f08");
    }
}
