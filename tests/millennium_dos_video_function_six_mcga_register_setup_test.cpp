#include "data/millennium_dos_video_driver.hpp"
#include "engine/millennium_dos_post_gx_mcga_setup_eon.hpp"
#include "engine/millennium_dos_video_function_six_mcga_register_setup_session.hpp"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <map>
#include <stdexcept>
#include <vector>

namespace {

std::vector<std::uint8_t> read_mcga(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Missing direct MCGA.BIN media");
    std::vector<std::uint8_t> bytes(4'366);
    stream.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    if (stream.gcount() != static_cast<std::streamsize>(bytes.size())) {
        throw std::runtime_error("MCGA.BIN size changed during bounded read");
    }
    char extra = 0;
    if (stream.get(extra) || !stream.eof() || stream.bad()) {
        throw std::runtime_error("MCGA.BIN is larger than its bounded size or unreadable");
    }
    static_cast<void>(eon::parse_millennium_dos_video_driver(
        bytes, eon::MillenniumDosVideoDriverKind::mcga));
    return bytes;
}

std::vector<std::uint8_t> find_mcga(const std::filesystem::path& root) {
    constexpr std::size_t max_entries = 10'000;
    std::size_t visited = 0;
    std::error_code error;
    std::filesystem::recursive_directory_iterator it(root,
        std::filesystem::directory_options::skip_permission_denied, error), end;
    if (error) throw std::runtime_error("Cannot inspect direct media directory");
    for (; it != end; it.increment(error)) {
        if (error) throw std::runtime_error("Cannot continue scanning direct media directory");
        if (++visited > max_entries) throw std::runtime_error("Direct media scan bound exceeded");
        const auto status = it->symlink_status(error);
        if (error) throw std::runtime_error("Cannot inspect direct media entry");
        if (std::filesystem::is_symlink(status)) {
            if (it->is_directory(error)) it.disable_recursion_pending();
            if (error) throw std::runtime_error("Cannot inspect direct media symlink");
            continue;
        }
        if (!std::filesystem::is_regular_file(status) || it->path().filename() != "MCGA.BIN") continue;
        if (it->file_size(error) != 4'366 || error) {
            error.clear();
            continue;
        }
        try { return read_mcga(it->path()); }
        catch (const std::exception&) { /* Continue past unrelated same-name files. */ }
    }
    if (error) throw std::runtime_error("Cannot finish direct media scan");
    throw std::runtime_error("No hash-admitted English MCGA.BIN found in direct media directory");
}

template<typename F>
void expect_rejected(F&& f) {
    bool rejected = false;
    try { f(); } catch (const std::exception&) { rejected = true; }
    assert(rejected);
}

void provide_reads(eon::MillenniumDosVideoFunctionSixMcgaRegisterSetupSession& session,
    const std::uint16_t bx) {
    using Word = eon::MillenniumDosVideoFunctionSixMcgaDescriptorRead;
    using Byte = eon::MillenniumDosVideoFunctionSixMcgaDescriptorByteRead;
    session.observe_word_read(Word{1,0x073d,0x3333,static_cast<std::uint16_t>(bx + 0x0a),4});
    session.observe_word_read(Word{2,0x0741,0x3333,static_cast<std::uint16_t>(bx + 0x0c),2});
    session.observe_byte_read(Byte{3,0x0747,0x3333,static_cast<std::uint16_t>(bx + 0x06),0x12});
    session.observe_word_read(Word{4,0x0755,0x3333,static_cast<std::uint16_t>(bx + 0x08),3});
    session.observe_word_read(Word{5,0x0759,0x3333,static_cast<std::uint16_t>(bx + 0x10),0x0200});
    session.observe_word_read(Word{6,0x0764,0x3333,static_cast<std::uint16_t>(bx + 0x0e),0x3344});
    session.observe_byte_read(Byte{7,0x076b,0x3333,static_cast<std::uint16_t>(bx + 0x04),0xab});
}

} // namespace

int main(const int argc, char** argv) {
    if (argc != 2) return 2;
    const auto driver = find_mcga(argv[1]);
    using Session = eon::MillenniumDosVideoFunctionSixMcgaRegisterSetupSession;
    using State = eon::MillenniumDosVideoFunctionSixMcgaRegisterSetupState;
    const eon::MillenniumDosVideoFunctionSixMcgaRegisterSnapshot initial{
        3,0x0200,0x5678,0x9999,0x1000,0x2222,0x1111,0x3333,0x4444,0x0100};
    Session session(driver, initial);
    {
        eon::NativeRuntimeMemory memory;
        expect_rejected([&] {
            static_cast<void>(eon::execute_millennium_dos_post_gx_mcga_setup(driver, initial, memory));
        });
        eon::NativeRuntimeEffectBatch batch{"mcga-setup-test", true, {}};
        for (std::uint16_t offset = 0x0200; offset < 0x0212; ++offset) {
            batch.effects.push_back({batch.effects.size() + 1U,
                {eon::NativeRuntimeAddressSpace::dos_segmented, initial.es, offset},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian,
                static_cast<std::uint32_t>(offset & 0xffU)});
        }
        assert(memory.apply(batch).accepted);
        const auto result = eon::execute_millennium_dos_post_gx_mcga_setup(driver, initial, memory);
        assert(result.word_reads.size() == 5 && result.byte_reads.size() == 2);
        assert(result.final_registers.ds == initial.cx && result.final_registers.sp == 0x00f6);
        auto modified = driver;
        modified[0] ^= 1U;
        expect_rejected([&] {
            static_cast<void>(eon::execute_millennium_dos_post_gx_mcga_setup(modified, initial, memory));
        });
        // The helper threshold is read from the selected driver segment.
        // Force its carry path without inventing a table entry.
        assert(memory.apply({"mcga-helper-threshold", true, {{1,
            {eon::NativeRuntimeAddressSpace::dos_segmented, initial.cx, 0x00ac},
            eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian,
            0}}}).accepted);
        const auto caller = eon::execute_millennium_dos_post_gx_mcga_caller(
            driver, result, memory, 0x5b85, false);
        assert(caller.instruction_boundary == 0x07a0 && caller.caller_return_ip == 0x5b85);
        // Controlled overlay fixture, including overlapping source/destination.
        eon::MillenniumDosVideoFunctionSixMcgaCallerOutcome overlay{};
        overlay.instruction_boundary = 0x07b5;
        overlay.final_sp = 0x0100;
        overlay.overlay_registers = eon::MillenniumDosVideoFunctionSixMcgaOverlayRegisters{
            2,0,1,0,0x0200,0x0201,1,0x3333,0x3333,0x4444,0x0100,false};
        for (std::uint16_t i = 0; i < 5; ++i)
            overlay.stack_reads.push_back({i+1U,static_cast<std::uint16_t>(0x0778U+i),
                {0x4444},static_cast<std::uint16_t>(0x00f6U+i*2U),0});
        overlay.mode_read = eon::MillenniumDosVideoFunctionSixMcgaCallerCodeByteRead{
            6,0x077f,0x1111,0x07b9,0};
        overlay.call_stack_write = {0x076f,{0x4444},0x00f4,0x0772};
        const auto composed = eon::execute_millennium_dos_post_gx_mcga_overlay(
            driver, overlay, memory, "mcga-overlay-test", 0x5b85);
        assert(composed.return_ip == 0x5b85 && composed.loop.rows.size() == 1);
        assert(memory.read_dos_owned_byte(0x3333, 0x0202) == 3);
        assert(memory.apply({"mcga-overlay-aperture-seed", true, {
            {1, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0020},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 0x10},
            {2, {eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0021},
                eon::MemoryTransferElementWidth::byte, eon::NativeRuntimeByteOrder::little_endian, 0x20}}}).accepted);
        overlay.overlay_registers->di = 0x20;
        overlay.overlay_registers->es = 0xa000;
        const auto aperture_overlay = eon::execute_millennium_dos_post_gx_mcga_overlay(
            driver, overlay, memory, "mcga-overlay-aperture", 0x5b85);
        assert(aperture_overlay.loop.rows.size() == 1);
        for (unsigned i = 0; i < 2; ++i) {
            const auto bus = memory.read_byte({eon::NativeRuntimeAddressSpace::linear, std::nullopt, 0xa0020U + i});
            assert(bus == (i == 0 ? 0x10 : 0x21)
                && memory.read_byte({eon::NativeRuntimeAddressSpace::dos_segmented, 0xa000, 0x20U + i}) == bus);
        }
    }
    assert(session.state() == State::awaiting_signed_multiply_operand
        && session.registers().ds == initial.cx
        && session.registers().sp == 0x00fe
        && session.stack_writes().size() == 1
        && session.stack_writes().front()
            == (eon::MillenniumDosVideoFunctionSixMcgaSetupStackWrite{
                0x073a,initial.ss,0x00fe,initial.ds}));
    expect_rejected([&] {
        session.observe_word_read({1,0x073d,initial.es,0x020b,4});
    });
    assert(session.state() == State::awaiting_signed_multiply_operand
        && session.stack_writes().size() == 1);
    provide_reads(session, initial.bx);
    const eon::MillenniumDosVideoFunctionSixMcgaRegisterSnapshot expected_final{
        0x22ab,initial.bx,initial.cx,0xff40,0x100e,0x1683,initial.cx,initial.es,
        initial.ss,0x00f6};
    assert(session.state() == State::before_helper_call
        && session.registers() == expected_final
        && session.outcome()
        && session.outcome()->initial_registers == initial
        && session.outcome()->final_registers == expected_final
        && session.outcome()->word_reads.size() == 5
        && session.outcome()->byte_reads.size() == 2
        && session.outcome()->stack_writes
            == (std::vector<eon::MillenniumDosVideoFunctionSixMcgaSetupStackWrite>{
                {0x073a,initial.ss,0x00fe,initial.ds},
                {0x075d,initial.ss,0x00fc,0x0200},
                {0x0764,initial.ss,0x00fa,0x3344},
                {0x0768,initial.ss,0x00f8,initial.di},
                {0x076a,initial.ss,0x00f6,0xff40}}));

    auto wrapping_stack = initial;
    wrapping_stack.sp = 0;
    Session stack_wrap(driver, wrapping_stack);
    provide_reads(stack_wrap, wrapping_stack.bx);
    assert(stack_wrap.registers().sp == 0xfff6
        && stack_wrap.stack_writes().front().offset == 0xfffe
        && stack_wrap.stack_writes().back().offset == 0xfff6);

    auto highest_descriptor = initial;
    highest_descriptor.bx = 0xffee;
    Session highest_valid(driver, highest_descriptor);
    provide_reads(highest_valid, highest_descriptor.bx);
    assert(highest_valid.state() == State::before_helper_call
        && highest_valid.outcome()->word_reads[3].offset == 0xfffe);

    expect_rejected([&] {
        auto wrapping_descriptor = initial;
        wrapping_descriptor.bx = 0xffef;
        Session invalid(driver, wrapping_descriptor);
    });
    expect_rejected([&] {
        static_cast<void>(Session(std::span<const std::uint8_t>(driver).subspan(1), initial));
    });
    return 0;
}
