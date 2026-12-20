#include "engine/millennium_dos_int93_text_session.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::vector<std::uint8_t> read_member(const std::filesystem::path& path,
    const std::size_t expected_size) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Missing original DOS text-driver member");
    std::vector<std::uint8_t> bytes(expected_size);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size())) {
        throw std::runtime_error("Original DOS text-driver member changed size");
    }
    char trailing = 0;
    if (stream.get(trailing) || !stream.eof() || stream.bad()) {
        throw std::runtime_error("Original DOS text-driver member exceeds its expected size");
    }
    return bytes;
}

template<typename Function>
void expect_rejected(Function&& function) {
    bool rejected = false;
    try {
        function();
    } catch (const std::exception&) {
        rejected = true;
    }
    assert(rejected);
}

} // namespace

int main(const int argc, char** argv) {
    if (argc != 2) return 2;
    const auto directory = std::filesystem::path(argv[1])
        / "millennium-return-to-earth-2-2";
    const auto vga_bytes = read_member(directory / "VGATXT.BIN", 1024);
    const auto ega6_bytes = read_member(directory / "EG6TXT.BIN", 2040);
    const auto vga = eon::parse_millennium_dos_text_driver(
        vga_bytes, eon::MillenniumDosTextDriverKind::vga);
    const auto ega6 = eon::parse_millennium_dos_text_driver(
        ega6_bytes, eon::MillenniumDosTextDriverKind::ega6);
    assert(vga.page_stride == 0x0a00 && vga.handler_offsets[7] == 0x0046
        && vga.handler_offsets[8] == 0x03f3 && vga.handler_offsets[9] == 0x004f);
    assert(ega6.page_stride == 0x0280 && ega6.handler_offsets[7] == 0x0046
        && ega6.handler_offsets[1] == 0x068c && ega6.handler_offsets[2] == 0x0724
        && ega6.handler_offsets[8] == 0x07eb && ega6.handler_offsets[9] == 0x004f);

    constexpr std::uint16_t driver_segment = 0x3456;
    const eon::MillenniumDosInt93InstallationObservation vga_installation{
        vga.sha256, driver_segment, driver_segment, 0};
    eon::MillenniumDosInt93TextSession vga_session(
        vga_bytes, eon::MillenniumDosTextDriverKind::vga, vga_installation);
    const auto vga_ah0 = vga_session.observe_call({1, driver_segment, 0x0026, 0, 0, 0, 0});
    assert(vga_ah0.writes.empty() && vga_ah0.dispatcher_cleanup_offset == 0x001b);
    const auto vga_ah6 = vga_session.observe_call({2, driver_segment, 0x0026, 6, 0, 0, 0});
    assert(vga_ah6.writes.empty() && vga_ah6.dispatcher_cleanup_offset == 0x001b);
    const auto ah3 = vga_session.observe_call({3, driver_segment, 0x0040, 3, 0, 0x1234, 0});
    assert((ah3.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0020, 2, 0x1234}}));
    const auto ah4 = vga_session.observe_call({4, driver_segment, 0x03e9, 4, 0x42, 0, 0});
    assert((ah4.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0024, 1, 0x42}}));
    const auto ah5 = vga_session.observe_call({5, driver_segment, 0x03ee, 5, 0xe1, 0, 0});
    assert((ah5.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0025, 1, 0xe1}}));
    const auto ah7 = vga_session.observe_call({6, driver_segment, 0x0046, 7, 0, 0, 0xabcd, 0});
    assert((ah7.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0022, 2, 0xabcd}}));
    const auto ah8 = vga_session.observe_call({7, driver_segment, 0x03f3, 8, 0, 0, 0, 0xf800});
    assert((ah8.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0022, 2, 0x0200},
        {driver_segment, 0x0020, 2, 0x0200}}));
    const auto ah9 = vga_session.observe_call({8, driver_segment, 0x004f, 9, 0, 0, 0, 0xabcd});
    assert((ah9.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0020, 2, 0xabcd}}));
    assert(ah9.dispatcher_cleanup_offset == 0x001b);

    eon::MillenniumDosInt93TextSession ega6_session(ega6_bytes,
        eon::MillenniumDosTextDriverKind::ega6,
        {ega6.sha256, driver_segment, driver_segment, 0});
    const auto ega6_ah0 = ega6_session.observe_call({1, driver_segment, 0x0026, 0, 0, 0, 0});
    assert(ega6_ah0.writes.empty());
    const auto ega6_ah6 = ega6_session.observe_call({2, driver_segment, 0x0026, 6, 0, 0, 0});
    assert(ega6_ah6.writes.empty());
    const auto ega6_ah4 = ega6_session.observe_call(
        {3, driver_segment, 0x07c3, 4, 0xfe, 0, 0});
    assert((ega6_ah4.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0024, 1, 0x00fe},
        {driver_segment, 0x0688, 2, 0x0df8}}));
    const auto ega6_ah5 = ega6_session.observe_call(
        {4, driver_segment, 0x07d7, 5, 0x03, 0, 0});
    assert((ega6_ah5.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0025, 1, 0x0003},
        {driver_segment, 0x068a, 2, 0x0620}}));
    const auto ega6_ah7 = ega6_session.observe_call(
        {5, driver_segment, 0x0046, 7, 0, 0, 0x0180, 0});
    assert((ega6_ah7.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0022, 2, 0x0180}}));
    const auto ega6_ah8 = ega6_session.observe_call(
        {6, driver_segment, 0x07eb, 8, 0, 0, 0, 0xff00});
    assert((ega6_ah8.writes == std::vector<eon::MillenniumDosInt93TextWrite>{
        {driver_segment, 0x0022, 2, 0x0180},
        {driver_segment, 0x0020, 2, 0x0180}}));

    eon::MillenniumDosInt93TextSession ega6_draw_session(ega6_bytes,
        eon::MillenniumDosTextDriverKind::ega6,
        {ega6.sha256, driver_segment, driver_segment, 0});
    eon::MillenniumDosInt93EgaDrawObservation ah1_draw{
        .sequence = 1,
        .handler_segment = driver_segment,
        .handler_offset = ega6.handler_offsets[1],
        .ah = 1,
        .al = 'A',
        .cursor_word = 0x0100,
        .foreground_plane_words = {0xffff, 0x00ff, 0xf0f0, 0xaaaa},
        .background_plane_words = {0x0000, 0xff00, 0x0f0f, 0x5555}};
    const auto ah1_drawn = ega6_draw_session.observe_ega_draw(ah1_draw);
    assert((ah1_drawn.glyph_offset == 0x0268
        && ah1_drawn.cursor_after == 0x0102
        && ah1_drawn.driver_writes == std::vector<eon::MillenniumDosInt93TextWrite>{
            {driver_segment, 0x0020, 2, 0x0102}}
        && ah1_drawn.plane_writes.size() == 32
        && ah1_drawn.port_writes.size() == 66
        && !ah1_drawn.original_dos_observed && !ah1_drawn.rendered_output_claimed));
    for (std::size_t row = 0; row < 8; ++row) {
        const auto font = 0x0268U + row * 2U;
        const auto glyph = static_cast<std::uint16_t>(
            (static_cast<std::uint16_t>(ega6_bytes[font]) << 8U)
            | ega6_bytes[font + 1U]);
        for (std::size_t plane = 0; plane < 4; ++plane) {
            const auto& write = ah1_drawn.plane_writes[row * 4U + plane];
            const auto expected = static_cast<std::uint16_t>(
                (ah1_draw.foreground_plane_words[plane] & glyph)
                | (ah1_draw.background_plane_words[plane]
                    & static_cast<std::uint16_t>(~glyph)));
            assert((write == eon::MillenniumDosInt93EgaPlaneWrite{
                static_cast<std::uint8_t>(plane),
                static_cast<std::uint16_t>(0x0100U + row * 0x50U), expected}));
        }
    }
    assert((ah1_drawn.port_writes.front()
            == eon::MillenniumDosInt93EgaPortWrite{0x03c4, 0x02}
        && ah1_drawn.port_writes.back()
            == eon::MillenniumDosInt93EgaPortWrite{0x03c5, 0x0f}));
    std::vector<eon::MillenniumDosInt93EgaPortWrite> expected_ah1_ports;
    for (std::size_t row = 0; row < 8; ++row) {
        for (std::size_t plane = 0; plane < 4; ++plane) {
            expected_ah1_ports.push_back({0x03c4, 0x02});
            expected_ah1_ports.push_back({0x03c5,
                static_cast<std::uint8_t>(1U << plane)});
        }
    }
    expected_ah1_ports.push_back({0x03c4, 0x02});
    expected_ah1_ports.push_back({0x03c5, 0x0f});
    assert(ah1_drawn.port_writes == expected_ah1_ports);

    auto ah2_draw = ah1_draw;
    ah2_draw.sequence = 2;
    ah2_draw.handler_offset = ega6.handler_offsets[2];
    ah2_draw.ah = 2;
    ah2_draw.read_plane0_words = {0xffff, 0xaaaa, 0x5555, 0x0000,
        0x0f0f, 0xf0f0, 0x3333, 0xcccc};
    const auto ah2_drawn = ega6_draw_session.observe_ega_draw(ah2_draw);
    assert(ah2_drawn.glyph_offset == 0x0268
        && ah2_drawn.plane_writes.size() == 32
        && ah2_drawn.port_writes.size() == 12
        && (ah2_drawn.port_writes.front()
            == eon::MillenniumDosInt93EgaPortWrite{0x03ce, 0x04}
        && ah2_drawn.port_writes.back()
            == eon::MillenniumDosInt93EgaPortWrite{0x03c5, 0x0f}));
    const std::vector<eon::MillenniumDosInt93EgaPortWrite> expected_ah2_ports{
        {0x03ce, 0x04}, {0x03c4, 0x02}, {0x03c5, 0x01}, {0x03cf, 0x00},
        {0x03c5, 0x02}, {0x03cf, 0x00},
        {0x03c5, 0x04}, {0x03cf, 0x00},
        {0x03c5, 0x08}, {0x03cf, 0x00},
        {0x03c4, 0x02}, {0x03c5, 0x0f}};
    assert(ah2_drawn.port_writes == expected_ah2_ports);
    for (std::size_t plane = 0; plane < 4; ++plane) {
        for (std::size_t row = 0; row < 8; ++row) {
            const auto font = 0x0268U + row * 2U;
            const auto glyph = static_cast<std::uint16_t>(
                (static_cast<std::uint16_t>(ega6_bytes[font]) << 8U)
                | ega6_bytes[font + 1U]);
            const auto expected = static_cast<std::uint16_t>(
                (ah2_draw.read_plane0_words[row]
                    & static_cast<std::uint16_t>(~glyph))
                | (ah2_draw.foreground_plane_words[plane] & glyph));
            assert((ah2_drawn.plane_writes[plane * 8U + row]
                == eon::MillenniumDosInt93EgaPlaneWrite{
                    static_cast<std::uint8_t>(plane),
                    static_cast<std::uint16_t>(0x0100U + row * 0x50U), expected}));
        }
    }
    auto control_draw = ah1_draw;
    control_draw.sequence = 3;
    control_draw.al = 0x1b;
    const auto skipped_draw = ega6_draw_session.observe_ega_draw(control_draw);
    assert(skipped_draw.control_character_skipped
        && skipped_draw.driver_writes.empty() && skipped_draw.plane_writes.empty()
        && skipped_draw.port_writes.empty());

    auto invalid_device = ah1_draw;
    invalid_device.sequence = 4;
    invalid_device.graphics_controller_bit_mask = 0x7f;
    expect_rejected([&] {
        static_cast<void>(ega6_draw_session.observe_ega_draw(invalid_device));
    });
    auto invalid_cursor = ah1_draw;
    invalid_cursor.sequence = 4;
    invalid_cursor.cursor_word = 15'440;
    expect_rejected([&] {
        static_cast<void>(ega6_draw_session.observe_ega_draw(invalid_cursor));
    });

    auto external_glyph = ah1_draw;
    external_glyph.sequence = 4;
    external_glyph.al = 0xff;
    expect_rejected([&] {
        static_cast<void>(ega6_draw_session.observe_ega_draw(external_glyph));
    });
    external_glyph.owned_glyph_words = std::array<std::uint16_t, 8>{};
    const auto external_draw = ega6_draw_session.observe_ega_draw(external_glyph);
    assert(external_draw.glyph_offset == 0x0df8 && external_draw.plane_writes.size() == 32);
    auto unexpected_rows = ah1_draw;
    unexpected_rows.sequence = 5;
    unexpected_rows.owned_glyph_words = std::array<std::uint16_t, 8>{};
    expect_rejected([&] {
        static_cast<void>(ega6_draw_session.observe_ega_draw(unexpected_rows));
    });

    expect_rejected([&] {
        static_cast<void>(eon::MillenniumDosInt93TextSession(vga_bytes,
            eon::MillenniumDosTextDriverKind::vga,
            {vga.sha256, driver_segment, 0x4567, 0}));
    });
    expect_rejected([&] {
        static_cast<void>(eon::MillenniumDosInt93TextSession(vga_bytes,
            eon::MillenniumDosTextDriverKind::vga,
            {ega6.sha256, driver_segment, driver_segment, 0}));
    });
    expect_rejected([&] {
        static_cast<void>(vga_session.observe_call(
            {7, driver_segment, 0x03f3, 7, 0, 0, 0, 0}));
    });
    expect_rejected([&] {
        static_cast<void>(vga_session.observe_call(
            {7, driver_segment, 0x0040, 10, 0, 0, 0, 0}));
    });
    expect_rejected([&] {
        static_cast<void>(vga_session.observe_call(
            {7, driver_segment, 0x0330, 1, 0, 0, 0, 0}));
    });
    auto altered = vga_bytes;
    altered[0x40] ^= 0x01;
    expect_rejected([&] {
        static_cast<void>(eon::parse_millennium_dos_text_driver(
            altered, eon::MillenniumDosTextDriverKind::vga));
    });
    auto altered_ega6_ah1 = ega6_bytes;
    altered_ega6_ah1[0x068c] ^= 0x01;
    expect_rejected([&] {
        static_cast<void>(eon::parse_millennium_dos_text_driver(
            altered_ega6_ah1, eon::MillenniumDosTextDriverKind::ega6));
    });
    auto altered_ega6_ah2 = ega6_bytes;
    altered_ega6_ah2[0x0724] ^= 0x01;
    expect_rejected([&] {
        static_cast<void>(eon::parse_millennium_dos_text_driver(
            altered_ega6_ah2, eon::MillenniumDosTextDriverKind::ega6));
    });
    return 0;
}
