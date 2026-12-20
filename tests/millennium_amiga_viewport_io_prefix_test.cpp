#include "data/amiga_adf.hpp"
#include "data/zip_archive.hpp"
#include "engine/millennium_amiga_viewport_io_prefix.hpp"

#include <filesystem>
#include <stdexcept>

namespace {
void require(bool condition) {
    if (!condition) throw std::runtime_error("Viewport I/O prefix regression");
}
}

int main(int argc, char** argv) {
    require(argc == 2);
    const auto archive = eon::ZipArchive::open_verified(
        std::filesystem::path(argv[1]) / "Millennium 2.2 (1989)(Software Studios)[cr Defjam - CCS - Spreadpoint].zip",
        "ec0424445d494809d2661492e289af71b056a429dde13b053a472ccc8347d4dd");
    const auto image = archive.extract_asset_by_sha256(
        "8263e19b431b61c3c34363bb282703476145a45259c94132be82b529ec13b53c");
    require(image.has_value());
    const eon::AmigaAdf disk(*image);
    const auto stage = disk.bytes(0x6e000, 0x24200);
    const eon::MillenniumAmigaViewportReturnObservation returned{0x41d7c, 0, 0x2000};
    const auto prefix = eon::millennium_amiga_viewport_io_prefix(stage, returned, 0x2000);
    require(prefix && prefix->pending_call == 0x41de2 && prefix->vector == -0x1c8
        && prefix->a1 == 0x41cd0 && prefix->a6 == 0x2000 && prefix->custom_address == 0xdff180
        && prefix->custom_value == 0x50 && prefix->writes[3].address == 0x41cec
        && prefix->writes[3].value == 9);
    require(!eon::millennium_amiga_viewport_io_prefix(stage, returned, {}));
    require(!eon::millennium_amiga_viewport_io_prefix(stage, returned, 0x2001));
    require(!eon::millennium_amiga_viewport_io_prefix(stage, {0x41d7c, 1, {}}, 0x2000));
    require(!eon::millennium_amiga_viewport_io_prefix(stage.first(32), returned, 0x2000));
    eon::MillenniumAmigaViewportColorState color;
    require(!color.apply({0x41dd8, 0xdff182, 0x50}) && !color.eon_rgb4);
    require(!color.apply({0x41dd8, 0xdff180, 0x51}) && !color.eon_rgb4);
    require(color.apply({prefix->custom_instruction, prefix->custom_address, prefix->custom_value})
        && color.eon_rgb4 == 0x50);
}
