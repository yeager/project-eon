#include "engine/millennium_dos_post_gx_record_render_eon.hpp"

#include <iostream>
#include <string_view>
#include <vector>

void test_millennium_dos_post_gx_record_load(std::span<const std::uint8_t>,
    std::span<const std::uint8_t>);

int main(const int argc, char** argv) {
    if (argc == 1) {
        const auto result = eon::MillenniumDosPostGxRecordRenderEon::execute({}, {}, {}, 0, 0, 0, 0, {});
        return result.accepted ? 1 : 0;
    }
    if (argc != 2 || std::string_view(argv[1]) != "--stdin") return 2;
    // The caller supplies verified media in memory. Never materialize it here.
    std::vector<std::uint8_t> game(54391), gx(312748);
    std::cin.read(reinterpret_cast<char*>(game.data()), static_cast<std::streamsize>(game.size()));
    std::cin.read(reinterpret_cast<char*>(gx.data()), static_cast<std::streamsize>(gx.size()));
    if (!std::cin || std::cin.peek() != std::char_traits<char>::eof()) return 2;
    test_millennium_dos_post_gx_record_load(game, gx);
    return 0;
}
