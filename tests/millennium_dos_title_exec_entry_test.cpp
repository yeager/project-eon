#include "engine/millennium_dos_title_exec_entry_session.hpp"
#include "engine/millennium_dos_title_child_compatibility_service.hpp"
#include "engine/millennium_dos_title_initialization_session.hpp"
#include "engine/native_runtime_memory.hpp"
#include "engine/millennium_dos_paragraph_arena.hpp"

#include <cassert>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {
std::vector<std::uint8_t> read(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) throw std::runtime_error("Missing real Millennium DOS leaf");
    return {std::istreambuf_iterator<char>(stream), {}};
}

struct StartupSelectionFixture {
    eon::MillenniumDosTitleInitializationSession session;
    eon::MillenniumDosTitleInitializationCheckpoint before_interrupt;
};

// The DOS/INT return is an explicit fixture input. The executable image and
// startup prefix remain the admitted real TITLES.EXE leaf for every mode.
StartupSelectionFixture start_selected_mode(
    const std::vector<std::uint8_t>& titles, const std::uint16_t returned_ax,
    const std::uint16_t returned_flags) {
    eon::MillenniumDosTitleInitializationSession session(titles,0x2468,2);
    session.execute_exact_startup(3,0x1b80,0x1b95,0x0122,0x91);
    const auto before_interrupt=session.checkpoint();
    session.observe_private_interrupt_result(
        {4,0x0127,0x0129,returned_ax,returned_flags});
    return {std::move(session),before_interrupt};
}

eon::MillenniumDosTitleInitializationSession make_mode_four_descriptor_fixture(
    const std::vector<std::uint8_t>& titles,
    const std::vector<std::uint8_t>& title_library) {
    // All DOS, INT 91h, and BIOS return records below are synthetic test
    // inputs, not captured observations. TITLE.LIB descriptor and payload
    // bytes are consumed only through the hash-bound title-library driver.
    auto startup=start_selected_mode(titles,0x0401,0x7202);
    auto session=std::move(startup.session);
    const auto step=[&](){return session.checkpoint().last_sequence+1;};
    session.execute_selected_callee_start(step(),0x1bb2,0x1ada);
    session.observe_selected_callee_private_interrupt_result(
        {step(),0x0127,0x0129,0x1ae5,0x9876,0x0202});
    session.execute_selected_followup_start(step(),0x1ae5,0x0487);
    for(unsigned index=0;index<16;++index)
        session.observe_bios_palette_result(
            {step(),0x0497,0x0499,static_cast<std::uint16_t>(0x3000+index),
                static_cast<std::uint16_t>(0x0300+index)},titles);

    session.execute_title_main_allocation_start(step(),0x1bb8,0x1b1f);
    session.observe_dos_memory_result({step(),0x1b26,0x1b28,false,0,0,0});
    session.observe_dos_memory_result({step(),0x1b2d,0x1b2f,false,0x6000,0x7000,0});
    session.observe_dos_memory_result({step(),0x1b38,0x1b3a,false,0,0,0});
    session.observe_dos_memory_result({step(),0x1b3f,0x1b41,false,0x4000,0,0});
    session.observe_dos_memory_result({step(),0x1b4f,0x1b51,false,0x5000,0,0});
    session.observe_dos_file_result({step(),0x1af9,0x1afb,false,0x42,0,0,0,0});
    session.observe_dos_file_result({step(),0x1b09,0x1b0b,false,0x49db,0,0,0,0});
    session.observe_dos_file_result({step(),0x1b12,0x1b14,false,0,0,0,0,0});
    session.observe_dos_memory_result({step(),0x1b64,0x1b66,false,0x3000,0,0});
    session.observe_dos_memory_result({step(),0x1b74,0x1b76,false,0x4000,0,0});
    session.observe_dos_memory_result({step(),0x1bca,0x1bcc,false,0x5000,0x6000,0});
    session.observe_dos_memory_result({step(),0x1bd5,0x1bd7,false,0,0,0});
    session.observe_dos_file_result({step(),0x0549,0x054b,false,0x55,0,0,0,0},title_library);
    session.observe_dos_file_result({step(),0x057c,0x057e,false,0x49db,0,0,0,0},title_library);
    for(unsigned index=0;index<8;++index)
        session.observe_dos_file_result({step(),0x057c,0x057e,false,0,0,0,0,0},title_library);
    session.observe_dos_file_result({step(),0x059e,0x05a0,false,0,0,0,0,0},title_library);
    session.execute_post_relocation(step(),title_library);
    session.execute_post_library_setup(step(),0x1bef,0x1aac);
    session.observe_dos_vector_result({step(),0x10f4,0x10f6,0x3500,0x1234,0xabcd,0x0246});
    session.observe_dos_vector_result({step(),0x1106,0x1108,0x9999,0x2222,0x3333,0x0247});
    session.observe_dos_vector_result({step(),0x110b,0x110d,0x3504,0x5678,0xcdef,0x0202});
    session.observe_dos_vector_result({step(),0x111d,0x111f,0x7777,0x9a9b,0x8888,0x0246});
    session.observe_setup_bios_result({step(),0x1ab9,0x1abb,0xdead,0x7654,0x0247});
    session.observe_setup_bios_result({step(),0x1ac1,0x1ac3,0xbeef,0x1357,0x0203});
    session.execute_next_setup(step(),0x1bf2,0x11a7);
    session.execute_followup_setup(step(),0x1bf5,0x114e);
    session.observe_far_words({step(),0x115d,0,0x0070,0xaaaa,0xbbbb});
    session.execute_video_hook_setup(step(),0x1bf8,0x12a0);
    session.observe_far_words({step(),0x12ad,0,0x0024,0xcccc,0xdddd});
    session.execute_post_video_mode_call(step(),0x1c02,0x1ada);
    session.observe_selected_callee_private_interrupt_result(
        {step(),0x0127,0x0129,0x1ae5,0x4444,0x0202});
    session.execute_selected_followup_start(step(),0x1ae5,0x0487);
    for(unsigned index=0;index<16;++index)
        session.observe_bios_palette_result(
            {step(),0x0497,0x0499,0x1000,0x0202},titles);
    session.execute_post_video_setup(step(),0x1c0e,0x135e);
    session.execute_post_video_graphics_call(step(),0x1c11,0x0ff3);
    session.observe_private_interrupt_result({step(),0x0127,0x0129,0xabcd,0x0246});
    session.execute_post_video_followup(step(),0x1c17,0x1725);

    // Bind reads whose far-address provenance is established to the supplied
    // original TITLE.LIB bytes. The `$3000:$000a` mapping is not file-bound;
    // retain that one read as fixture input rather than substituting file +$a.
    const auto library_word = [&](const std::size_t offset) {
        assert(offset + 1 < title_library.size());
        return static_cast<std::uint16_t>(title_library[offset]
            | (static_cast<std::uint16_t>(title_library[offset + 1]) << 8U));
    };
    assert(library_word(0x4813) == 0x0006 && library_word(0x4815) == 0x0000);
    assert(library_word(0x001e) == 0x0140 && library_word(0x001c) == 0x00c8
        && library_word(0x001a) == 0x0000);
    assert(title_library[0x0007] == 0x23);
    session.observe_far_words({step(),0x13aa,0x3481,0x0003,
        library_word(0x4813),library_word(0x4815)});
    session.observe_far_word({step(),0x13cd,0x3000,0x001e,library_word(0x001e)});
    session.observe_far_word({step(),0x13d0,0x3000,0x001c,library_word(0x001c)});
    session.observe_far_word({step(),0x13e2,0x3000,0x001a,library_word(0x001a)});
    session.observe_far_byte({step(),0x13e9,0x3000,0x0007,title_library[0x0007]});
    session.observe_far_byte({step(),0x13f2,0x3000,0x000a,0x00});
    session.observe_private_interrupt_result({step(),0x0127,0x0129,0x1357,0x0246});
    const std::vector<std::uint8_t> function_001a_record{
        0x10,0x20,0x30,0x40,0x50,0x60,0x70,0x80,0x68,0x24};
    session.observe_private_interrupt_result({step(),0x0127,0x0129,0xbeef,0x0202,
        0x2468,0x0fdf,function_001a_record});
    return session;
}
}

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto root = std::filesystem::path(argv[1]);
    std::filesystem::path mill_path;
    std::filesystem::path titles_path;
    std::filesystem::path title_library_path;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().filename() == "MILL.COM") mill_path = entry.path();
        if (entry.path().filename() == "TITLES.EXE") titles_path = entry.path();
        if (entry.path().filename() == "TITLE.LIB") title_library_path = entry.path();
        if (!mill_path.empty() && !titles_path.empty() && !title_library_path.empty()
            && mill_path.parent_path() == titles_path.parent_path()
            && mill_path.parent_path() == title_library_path.parent_path()) break;
    }
    if (mill_path.empty() || titles_path.empty() || title_library_path.empty()
        || mill_path.parent_path() != titles_path.parent_path()) return 3;
    const auto mill = read(mill_path);
    const auto titles = read(titles_path);
    const auto title_library = read(title_library_path);

    // Eon's bounded virtual-VGA return is provenance-distinct from an
    // external INT 91h observation and must not populate observed registers.
    const auto mcga_eon_return = [] {
        eon::MillenniumDosVirtualVgaEonPrivateInt91Return value;
        value.generation = 7;
        value.driver_return_ax = 0x0101;
        value.driver_return_flags = 0x0202;
        value.startup_flags = 0x0202;
        value.wrapper_return_address = 0x1b98;
        value.selected_mode_callee = 0x1ac6;
        value.next_request_ax = 0x0004;
        value.next_request_bx = 0x1ac5;
        value.next_interrupt_address = 0x0127;
        value.next_request_flags = 0x0246;
        value.next_wrapper_return_address = 0x1ad1;
        value.caller_word_1a9c = 0x0101;
        value.caller_byte_1aaa = 0x01;
        value.caller_byte_0107 = 0x01;
        value.caller_word_1aa0 = 0xda00;
        value.driver_store_offset = 0x00ac;
        value.driver_store_value = 1;
        return value;
    };
    {
        eon::MillenniumDosTitleInitializationSession eon_session(titles, 0x2468, 1);
        eon_session.execute_exact_startup(2, 0x1b80, 0x1b95, 0x0122, 0x91);
        eon_session.record_eon_virtual_vga_private_int91_return(
            3, 7, eon::MillenniumDosVideoDriverKind::mcga, mcga_eon_return());
        const auto applied = eon_session.checkpoint();
        assert(applied.state
                == eon::MillenniumDosTitleInitializationState::private_interrupt_result_boundary
            && applied.last_sequence == 3 && !applied.boundary.result_observed
            && applied.observed_ax == 0 && applied.observed_flags == 0
            && applied.selected_mode == 1 && applied.selected_call_address == 0x1bad
            && applied.selected_call_target == 0x1ac6
            && applied.eon_private_int91_ax == 0x0101
            && applied.eon_private_int91_flags == 0x0202
            && applied.eon_private_int91_generation == 7
            && applied.memory_effects.size() == 4);
    }
    for (const auto invalid : {0, 1, 2, 3}) {
        eon::MillenniumDosTitleInitializationSession eon_session(titles, 0x2468, 1);
        eon_session.execute_exact_startup(2, 0x1b80, 0x1b95, 0x0122, 0x91);
        auto value = mcga_eon_return();
        auto driver_kind = eon::MillenniumDosVideoDriverKind::mcga;
        if (invalid == 0) value.generation = 8;
        if (invalid == 1)
            value.provenance = static_cast<eon::MillenniumDosPrivateInt91EonProvenance>(0xff);
        if (invalid == 2) value.observer_api_advanced = true;
        if (invalid == 3) driver_kind = eon::MillenniumDosVideoDriverKind::ega640;
        bool rejected = false;
        try {
            eon_session.record_eon_virtual_vga_private_int91_return(
                3, 7, driver_kind, value);
        } catch (const std::runtime_error&) { rejected = true; }
        const auto unchanged = eon_session.checkpoint();
        assert(rejected && unchanged.last_sequence == 2
            && !unchanged.eon_private_int91_ax && unchanged.memory_effects.empty());
    }

    eon::MillenniumDosTitleExecEntrySession session(mill, titles);
    assert(session.state()
        == eon::MillenniumDosTitleExecEntryState::awaiting_child_process_entry);

    bool rejected_unknown_provenance = false;
    try {
        session.observe_child_process_entry({1, 0x0336, 0x4b00, 0x068f, 0x067a,
            0x0100, 0x2468, 0x2468, 0xfffe,
            static_cast<eon::MillenniumDosTitleExecEntryProvenance>(0xff)});
    } catch (const std::runtime_error&) { rejected_unknown_provenance = true; }
    const auto unchanged_entry = session.checkpoint();
    assert(rejected_unknown_provenance
        && unchanged_entry.state
            == eon::MillenniumDosTitleExecEntryState::awaiting_child_process_entry
        && unchanged_entry.last_sequence == 0
        && unchanged_entry.child_code_segment == 0
        && unchanged_entry.provenance
            == eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry
        && unchanged_entry.register_effects.empty());

    bool rejected_missing_stack = false;
    try {
        eon::MillenniumDosTitleExecEntrySession missing_stack(mill, titles);
        missing_stack.observe_child_process_entry({1, 0x0336, 0x4b00,
            0x068f, 0x067a, 0x0100, 0x2468, 0x2468, 0,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry});
    } catch (const std::runtime_error&) { rejected_missing_stack = true; }
    assert(rejected_missing_stack);

    session.observe_child_process_entry({1, 0x0336, 0x4b00, 0x068f, 0x067a,
        0x0100, 0x2468, 0x2468, 0xfffe,
        eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry});
    session.execute_exact_entry_prefix(2, 0x0100, 0x0104, 0x1b80);
    const auto checkpoint = session.checkpoint();
    assert(checkpoint.state
        == eon::MillenniumDosTitleExecEntryState::title_entry_boundary);
    assert(checkpoint.last_sequence == 2 && checkpoint.child_code_segment == 0x2468);
    assert(checkpoint.initial_stack_segment == 0x2468
        && checkpoint.initial_stack_pointer == 0xfffe);
    assert(checkpoint.provenance
        == eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry);
    assert(checkpoint.register_effects.size() == 3);
    assert((checkpoint.register_effects[0]
        == eon::MillenniumDosTitleExecRegisterEffect{0x0101, "DS", 0x2468}));
    assert((checkpoint.register_effects[1]
        == eon::MillenniumDosTitleExecRegisterEffect{0x0103, "ES", 0x2468}));
    assert((checkpoint.register_effects[2]
        == eon::MillenniumDosTitleExecRegisterEffect{0x0104, "IP", 0x1b80}));

    bool rejected = false;
    try {
        eon::MillenniumDosTitleExecEntrySession detached(mill, titles);
        detached.observe_child_process_entry({1, 0x0337, 0x4b00, 0x068f,
            0x067a, 0x0100, 0x2468, 0x2468, 0xfffe,
            eon::MillenniumDosTitleExecEntryProvenance::observed_process_entry});
    } catch (const std::runtime_error&) { rejected = true; }
    assert(rejected);

    eon::MillenniumDosParagraphArena arena(1);
    const auto allocation=arena.allocate(
        eon::MillenniumDosTitleChildCompatibilityService::required_paragraphs());
    assert(allocation.allocation&&allocation.allocation->segment==0xe100
        &&allocation.allocation->paragraph_count==455);
    eon::MillenniumDosTitleChildCompatibilityService child(
        titles,*allocation.allocation);
    const auto child_checkpoint=child.checkpoint();
    assert(child_checkpoint.exact_leaf_admitted
        &&child_checkpoint.admitted_image_byte_count==titles.size()
        &&child_checkpoint.image_load_offset==0x0100
        &&!child_checkpoint.psp_modeled
        &&!child_checkpoint.environment_modeled
        &&!child_checkpoint.parent_exec_return_observed);
    assert(child.image_effects().size()==titles.size()
        &&child.image_effects().front().offset==0x0100
        &&child.image_effects().front().value==titles.front()
        &&child.image_effects().back().offset==0x1c6d
        &&child.image_effects().back().value==titles.back());

    eon::MillenniumDosParagraphArena eon_process_arena(7,0x3000,0xd000);
    const auto process_allocation=eon_process_arena.allocate(
        eon::MillenniumDosTitleComCompatibilityService::process_paragraphs());
    const auto environment_allocation=eon_process_arena.allocate(
        eon::MillenniumDosTitleComCompatibilityService::environment_paragraphs());
    assert(process_allocation.allocation&&environment_allocation.allocation
        &&process_allocation.allocation->segment==0x3000
        &&environment_allocation.allocation->segment==0x4000);
    eon::MillenniumDosTitleComCompatibilityService eon_process(titles,
        *process_allocation.allocation,*environment_allocation.allocation,2);
    const auto loaded_process=eon_process.checkpoint();
    assert(loaded_process.generation==7
        &&loaded_process.provenance==eon::MillenniumDosTitleComCompatibilityProvenance::
            eon_owned_com_process_contract
        &&loaded_process.state==eon::MillenniumDosTitleComCompatibilityState::loaded_com_entry
        &&loaded_process.cs==0x3000&&loaded_process.ds==0x3000
        &&loaded_process.es==0x3000&&loaded_process.ss==0x3000
        &&loaded_process.ip==0x0100&&loaded_process.sp==0xfffe
        &&loaded_process.exact_leaf_admitted
        &&loaded_process.minimal_psp_fields_initialized
        &&loaded_process.empty_environment_initialized
        &&loaded_process.initial_com_return_word_initialized
        &&!loaded_process.parent_exec_return_modeled
        &&!loaded_process.inherited_dos_state_modeled
        &&!loaded_process.historical_dos_equivalence_claimed);
    const auto psp_byte=[&](const std::uint16_t offset) {
        const auto found=std::find_if(eon_process.load_effects().begin(),
            eon_process.load_effects().end(),[&](const auto& effect) {
                return effect.segment==0x3000&&effect.offset==offset;
            });
        assert(found!=eon_process.load_effects().end());
        return found->value;
    };
    assert(psp_byte(0)==0xcd&&psp_byte(1)==0x20
        &&psp_byte(2)==0x00&&psp_byte(3)==0x40
        &&psp_byte(0x2c)==0x00&&psp_byte(0x2d)==0x40
        &&psp_byte(0x80)==0&&psp_byte(0x81)==0x0d);
    constexpr std::size_t psp_fields = 8;
    assert(eon_process.load_effects().size()==psp_fields+titles.size()+4
        &&eon_process.load_effects()[psp_fields].offset==0x0100
        &&eon_process.load_effects()[psp_fields].value==titles[0]
        &&eon_process.load_effects().back().offset==0xffff
        &&eon_process.load_effects().back().value==0);
    assert(std::none_of(eon_process.load_effects().begin(),eon_process.load_effects().end(),
        [](const auto& effect) { return effect.segment==0x3000 && effect.offset==4; }));
    eon_process.execute_exact_entry_prefix(3,0x0100,0x0104,0x1b80);
    const auto prefixed_process=eon_process.checkpoint();
    assert(prefixed_process.state==eon::MillenniumDosTitleComCompatibilityState::
            title_entry_prefix_executed
        &&prefixed_process.last_sequence==3&&prefixed_process.ds==0x3000
        &&prefixed_process.es==0x3000&&prefixed_process.ip==0x1b80
        &&prefixed_process.sp==0xfffc&&eon_process.prefix_effects().size()==2
        &&eon_process.prefix_effects()[0].offset==0xfffc
        &&eon_process.prefix_effects()[0].value==0x00
        &&eon_process.prefix_effects()[1].offset==0xfffd
        &&eon_process.prefix_effects()[1].value==0x30);

    auto mode_one_startup=start_selected_mode(titles,0x0101,0x7202);
    auto initialization=std::move(mode_one_startup.session);
    const auto initialized=std::move(mode_one_startup.before_interrupt);
    assert(initialized.state
        ==eon::MillenniumDosTitleInitializationState::private_interrupt_result_boundary
        &&initialized.last_sequence==3
        &&initialized.child_code_segment==0x2468
        &&initialized.register_effects.size()==9
        &&initialized.register_effects[3].instruction_address==0x1b86
        &&initialized.register_effects[3].value==0x2468
        &&initialized.register_effects[5].instruction_address==0x1b8b
        &&initialized.register_effects[5].value==0xda00
        &&initialized.register_effects.back().instruction_address==0x1b92
        &&initialized.register_effects.back().value==0x1ac4
        &&initialized.boundary.call_address==0x1b95
        &&initialized.boundary.wrapper_address==0x0122
        &&initialized.boundary.interrupt_address==0x0127
        &&initialized.boundary.interrupt==0x91
        &&initialized.boundary.function==0
        &&initialized.boundary.record_segment==0x2468
        &&initialized.boundary.record_offset==0x1ac4
        &&!initialized.boundary.result_observed
        &&!initialized.boundary.stack_storage_modeled);
    const auto selected=initialization.checkpoint();
    assert(selected.state
        ==eon::MillenniumDosTitleInitializationState::selected_local_call_boundary
        &&selected.last_sequence==4&&selected.observed_ax==0x0101
        &&selected.observed_flags==0x7202&&selected.selected_mode==1
        &&selected.selected_call_address==0x1bad
        &&selected.selected_call_target==0x1ac6
        &&selected.boundary.result_observed
        &&selected.memory_effects.size()==4
        &&selected.memory_effects[0].offset==0x1a9c
        &&selected.memory_effects[0].width
            ==eon::MillenniumDosTitleInitializationEffectWidth::word
        &&selected.memory_effects[0].value==0x0101
        &&selected.memory_effects[1].offset==0x1aaa
        &&selected.memory_effects[1].value==1
        &&selected.memory_effects[2].offset==0x0107
        &&selected.memory_effects[2].value==1
        &&selected.memory_effects[3].offset==0x1aa0
        &&selected.memory_effects[3].value==0xda00);
    auto mode_four_startup=start_selected_mode(titles,0x0401,0x7202);
    const auto mode_four_selection=mode_four_startup.session.checkpoint();
    assert(mode_four_selection.state
        ==eon::MillenniumDosTitleInitializationState::selected_local_call_boundary
        &&mode_four_selection.selected_mode==4
        &&mode_four_selection.selected_call_address==0x1bb2
        &&mode_four_selection.selected_call_target==0x1ada);
    auto mode_four_loop=make_mode_four_descriptor_fixture(titles,title_library);
    assert(mode_four_loop.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
        &&mode_four_loop.checkpoint().selected_mode==4
        &&mode_four_loop.checkpoint().continuation_address==0x13aa);
    eon::NativeRuntimeMemory mode_four_memory;
    eon::NativeRuntimeEffectBatch mode_four_image{"mode-four-child-image",true,{}};
    for(const auto& byte:child.image_effects())
        mode_four_image.effects.push_back({mode_four_image.effects.size()+1,
            {eon::NativeRuntimeAddressSpace::dos_segmented,
                mode_four_loop.checkpoint().child_code_segment,byte.offset},
            eon::MemoryTransferElementWidth::byte,
            eon::NativeRuntimeByteOrder::little_endian,byte.value});
    assert(mode_four_memory.apply(mode_four_image).accepted);
    bool mode_four_returned=false;
    for(unsigned frame=0;frame<1024&&!mode_four_returned;++frame){
        const auto before=mode_four_loop.checkpoint();
        const auto driven=mode_four_loop.drive_descriptor_loop_from_title_library(
            mode_four_memory,title_library,{before.last_sequence+1,256});
        if(!driven.accepted)throw std::runtime_error(
            "Mode-four real-media descriptor drive failed: "+driven.error);
        mode_four_returned=driven.returned;
    }
    const auto mode_four_complete=mode_four_loop.checkpoint();
    std::size_t mode_four_body_returns=0;
    std::size_t mode_four_stride_writes=0;
    std::size_t mode_four_cleared_words=0;
    std::size_t mode_four_planar_writes=0;
    std::map<std::pair<std::uint16_t,std::uint16_t>,std::uint8_t>
        final_mode_four_bytes;
    for(const auto& effect:mode_four_complete.register_effects)
        if(effect.instruction_address==0x1637&&effect.register_name=="DS")
            ++mode_four_body_returns;
    for(const auto& effect:mode_four_complete.memory_effects){
        if(effect.instruction_address==0x15d7){
            assert(effect.offset==0x14dd
                &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word);
            ++mode_four_stride_writes;
            final_mode_four_bytes[{mode_four_complete.child_code_segment,effect.offset}]
                =static_cast<std::uint8_t>(effect.value);
            final_mode_four_bytes[{mode_four_complete.child_code_segment,
                static_cast<std::uint16_t>(effect.offset+1)}]
                =static_cast<std::uint8_t>(effect.value>>8U);
        }else if(effect.instruction_address==0x15e3){
            assert(effect.explicit_segment&&effect.value==0
                &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word);
            ++mode_four_cleared_words;
            final_mode_four_bytes[{effect.segment,effect.offset}]=0;
            final_mode_four_bytes[{effect.segment,
                static_cast<std::uint16_t>(effect.offset+1)}]=0;
        }else if(effect.instruction_address==0x1600){
            assert(effect.explicit_segment&&effect.value!=0
                &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::byte);
            ++mode_four_planar_writes;
            final_mode_four_bytes[{effect.segment,effect.offset}]
                =static_cast<std::uint8_t>(effect.value);
        }
    }
    assert(mode_four_returned
        &&mode_four_complete.state
            ==eon::MillenniumDosTitleInitializationState::descriptor_loop_complete_boundary
        &&mode_four_complete.continuation_address==0x1967
        &&mode_four_body_returns==37
        &&mode_four_stride_writes==mode_four_body_returns
        &&mode_four_cleared_words>mode_four_body_returns
        &&mode_four_planar_writes>0);
    for(const auto& [destination,value]:final_mode_four_bytes)
        assert(mode_four_memory.read_byte({eon::NativeRuntimeAddressSpace::dos_segmented,
            destination.first,destination.second})==value);
    initialization.execute_selected_callee_start(5,0x1bad,0x1ac6);
    const auto mode_one_boundary=initialization.checkpoint();
    assert(mode_one_boundary.state==eon::MillenniumDosTitleInitializationState::
            selected_callee_private_interrupt_result_boundary
        &&mode_one_boundary.last_sequence==5
        &&mode_one_boundary.register_effects.size()==12
        &&mode_one_boundary.register_effects[9].instruction_address==0x1ac6
        &&mode_one_boundary.register_effects[9].register_name=="AX"
        &&mode_one_boundary.register_effects[9].value==4
        &&mode_one_boundary.register_effects[10].instruction_address==0x1ac9
        &&mode_one_boundary.register_effects[10].register_name=="ES"
        &&mode_one_boundary.register_effects[10].value==0x2468
        &&mode_one_boundary.register_effects[11].instruction_address==0x1acb
        &&mode_one_boundary.register_effects[11].register_name=="BX"
        &&mode_one_boundary.register_effects[11].value==0x1ac5
        &&mode_one_boundary.selected_callee_boundary.call_address==0x1ace
        &&mode_one_boundary.selected_callee_boundary.interrupt_address==0x0127
        &&mode_one_boundary.selected_callee_boundary.function==4
        &&mode_one_boundary.selected_callee_boundary.record_segment==0x2468
        &&mode_one_boundary.selected_callee_boundary.record_offset==0x1ac5
        &&!mode_one_boundary.selected_callee_boundary.result_observed);
    initialization.observe_selected_callee_private_interrupt_result(
        {6,0x0127,0x0129,0x1ad1,0xabcd,0x1234});
    const auto mode_one_followup=initialization.checkpoint();
    assert(mode_one_followup.state
        ==eon::MillenniumDosTitleInitializationState::selected_followup_call_boundary
        &&mode_one_followup.selected_callee_observed_ax==0xabcd
        &&mode_one_followup.selected_callee_observed_flags==0x1234
        &&mode_one_followup.selected_followup_call_address==0x1ad1
        &&mode_one_followup.selected_followup_call_target==0x044c
        &&mode_one_followup.selected_callee_boundary.result_observed);
    initialization.execute_selected_followup_start(7,0x1ad1,0x044c);
    const auto mode_one_bios=initialization.checkpoint();
    assert(mode_one_bios.state
        ==eon::MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary
        &&mode_one_bios.last_sequence==7
        &&mode_one_bios.memory_effects.size()==5
        &&mode_one_bios.memory_effects.back().instruction_address==0x044e
        &&mode_one_bios.memory_effects.back().offset==0x0107
        &&mode_one_bios.memory_effects.back().value==1
        &&mode_one_bios.bios_boundary.selected_followup_call_address==0x1ad1
        &&mode_one_bios.bios_boundary.selected_followup_call_target==0x044c
        &&mode_one_bios.bios_boundary.interrupt_address==0x046d
        &&mode_one_bios.bios_boundary.interrupt==0x10
        &&mode_one_bios.bios_boundary.ax==0x1010
        &&mode_one_bios.bios_boundary.bx==0
        &&mode_one_bios.bios_boundary.cx==0
        &&mode_one_bios.bios_boundary.dx_known_mask==0xff00
        &&mode_one_bios.bios_boundary.dx_known_value==0
        &&mode_one_bios.bios_boundary.source_address==0x014c
        &&!mode_one_bios.bios_boundary.result_observed);
    for(std::uint64_t index=0;index<16;++index){
        initialization.observe_bios_palette_result(
            {8+index,0x046d,0x046f,static_cast<std::uint16_t>(0x2000+index),
                static_cast<std::uint16_t>(0x0200+index)},titles);
        const auto step=initialization.checkpoint();
        assert(step.bios_results.size()==index+1);
        if(index<15){
            assert(step.state==eon::MillenniumDosTitleInitializationState::
                    bios_palette_interrupt_boundary
                &&step.bios_boundary.source_address==0x014c+(index+1)*3
                &&step.bios_boundary.bx==index+1
                &&!step.bios_boundary.result_observed);
        }
    }
    const auto mode_one_complete=initialization.checkpoint();
    assert(mode_one_complete.state
        ==eon::MillenniumDosTitleInitializationState::title_main_allocation_call_boundary
        &&mode_one_complete.last_sequence==23
        &&mode_one_complete.bios_results.size()==16
        &&mode_one_complete.memory_effects.size()==6
        &&mode_one_complete.memory_effects.back().instruction_address==0x1ad6
        &&mode_one_complete.memory_effects.back().offset==0x0107
        &&mode_one_complete.memory_effects.back().value==1
        &&mode_one_complete.title_main_call_address==0x1bb8
        &&mode_one_complete.title_main_call_target==0x1b1f);
    initialization.execute_title_main_allocation_start(24,0x1bb8,0x1b1f);
    assert(initialization.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::dos_resize_result_boundary
        &&initialization.checkpoint().dos_boundary.interrupt_address==0x1b26
        &&initialization.checkpoint().dos_boundary.interrupt==0x21
        &&initialization.checkpoint().dos_boundary.service==0x4a
        &&initialization.checkpoint().dos_boundary.ax_known_value==0x4a01
        &&initialization.checkpoint().dos_boundary.bx==0x1000
        &&initialization.checkpoint().dos_boundary.segment==0x2468);
    initialization.observe_dos_memory_result(
        {25,0x1b26,0x1b28,true,0x1203,0x4567,0x0001});
    assert(initialization.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::
            dos_large_allocation_result_boundary
        &&initialization.checkpoint().dos_boundary.interrupt_address==0x1b2d
        &&initialization.checkpoint().dos_boundary.ax_known_value==0x4803
        &&initialization.checkpoint().dos_boundary.bx==0xfa00);
    initialization.observe_dos_memory_result(
        {26,0x1b2d,0x1b2f,false,0x3004,0x5678,0x0202});
    assert(initialization.checkpoint().dos_boundary.interrupt_address==0x1b38
        &&initialization.checkpoint().dos_boundary.service==0x49
        &&initialization.checkpoint().dos_boundary.ax_known_value==0x4904
        &&initialization.checkpoint().dos_boundary.segment==0x3004);
    initialization.observe_dos_memory_result(
        {27,0x1b38,0x1b3a,false,0x0005,0,0x0202});
    assert(initialization.checkpoint().dos_boundary.interrupt_address==0x1b3f
        &&initialization.checkpoint().dos_boundary.ax_known_value==0x4805);
    initialization.observe_dos_memory_result(
        {28,0x1b3f,0x1b41,false,0x4006,0,0x0202});
    assert(initialization.checkpoint().dos_boundary.interrupt_address==0x1b4f
        &&initialization.checkpoint().dos_boundary.bx==0x0fa1
        &&initialization.checkpoint().dos_boundary.ax_known_value==0x4806);
    initialization.observe_dos_memory_result(
        {29,0x1b4f,0x1b51,false,0x5007,0,0x0202});
    const auto allocation_success=initialization.checkpoint();
    assert(allocation_success.state
        ==eon::MillenniumDosTitleInitializationState::dos_file_open_result_boundary
        &&allocation_success.last_sequence==29
        &&allocation_success.dos_results.size()==5
        &&allocation_success.dos_boundary.interrupt_address==0x1af9
        &&allocation_success.dos_boundary.return_address==0x1afb
        &&allocation_success.dos_boundary.service==0x3d
        &&allocation_success.dos_boundary.ax_known_value==0x3d00
        &&allocation_success.dos_boundary.segment==0x2468
        &&allocation_success.dos_boundary.dx==0x0e4e
        &&allocation_success.dos_boundary.source_address==0x0e4e
        &&allocation_success.dos_boundary.source_size==10
        &&allocation_success.memory_effects.size()==9
        &&allocation_success.memory_effects[6].offset==0x1aa2
        &&allocation_success.memory_effects[6].value==0x5678
        &&allocation_success.memory_effects[7].offset==0x010e
        &&allocation_success.memory_effects[7].value==0x4006
        &&allocation_success.memory_effects[8].offset==0x0112
        &&allocation_success.memory_effects[8].value==0x5007);
    auto open_failure=initialization;
    open_failure.observe_dos_file_result(
        {30,0x1af9,0x1afb,true,2,0,0,0,0x0001});
    assert(open_failure.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::dos_file_failure_boundary
        &&open_failure.checkpoint().failure_address==0x05a3
        &&open_failure.checkpoint().dos_file_results.size()==1);
    initialization.observe_dos_file_result(
        {30,0x1af9,0x1afb,false,0x0042,0xabcd,0x1234,0x5678,0x0202});
    const auto seek_boundary=initialization.checkpoint();
    assert(seek_boundary.state
        ==eon::MillenniumDosTitleInitializationState::dos_file_seek_result_boundary
        &&seek_boundary.dos_boundary.interrupt_address==0x1b09
        &&seek_boundary.dos_boundary.return_address==0x1b0b
        &&seek_boundary.dos_boundary.service==0x42
        &&seek_boundary.dos_boundary.ax_known_value==0x4202
        &&seek_boundary.dos_boundary.bx==0x0042
        &&seek_boundary.dos_boundary.cx==0
        &&seek_boundary.dos_boundary.dx==0);
    auto seek_failure=initialization;
    seek_failure.observe_dos_file_result(
        {31,0x1b09,0x1b0b,true,0x0005,0x0042,0,0,0x0001});
    assert(seek_failure.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::dos_file_failure_boundary
        &&seek_failure.checkpoint().failure_address==0x05a3);
    initialization.observe_dos_file_result(
        {31,0x1b09,0x1b0b,false,0x49db,0x0042,0,0,0x0202});
    const auto close_boundary=initialization.checkpoint();
    assert(close_boundary.state
        ==eon::MillenniumDosTitleInitializationState::dos_file_close_result_boundary
        &&close_boundary.dos_boundary.interrupt_address==0x1b12
        &&close_boundary.dos_boundary.return_address==0x1b14
        &&close_boundary.dos_boundary.service==0x3e
        &&close_boundary.dos_boundary.ax_known_value==0x3e00
        &&close_boundary.dos_boundary.bx==0x0042
        &&close_boundary.dos_boundary.cx==0
        &&close_boundary.dos_boundary.dx==0);
    initialization.observe_dos_file_result(
        {32,0x1b12,0x1b14,true,0x0006,0x0042,0,0xbeef,0x0001});
    const auto sized_allocation=initialization.checkpoint();
    assert(sized_allocation.state
        ==eon::MillenniumDosTitleInitializationState::
            dos_file_sized_allocation_result_boundary
        &&sized_allocation.last_sequence==32
        &&sized_allocation.dos_file_results.size()==3
        &&sized_allocation.dos_file_results[0].ax==0x0042
        &&sized_allocation.dos_file_results[1].ax==0x49db
        &&sized_allocation.dos_file_results[1].dx==0
        &&sized_allocation.dos_file_results[2].carry
        &&sized_allocation.dos_boundary.interrupt_address==0x1b64
        &&sized_allocation.dos_boundary.return_address==0x1b66
        &&sized_allocation.dos_boundary.service==0x48
        &&sized_allocation.dos_boundary.ax_known_value==0x489e
        &&sized_allocation.dos_boundary.bx==0x049e
        &&sized_allocation.dos_boundary.cx==0x0004
        &&sized_allocation.dos_boundary.dx==0xbeef
        &&sized_allocation.memory_effects.size()==9);
    // Exercise the mode-one loop with the coordinator's library base,
    // distinct from the mode-two fixture's historical $3000 allocation.
    initialization.observe_dos_memory_result(
        {33,0x1b64,0x1b66,false,0x4fa1,0,0x0202});
    assert(initialization.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::
            dos_single_paragraph_allocation_result_boundary
        &&initialization.checkpoint().dos_boundary.interrupt_address==0x1b74
        &&initialization.checkpoint().dos_boundary.bx==1);
    initialization.observe_dos_memory_result(
        {34,0x1b74,0x1b76,true,0x4000,0,0x0001});
    initialization.observe_dos_memory_result(
        {35,0x1bca,0x1bcc,true,0x5000,0x6000,0x0001});
    initialization.observe_dos_memory_result(
        {36,0x1bd5,0x1bd7,true,0x0007,0,0x0001});
    const auto library_open=initialization.checkpoint();
    assert(library_open.state
        ==eon::MillenniumDosTitleInitializationState::dos_library_open_result_boundary
        &&library_open.dos_boundary.interrupt_address==0x0549
        &&library_open.dos_boundary.service==0x3d
        &&library_open.dos_boundary.ax_known_value==0x3d02
        &&library_open.dos_boundary.source_address==0x0e4e);
    initialization.observe_dos_file_result(
        {37,0x0549,0x054b,false,0x0055,0,0,0,0x0202},title_library);
    assert(initialization.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::dos_library_read_result_boundary
        &&initialization.checkpoint().dos_boundary.interrupt_address==0x057c
        &&initialization.checkpoint().dos_boundary.service==0x3f
        &&initialization.checkpoint().dos_boundary.bx==0x0055
        &&initialization.checkpoint().dos_boundary.cx==0x8000
        &&initialization.checkpoint().dos_boundary.segment==0x4fa1);
    bool oversized_library_read_rejected=false;
    try {
        initialization.observe_dos_file_result(
            {38,0x057c,0x057e,false,0x49dc,0x0055,0x8000,0,0x0202},
            title_library);
    } catch(const std::runtime_error&) { oversized_library_read_rejected=true; }
    assert(oversized_library_read_rejected
        &&initialization.checkpoint().last_sequence==37);
    for(const std::uint16_t prefix : {6U,0x4816U}){
        auto partial_palette=initialization;
        partial_palette.observe_dos_file_result(
            {38,0x057c,0x057e,false,prefix,0x0055,0x8000,0,0x0202},title_library);
        for(std::uint64_t sequence=39;sequence<=46;++sequence)
            partial_palette.observe_dos_file_result(
                {sequence,0x057c,0x057e,false,0,0x0055,0,0,0x0202},title_library);
        partial_palette.observe_dos_file_result(
            {47,0x059e,0x05a0,true,6,0x0055,0,0,0x0001},title_library);
        const auto before=partial_palette.checkpoint();
        rejected=false;
        try{partial_palette.execute_post_relocation(48,title_library);}
        catch(const std::runtime_error&){rejected=true;}
        const auto after=partial_palette.checkpoint();
        assert(rejected&&after.state==before.state&&after.last_sequence==before.last_sequence
            &&after.continuation_address==before.continuation_address
            &&after.memory_effects.size()==before.memory_effects.size()
            &&after.register_effects.size()==before.register_effects.size());
    }
    initialization.observe_dos_file_result(
        {38,0x057c,0x057e,false,0x49db,0x0055,0x8000,0,0x0202},
        title_library);
    for(std::uint64_t sequence=39;sequence<=46;++sequence){
        initialization.observe_dos_file_result(
            {sequence,0x057c,0x057e,false,0,0x0055,0,0,0x0202},
            title_library);
    }
    assert(initialization.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::dos_library_close_result_boundary
        &&initialization.checkpoint().dos_boundary.interrupt_address==0x059e);
    initialization.observe_dos_file_result(
        {47,0x059e,0x05a0,true,6,0x0055,0,0,0x0001},title_library);
    const auto relocation=initialization.checkpoint();
    assert(relocation.state
        ==eon::MillenniumDosTitleInitializationState::library_relocation_complete
        &&relocation.last_sequence==47
        &&relocation.continuation_address==0x0f6b
        &&relocation.dos_file_results.size()==14
        &&relocation.memory_effects.size()==18924
        &&relocation.memory_effects[14].segment==0x4fa1
        &&relocation.memory_effects[14].offset==0
        &&relocation.memory_effects[14].value==0x26
        &&relocation.memory_effects[18921].offset==0x0e5d
        &&relocation.memory_effects[18921].value==0x0026
        &&relocation.memory_effects[18922].offset==0x0e4a
        &&relocation.memory_effects[18922].value==3
        &&relocation.memory_effects[18923].offset==0x0e4c
        &&relocation.memory_effects[18923].value==0x5422);
    auto palette_bad=initialization;
    auto damaged_palette_library=title_library;damaged_palette_library[0x25f9]^=1;
    rejected=false;
    try{palette_bad.execute_post_relocation(48,damaged_palette_library);}
    catch(const std::runtime_error&){rejected=true;}
    assert(rejected&&palette_bad.checkpoint().last_sequence==relocation.last_sequence
        &&palette_bad.checkpoint().memory_effects.size()==relocation.memory_effects.size());
    initialization.execute_post_relocation(48,title_library);
    const auto palette=initialization.checkpoint();
    assert(palette.state==eon::MillenniumDosTitleInitializationState::
            library_palette_bios_interrupt_boundary
        &&palette.last_sequence==48&&palette.continuation_address==0x0fd8
        &&palette.memory_effects.size()==20462
        &&palette.memory_effects[18924].offset==0x0e59
        &&palette.memory_effects[18924].value==6
        &&palette.memory_effects[18925].offset==0x0e5b
        &&palette.memory_effects[18925].value==0x4fa1
        &&palette.memory_effects[18926].offset==0x014c
        &&palette.memory_effects[18926].value==0);
    for(std::size_t i=0;i<768;++i){
        const auto& clear=palette.memory_effects[18926+i];
        const auto& copy=palette.memory_effects[19694+i];
        assert(clear.offset==0x014c+i&&clear.value==0&&clear.instruction_address==0x0f9c);
        assert(copy.offset==0x014c+i&&copy.value==title_library[0x25f9+i]
            &&copy.instruction_address==0x0fc6);
    }
    assert(palette.bios_boundary.ax==0x1012&&palette.bios_boundary.bx==0
        &&palette.bios_boundary.cx==0xff&&palette.bios_boundary.dx_known_value==0x014c
        &&!palette.bios_boundary.result_observed);
    // A detached synthetic return tests only the exact local caller tail.
    auto palette_return=initialization;
    rejected=false;
    try{palette_return.observe_bios_palette_result({49,0x0fd8,0x0fdb,0,0},titles);}
    catch(const std::runtime_error&){rejected=true;}
    assert(rejected&&palette_return.checkpoint().last_sequence==48);
    palette_return.observe_bios_palette_result({49,0x0fd8,0x0fda,0x1234,0x0246},titles);
    assert(palette_return.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_library_setup_call_boundary
        &&palette_return.checkpoint().continuation_address==0x1bef
        &&palette_return.checkpoint().bios_boundary.result_observed);
    eon::MillenniumDosTitleInitializationSession other_mode(titles,0x2468,2);
    other_mode.execute_exact_startup(3,0x1b80,0x1b95,0x0122,0x91);
    other_mode.observe_private_interrupt_result({4,0x0127,0x0129,0x02ff,0});
    assert(other_mode.checkpoint().selected_mode==2
        &&other_mode.checkpoint().selected_call_address==0x1bb2
        &&other_mode.checkpoint().selected_call_target==0x1ada);
    other_mode.execute_selected_callee_start(5,0x1bb2,0x1ada);
    assert(other_mode.checkpoint().state==eon::MillenniumDosTitleInitializationState::
            selected_callee_private_interrupt_result_boundary
        &&other_mode.checkpoint().selected_callee_boundary.call_address==0x1ae2
        &&other_mode.checkpoint().selected_callee_boundary.function==4
        &&other_mode.checkpoint().selected_callee_boundary.record_offset==0x1ac5);
    other_mode.observe_selected_callee_private_interrupt_result(
        {6,0x0127,0x0129,0x1ae5,0x9876,0x0202});
    other_mode.execute_selected_followup_start(7,0x1ae5,0x0487);
    const auto other_bios=other_mode.checkpoint();
    assert(other_bios.state
        ==eon::MillenniumDosTitleInitializationState::bios_palette_interrupt_boundary
        &&other_bios.memory_effects.size()==4
        &&other_bios.selected_callee_observed_ax==0x9876
        &&other_bios.selected_callee_observed_flags==0x0202
        &&other_bios.bios_boundary.selected_followup_call_address==0x1ae5
        &&other_bios.bios_boundary.selected_followup_call_target==0x0487
        &&other_bios.bios_boundary.interrupt_address==0x0497
        &&other_bios.bios_boundary.ax==0x1000
        &&other_bios.bios_boundary.bx==0
        &&other_bios.bios_boundary.cx==0x0010
        &&other_bios.bios_boundary.dx_known_mask==0
        &&other_bios.bios_boundary.source_address==0x0477);
    for(std::uint64_t index=0;index<16;++index){
        other_mode.observe_bios_palette_result(
            {8+index,0x0497,0x0499,static_cast<std::uint16_t>(0x3000+index),
                static_cast<std::uint16_t>(0x0300+index)},titles);
        const auto step=other_mode.checkpoint();
        assert(step.bios_results.size()==index+1);
        if(index<15){
            assert(step.state==eon::MillenniumDosTitleInitializationState::
                    bios_palette_interrupt_boundary
                &&step.bios_boundary.source_address==0x0477+index+1
                &&step.bios_boundary.cx==15-index
                &&!step.bios_boundary.result_observed);
        }
    }
    const auto other_complete=other_mode.checkpoint();
    assert(other_complete.state
        ==eon::MillenniumDosTitleInitializationState::title_main_allocation_call_boundary
        &&other_complete.last_sequence==23
        &&other_complete.bios_results.size()==16
        &&other_complete.memory_effects.size()==5
        &&other_complete.memory_effects.back().instruction_address==0x1af2
        &&other_complete.memory_effects.back().offset==0x010a
        &&other_complete.memory_effects.back().width
            ==eon::MillenniumDosTitleInitializationEffectWidth::word
        &&other_complete.memory_effects.back().value==0xb800
        &&other_complete.title_main_call_address==0x1bb8
        &&other_complete.title_main_call_target==0x1b1f);
    other_mode.execute_title_main_allocation_start(24,0x1bb8,0x1b1f);
    assert(other_mode.checkpoint().dos_boundary.ax_known_value==0x4a00);
    bool inconsistent_carry_rejected=false;
    try {
        other_mode.observe_dos_memory_result(
            {25,0x1b26,0x1b28,true,0,0,0});
    } catch(const std::runtime_error&) { inconsistent_carry_rejected=true; }
    assert(inconsistent_carry_rejected&&other_mode.checkpoint().last_sequence==24
        &&other_mode.checkpoint().dos_results.empty());
    other_mode.observe_dos_memory_result({25,0x1b26,0x1b28,false,0,0,0});
    other_mode.observe_dos_memory_result({26,0x1b2d,0x1b2f,false,0x6000,0x7000,0});
    other_mode.observe_dos_memory_result({27,0x1b38,0x1b3a,false,0,0,0});
    auto other_success=other_mode;
    other_success.observe_dos_memory_result({28,0x1b3f,0x1b41,false,0x4000,0,0});
    other_success.observe_dos_memory_result({29,0x1b4f,0x1b51,false,0x5000,0,0});
    other_success.observe_dos_file_result({30,0x1af9,0x1afb,false,0x42,0,0,0,0});
    other_success.observe_dos_file_result({31,0x1b09,0x1b0b,false,0x49db,0,0,0,0});
    other_success.observe_dos_file_result({32,0x1b12,0x1b14,false,0,0,0,0,0});
    other_success.observe_dos_memory_result({33,0x1b64,0x1b66,false,0x3000,0,0});
    other_success.observe_dos_memory_result({34,0x1b74,0x1b76,false,0x4000,0,0});
    other_success.observe_dos_memory_result({35,0x1bca,0x1bcc,false,0x5000,0x6000,0});
    other_success.observe_dos_memory_result({36,0x1bd5,0x1bd7,false,0,0,0});
    other_success.observe_dos_file_result({37,0x0549,0x054b,false,0x55,0,0,0,0},title_library);
    other_success.observe_dos_file_result({38,0x057c,0x057e,false,0x49db,0,0,0,0},title_library);
    for(std::uint64_t sequence=39;sequence<=46;++sequence)
        other_success.observe_dos_file_result({sequence,0x057c,0x057e,false,0,0,0,0,0},title_library);
    other_success.observe_dos_file_result({47,0x059e,0x05a0,false,0,0,0,0,0},title_library);
    other_success.execute_post_relocation(48,title_library);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::
            post_library_setup_call_boundary
        &&other_success.checkpoint().continuation_address==0x1bef
        &&other_success.checkpoint().memory_effects.size()==18923);
    other_success.execute_post_library_setup(49,0x1bef,0x1aac);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::
            dos_get_vector_zero_result_boundary
        &&other_success.checkpoint().continuation_address==0x10f4
        &&other_success.checkpoint().dos_boundary.interrupt_address==0x10f4
        &&other_success.checkpoint().dos_boundary.service==0x35
        &&other_success.checkpoint().dos_boundary.ax_known_value==0x3500);
    other_success.observe_dos_vector_result({50,0x10f4,0x10f6,0x3500,0x1234,0xabcd,0x0246});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::dos_set_vector_zero_result_boundary
        &&other_success.checkpoint().dos_vector_results.size()==1
        &&other_success.checkpoint().memory_effects[18923].offset==0x10e4
        &&other_success.checkpoint().memory_effects[18923].value==0x1234
        &&other_success.checkpoint().memory_effects[18924].offset==0x10e6
        &&other_success.checkpoint().memory_effects[18924].value==0xabcd
        &&other_success.checkpoint().dos_boundary.interrupt_address==0x1106
        &&other_success.checkpoint().dos_boundary.service==0x25
        &&other_success.checkpoint().dos_boundary.dx==0x1124);
    const auto vector_write_effect_count=other_success.checkpoint().memory_effects.size();
    other_success.observe_dos_vector_result({51,0x1106,0x1108,0x9999,0x2222,0x3333,0x0247});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::dos_get_vector_four_result_boundary
        &&other_success.checkpoint().dos_vector_results.size()==2
        &&other_success.checkpoint().dos_vector_results.back().flags==0x0247
        &&other_success.checkpoint().memory_effects.size()==vector_write_effect_count
        &&other_success.checkpoint().dos_boundary.interrupt_address==0x110b
        &&other_success.checkpoint().dos_boundary.ax_known_value==0x3504);
    other_success.observe_dos_vector_result({52,0x110b,0x110d,0x3504,0x5678,0xcdef,0x0202});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::dos_set_vector_four_result_boundary
        &&other_success.checkpoint().dos_vector_results.size()==3
        &&other_success.checkpoint().memory_effects[18925].offset==0x10e8
        &&other_success.checkpoint().memory_effects[18925].value==0x5678
        &&other_success.checkpoint().memory_effects[18926].offset==0x10ea
        &&other_success.checkpoint().memory_effects[18926].value==0xcdef
        &&other_success.checkpoint().dos_boundary.interrupt_address==0x111d
        &&other_success.checkpoint().dos_boundary.ax_known_value==0x2504
        &&other_success.checkpoint().dos_boundary.dx==0x1124);
    const auto saved_vector_effect_count=other_success.checkpoint().memory_effects.size();
    other_success.observe_dos_vector_result({53,0x111d,0x111f,0x7777,0x9a9b,0x8888,0x0246});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::bios_int15_first_result_boundary
        &&other_success.checkpoint().dos_vector_results.size()==4
        &&other_success.checkpoint().dos_vector_results.back().ax==0x7777
        &&other_success.checkpoint().dos_vector_results.back().flags==0x0246
        &&other_success.checkpoint().memory_effects.size()==saved_vector_effect_count
        &&other_success.checkpoint().setup_bios_boundary.interrupt_address==0x1ab9
        &&other_success.checkpoint().setup_bios_boundary.interrupt==0x15
        &&other_success.checkpoint().setup_bios_boundary.ax_known_mask==0xffff
        &&other_success.checkpoint().setup_bios_boundary.ax_known_value==0x011b
        &&other_success.checkpoint().setup_bios_boundary.bx_known_mask==0xffff
        &&other_success.checkpoint().setup_bios_boundary.bx_known_value==0x9a46);
    other_success.observe_setup_bios_result({54,0x1ab9,0x1abb,0xdead,0x7654,0x0247});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::bios_int15_second_result_boundary
        &&other_success.checkpoint().setup_bios_results.size()==1
        &&other_success.checkpoint().setup_bios_results[0].ax==0xdead
        &&other_success.checkpoint().setup_bios_results[0].flags==0x0247
        &&other_success.checkpoint().setup_bios_boundary.interrupt_address==0x1ac1
        &&other_success.checkpoint().setup_bios_boundary.ax_known_value==0x011c
        &&other_success.checkpoint().setup_bios_boundary.bx_known_value==0x7646);
    other_success.observe_setup_bios_result({55,0x1ac1,0x1ac3,0xbeef,0x1357,0x0203});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_library_next_setup_call_boundary
        &&other_success.checkpoint().last_sequence==55
        &&other_success.checkpoint().continuation_address==0x1bf2
        &&other_success.checkpoint().setup_bios_results.size()==2
        &&other_success.checkpoint().setup_bios_results.back().ax==0xbeef
        &&other_success.checkpoint().setup_bios_results.back().bx==0x1357
        &&other_success.checkpoint().setup_bios_results.back().flags==0x0203);
    other_success.execute_next_setup(56,0x1bf2,0x11a7);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_library_followup_call_boundary
        &&other_success.checkpoint().continuation_address==0x1bf5
        &&other_success.checkpoint().memory_effects[18927].offset==0x118d
        &&other_success.checkpoint().memory_effects[18928].offset==0x1181
        &&other_success.checkpoint().memory_effects[18929].value==0x0444
        &&other_success.checkpoint().memory_effects[18930].value==0x1178);
    other_success.execute_followup_setup(57,0x1bf5,0x114e);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::timer_vector_far_read_boundary
        &&other_success.checkpoint().continuation_address==0x115d
        &&other_success.checkpoint().far_read_boundary.instruction_address==0x115d
        &&other_success.checkpoint().far_read_boundary.source_segment==0
        &&other_success.checkpoint().far_read_boundary.source_offset==0x0070
        &&other_success.checkpoint().far_read_boundary.word_count==2
        &&other_success.checkpoint().far_read_boundary.destination_segment==0x2468
        &&other_success.checkpoint().far_read_boundary.destination_offset==0x10dc);
    other_success.observe_far_words({58,0x115d,0,0x0070,0xaaaa,0xbbbb});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_vector_hook_call_boundary
        &&other_success.checkpoint().continuation_address==0x1bf8
        &&other_success.checkpoint().far_word_observations.size()==1
        &&other_success.checkpoint().memory_effects[18931].value==0xaaaa
        &&other_success.checkpoint().memory_effects[18932].value==0xbbbb
        &&other_success.checkpoint().memory_effects[18933].explicit_segment
        &&other_success.checkpoint().memory_effects[18933].segment==0
        &&other_success.checkpoint().memory_effects[18933].offset==0x0070
        &&other_success.checkpoint().memory_effects[18933].value==0x11d8
        &&other_success.checkpoint().memory_effects[18934].value==0x2468
        &&other_success.checkpoint().memory_effects[18935].offset==0x112c
        &&other_success.checkpoint().memory_effects[18935].value==1);
    other_success.execute_video_hook_setup(59,0x1bf8,0x12a0);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::video_vector_far_read_boundary
        &&other_success.checkpoint().continuation_address==0x12ad
        &&other_success.checkpoint().far_read_boundary.instruction_address==0x12ad
        &&other_success.checkpoint().far_read_boundary.source_segment==0
        &&other_success.checkpoint().far_read_boundary.source_offset==0x0024
        &&other_success.checkpoint().far_read_boundary.word_count==2
        &&other_success.checkpoint().far_read_boundary.destination_offset==0x1266);
    other_success.observe_far_words({60,0x12ad,0,0x0024,0xcccc,0xdddd});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_video_hook_mode_call_boundary
        &&other_success.checkpoint().continuation_address==0x1c02
        &&other_success.checkpoint().far_word_observations.size()==2
        &&other_success.checkpoint().memory_effects[18936].offset==0x1266
        &&other_success.checkpoint().memory_effects[18936].value==0xcccc
        &&other_success.checkpoint().memory_effects[18937].offset==0x1268
        &&other_success.checkpoint().memory_effects[18937].value==0xdddd
        &&other_success.checkpoint().memory_effects[18938].explicit_segment
        &&other_success.checkpoint().memory_effects[18938].segment==0
        &&other_success.checkpoint().memory_effects[18938].offset==0x0024
        &&other_success.checkpoint().memory_effects[18938].value==0x126a
        &&other_success.checkpoint().memory_effects[18939].explicit_segment
        &&other_success.checkpoint().memory_effects[18939].offset==0x0026
        &&other_success.checkpoint().memory_effects[18939].value==0x2468);
    other_success.execute_post_video_mode_call(61,0x1c02,0x1ada);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::selected_callee_private_interrupt_result_boundary
        &&other_success.checkpoint().continuation_address==0x0127
        &&other_success.checkpoint().selected_callee_boundary.call_address==0x1ae2);
    other_success.observe_selected_callee_private_interrupt_result(
        {62,0x0127,0x0129,0x1ae5,0x4444,0x0202});
    other_success.execute_selected_followup_start(63,0x1ae5,0x0487);
    for(std::uint64_t sequence=64;sequence<80;++sequence)
        other_success.observe_bios_palette_result(
            {sequence,0x0497,0x0499,0x1000,0x0202},titles);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_video_setup_call_boundary
        &&other_success.checkpoint().last_sequence==79
        &&other_success.checkpoint().continuation_address==0x1c0e
        &&other_success.checkpoint().memory_effects.size()==18941
        &&other_success.checkpoint().memory_effects.back().offset==0x010a
        &&other_success.checkpoint().memory_effects.back().value==0xb800);
    other_success.execute_post_video_setup(80,0x1c0e,0x135e);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_video_graphics_call_boundary
        &&other_success.checkpoint().continuation_address==0x1c11
        &&other_success.checkpoint().memory_effects.size()==18944
        &&other_success.checkpoint().memory_effects[18941].offset==0x1341
        &&other_success.checkpoint().memory_effects[18941].value==0
        &&other_success.checkpoint().memory_effects[18942].offset==0x1343
        &&other_success.checkpoint().memory_effects[18942].value==0x5000
        &&other_success.checkpoint().memory_effects[18943].offset==0x134b
        &&other_success.checkpoint().memory_effects[18943].value==0x2468);
    bool detached_post_video_setup_rejected=false;
    try {
        other_success.execute_post_video_setup(81,0x1c0e,0x135f);
    } catch(const std::runtime_error&) { detached_post_video_setup_rejected=true; }
    assert(detached_post_video_setup_rejected
        &&other_success.checkpoint().memory_effects.size()==18944);
    auto detached_graphics=other_success;
    bool detached_graphics_rejected=false;
    try {
        detached_graphics.execute_post_video_graphics_call(81,0x1c11,0x0ff4);
    } catch(const std::runtime_error&) { detached_graphics_rejected=true; }
    assert(detached_graphics_rejected
        &&detached_graphics.checkpoint().memory_effects.size()==18944);
    other_success.execute_post_video_graphics_call(81,0x1c11,0x0ff3);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_video_private_interrupt_result_boundary
        &&other_success.checkpoint().continuation_address==0x0127
        &&other_success.checkpoint().boundary.call_address==0x1000
        &&other_success.checkpoint().boundary.function==0x0019
        &&other_success.checkpoint().boundary.record_offset==0x0fe9
        &&other_success.checkpoint().memory_effects.size()==18945
        &&other_success.checkpoint().memory_effects.back().offset==0x0ff1
        &&other_success.checkpoint().memory_effects.back().value==0x2468);
    other_success.observe_private_interrupt_result({82,0x0127,0x0129,0xabcd,0x0246});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_video_followup_call_boundary
        &&other_success.checkpoint().continuation_address==0x1c17
        &&other_success.checkpoint().post_video_observed_ax==0xabcd
        &&other_success.checkpoint().post_video_observed_flags==0x0246
        &&other_success.checkpoint().observed_ax==0x02ff);
    other_success.execute_post_video_followup(83,0x1c17,0x1725);
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_descriptor_far_read_boundary
        &&other_success.checkpoint().continuation_address==0x13aa
        &&other_success.checkpoint().far_read_boundary.instruction_address==0x13aa
        &&other_success.checkpoint().far_read_boundary.word_count==2
        &&other_success.checkpoint().far_read_boundary.source_segment==0x3481
        &&other_success.checkpoint().far_read_boundary.source_offset==0x0003
        &&other_success.checkpoint().far_read_boundary.destination_offset==0x138c);
    auto contradictory_descriptor=other_success;
    bool contradictory_descriptor_rejected=false;
    try {
        contradictory_descriptor.observe_far_words({84,0x13aa,0x3481,0x0003,7,0});
    } catch(const std::runtime_error&) { contradictory_descriptor_rejected=true; }
    assert(contradictory_descriptor_rejected
        &&contradictory_descriptor.checkpoint().far_word_observations.size()==2
        &&contradictory_descriptor.checkpoint().memory_effects.size()==18945);
    other_success.observe_far_words({84,0x13aa,0x3481,0x0003,6,0});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_word_read_boundary
        &&other_success.checkpoint().continuation_address==0x13cd
        &&other_success.checkpoint().far_read_boundary.source_segment==0x3000
        &&other_success.checkpoint().far_read_boundary.source_offset==0x001e
        &&other_success.checkpoint().far_read_boundary.word_count==1
        &&other_success.checkpoint().memory_effects.size()==18947
        &&other_success.checkpoint().memory_effects[18945].offset==0x138c
        &&other_success.checkpoint().memory_effects[18945].value==6
        &&other_success.checkpoint().memory_effects[18946].offset==0x138e
        &&other_success.checkpoint().memory_effects[18946].value==0x3000);
    auto contradictory_record=other_success;
    bool contradictory_record_rejected=false;
    try { contradictory_record.observe_far_word({85,0x13cd,0x3000,0x001e,0x0141}); }
    catch(const std::runtime_error&) { contradictory_record_rejected=true; }
    assert(contradictory_record_rejected
        &&contradictory_record.checkpoint().far_single_word_observations.empty());
    other_success.observe_far_word({85,0x13cd,0x3000,0x001e,0x0140});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_second_word_read_boundary
        &&other_success.checkpoint().continuation_address==0x13d0
        &&other_success.checkpoint().far_single_word_observations.size()==1
        &&other_success.checkpoint().far_single_word_observations[0].word==0x0140
        &&other_success.checkpoint().far_read_boundary.source_segment==0x3000
        &&other_success.checkpoint().far_read_boundary.source_offset==0x001c
        &&other_success.checkpoint().far_read_boundary.word_count==1);
    auto contradictory_second_record=other_success;
    bool contradictory_second_record_rejected=false;
    try { contradictory_second_record.observe_far_word({86,0x13d0,0x3000,0x001c,0x00c9}); }
    catch(const std::runtime_error&) { contradictory_second_record_rejected=true; }
    assert(contradictory_second_record_rejected
        &&contradictory_second_record.checkpoint().far_single_word_observations.size()==1);
    other_success.observe_far_word({86,0x13d0,0x3000,0x001c,0x00c8});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_third_word_read_boundary
        &&other_success.checkpoint().continuation_address==0x13e2
        &&other_success.checkpoint().far_single_word_observations.size()==2
        &&other_success.checkpoint().far_read_boundary.source_offset==0x001a
        &&other_success.checkpoint().memory_effects.size()==18950
        &&other_success.checkpoint().memory_effects[18947].offset==0x1357
        &&other_success.checkpoint().memory_effects[18947].value==0x00c8
        &&other_success.checkpoint().memory_effects[18948].value==0x0140
        &&other_success.checkpoint().memory_effects[18949].value==0xfa00);
    auto contradictory_third_record=other_success;
    bool contradictory_third_record_rejected=false;
    try { contradictory_third_record.observe_far_word({87,0x13e2,0x3000,0x001a,1}); }
    catch(const std::runtime_error&) { contradictory_third_record_rejected=true; }
    assert(contradictory_third_record_rejected
        &&contradictory_third_record.checkpoint().far_single_word_observations.size()==2);
    other_success.observe_far_word({87,0x13e2,0x3000,0x001a,0});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_byte_read_boundary
        &&other_success.checkpoint().continuation_address==0x13e9
        &&other_success.checkpoint().far_single_word_observations.size()==3
        &&other_success.checkpoint().far_byte_boundary.instruction_address==0x13e9
        &&other_success.checkpoint().far_byte_boundary.source_segment==0x3000
        &&other_success.checkpoint().far_byte_boundary.source_offset==0x0007
        &&other_success.checkpoint().far_byte_boundary.destination_offset==0x1389
        &&other_success.checkpoint().memory_effects.size()==18951
        &&other_success.checkpoint().memory_effects.back().offset==0x138a
        &&other_success.checkpoint().memory_effects.back().value==0xfa00);
    auto contradictory_first_byte=other_success;
    bool contradictory_first_byte_rejected=false;
    try { contradictory_first_byte.observe_far_byte({88,0x13e9,0x3000,0x0007,0x22}); }
    catch(const std::runtime_error&) { contradictory_first_byte_rejected=true; }
    assert(contradictory_first_byte_rejected
        &&contradictory_first_byte.checkpoint().far_byte_observations.empty()
        &&contradictory_first_byte.checkpoint().memory_effects.size()==18951);
    other_success.observe_far_byte({88,0x13e9,0x3000,0x0007,0x23});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_second_byte_read_boundary
        &&other_success.checkpoint().continuation_address==0x13f2
        &&other_success.checkpoint().far_byte_observations.size()==1
        &&other_success.checkpoint().far_byte_observations[0].byte==0x23
        &&other_success.checkpoint().far_byte_boundary.instruction_address==0x13f2
        &&other_success.checkpoint().far_byte_boundary.source_segment==0x3000
        &&other_success.checkpoint().far_byte_boundary.source_offset==0x000a
        &&other_success.checkpoint().memory_effects.size()==18952
        &&other_success.checkpoint().memory_effects.back().offset==0x1389
        &&other_success.checkpoint().memory_effects.back().value==0x24);
    auto contradictory_second_byte=other_success;
    contradictory_second_byte.observe_far_byte({89,0x13f2,0x3000,0x000a,1});
    assert(contradictory_second_byte.checkpoint().state
            ==eon::MillenniumDosTitleInitializationState::graphics_record_payload_codec_boundary
        &&contradictory_second_byte.checkpoint().continuation_address==0x1406
        &&contradictory_second_byte.checkpoint().far_byte_observations.size()==2
        &&contradictory_second_byte.checkpoint().memory_effects.size()==18953);
    other_success.observe_far_byte({89,0x13f2,0x3000,0x000a,0});
    assert(other_success.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_private_interrupt_result_boundary
        &&other_success.checkpoint().continuation_address==0x0127
        &&other_success.checkpoint().far_byte_observations.size()==2
        &&other_success.checkpoint().boundary.call_address==0x1764
        &&other_success.checkpoint().boundary.function==6
        &&other_success.checkpoint().boundary.record_offset==0x1349
        &&other_success.checkpoint().memory_effects.size()==18957
        &&other_success.checkpoint().memory_effects[18952].offset==0x1388
        &&other_success.checkpoint().memory_effects[18953].offset==0x1351
        &&other_success.checkpoint().memory_effects[18955].value==0x00c8
        &&other_success.checkpoint().memory_effects[18956].value==0x0140);
    auto detached_graphics_result=other_success;
    bool detached_graphics_result_rejected=false;
    try { detached_graphics_result.observe_private_interrupt_result(
        {90,0x0127,0x012a,0x1357,0x0246}); }
    catch(const std::runtime_error&) { detached_graphics_result_rejected=true; }
    assert(detached_graphics_result_rejected
        &&detached_graphics_result.checkpoint().state==eon::MillenniumDosTitleInitializationState::graphics_record_private_interrupt_result_boundary
        &&detached_graphics_result.checkpoint().memory_effects.size()==18957);
    other_success.observe_private_interrupt_result(
        {90,0x0127,0x0129,0x1357,0x0246});
    const auto post_descriptor=other_success.checkpoint();
    assert(post_descriptor.state==eon::MillenniumDosTitleInitializationState::post_descriptor_private_interrupt_result_boundary
        &&post_descriptor.last_sequence==90
        &&post_descriptor.graphics_record_observed_ax==0x1357
        &&post_descriptor.graphics_record_observed_flags==0x0246
        &&post_descriptor.continuation_address==0x0127
        &&post_descriptor.boundary.call_address==0x1011
        &&post_descriptor.boundary.wrapper_address==0x0122
        &&post_descriptor.boundary.interrupt_address==0x0127
        &&post_descriptor.boundary.function==0x001a
        &&post_descriptor.boundary.record_segment==0x2468
        &&post_descriptor.boundary.record_offset==0x0fdf
        &&!post_descriptor.boundary.result_observed
        &&post_descriptor.memory_effects.size()==18958
        &&post_descriptor.memory_effects.back().instruction_address==0x100b
        &&post_descriptor.memory_effects.back().offset==0x0fe7
        &&post_descriptor.memory_effects.back().value==0x2468);
    bool duplicate_graphics_result_rejected=false;
    try { other_success.observe_private_interrupt_result(
        {91,0x0127,0x0129,0,0}); }
    catch(const std::runtime_error&) { duplicate_graphics_result_rejected=true; }
    assert(duplicate_graphics_result_rejected
        &&other_success.checkpoint().last_sequence==90
        &&other_success.checkpoint().memory_effects.size()==18958);
    auto incomplete_function_001a=other_success;
    bool incomplete_function_001a_rejected=false;
    try { incomplete_function_001a.observe_private_interrupt_result(
        {91,0x0127,0x0129,0xbeef,0x0202,0x2468,0x0fdf,{0,0,0}}); }
    catch(const std::runtime_error&) { incomplete_function_001a_rejected=true; }
    assert(incomplete_function_001a_rejected
        &&incomplete_function_001a.checkpoint().state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_private_interrupt_result_boundary
        &&incomplete_function_001a.checkpoint().memory_effects.size()==18958);
    const std::vector<std::uint8_t> observed_function_001a_record{
        0x10,0x20,0x30,0x40,0x50,0x60,0x70,0x80,0x68,0x24};
    // Explicitly synthetic external returns exercise the mode-one caller;
    // all subsequent loop operands come from the genuine hash-bound leaf.
    auto mode_one_loop=palette_return;
    const auto step=[&](){return mode_one_loop.checkpoint().last_sequence+1;};
    mode_one_loop.execute_post_library_setup(step(),0x1bef,0x1aac);
    mode_one_loop.observe_dos_vector_result({step(),0x10f4,0x10f6,0,0x1234,0xabcd,0});
    mode_one_loop.observe_dos_vector_result({step(),0x1106,0x1108,0,0,0,0});
    mode_one_loop.observe_dos_vector_result({step(),0x110b,0x110d,0,0x5678,0xcdef,0});
    mode_one_loop.observe_dos_vector_result({step(),0x111d,0x111f,0,0,0,0});
    mode_one_loop.observe_setup_bios_result({step(),0x1ab9,0x1abb,0,0,0});
    mode_one_loop.observe_setup_bios_result({step(),0x1ac1,0x1ac3,0,0,0});
    mode_one_loop.execute_next_setup(step(),0x1bf2,0x11a7);
    mode_one_loop.execute_followup_setup(step(),0x1bf5,0x114e);
    mode_one_loop.observe_far_words({step(),0x115d,0,0x70,0,0});
    mode_one_loop.execute_video_hook_setup(step(),0x1bf8,0x12a0);
    mode_one_loop.observe_far_words({step(),0x12ad,0,0x24,0,0});
    assert(mode_one_loop.checkpoint().continuation_address==0x1c07);
    mode_one_loop.execute_post_video_mode_call(step(),0x1c07,0x1ac6);
    mode_one_loop.observe_selected_callee_private_interrupt_result({step(),0x0127,0x0129,0x1ad1,0,0});
    mode_one_loop.execute_selected_followup_start(step(),0x1ad1,0x044c);
    for(unsigned index=0;index<16;++index){
        const auto boundary=mode_one_loop.checkpoint();
        assert(boundary.continuation_address==0x046d
            &&boundary.bios_boundary.cx==static_cast<std::uint16_t>(
                (title_library[0x25f9+index*3+1]<<8U)|title_library[0x25f9+index*3+2])
            &&boundary.bios_boundary.dx_known_value==static_cast<std::uint16_t>(title_library[0x25f9+index*3]<<8U));
        mode_one_loop.observe_bios_palette_result({step(),0x046d,0x046f,0,0},titles);
    }
    mode_one_loop.execute_post_video_setup(step(),0x1c0e,0x135e);
    mode_one_loop.execute_post_video_graphics_call(step(),0x1c11,0x0ff3);
    mode_one_loop.observe_private_interrupt_result({step(),0x0127,0x0129,0,0});
    mode_one_loop.execute_post_video_followup(step(),0x1c17,0x1725);
    mode_one_loop.observe_far_words({step(),0x13aa,0x5422,3,6,0});
    mode_one_loop.observe_far_word({step(),0x13cd,0x4fa1,0x1e,0x0140});
    mode_one_loop.observe_far_word({step(),0x13d0,0x4fa1,0x1c,0x00c8});
    mode_one_loop.observe_far_word({step(),0x13e2,0x4fa1,0x1a,0});
    mode_one_loop.observe_far_byte({step(),0x13e9,0x4fa1,7,0x23});
    mode_one_loop.observe_far_byte({step(),0x13f2,0x4fa1,10,0});
    mode_one_loop.observe_private_interrupt_result({step(),0x0127,0x0129,0,0});
    mode_one_loop.observe_private_interrupt_result({step(),0x0127,0x0129,0,0,0x2468,0x0fdf,
        observed_function_001a_record});
    eon::NativeRuntimeMemory mode_one_memory;
    bool mode_one_finished=false;
    bool mode_one_resume_checked=false;
    for(unsigned frame=0;frame<1024&&!mode_one_finished;++frame){
        if(!mode_one_resume_checked&&mode_one_loop.checkpoint().state
            ==eon::MillenniumDosTitleInitializationState::descriptor_mode_one_translation_boundary){
            auto missing=mode_one_loop;
            eon::NativeRuntimeMemory empty_memory;
            const auto before=missing.checkpoint();
            const auto failed=missing.drive_descriptor_loop_from_title_library(
                empty_memory,title_library,{before.last_sequence+1,1});
            assert(!failed.accepted&&failed.observation_count==0
                &&missing.checkpoint().last_sequence==before.last_sequence
                &&missing.checkpoint().memory_effects.size()==before.memory_effects.size()
                &&empty_memory.revision()==0);
            auto split=mode_one_loop;auto split_memory=mode_one_memory;
            auto paired=mode_one_loop;auto paired_memory=mode_one_memory;
            for(unsigned index=0;index<2;++index){
                const auto single=split.drive_descriptor_loop_from_title_library(split_memory,
                    title_library,{split.checkpoint().last_sequence+1,1});
                assert(single.accepted&&single.observation_count==1);
            }
            const auto pair=paired.drive_descriptor_loop_from_title_library(paired_memory,
                title_library,{before.last_sequence+1,2});
            assert(pair.accepted&&split_memory.checkpoint().checksum==paired_memory.checkpoint().checksum
                &&split.checkpoint().last_sequence==paired.checkpoint().last_sequence
                &&split.checkpoint().continuation_address==paired.checkpoint().continuation_address);
            mode_one_resume_checked=true;
        }
        const auto result=mode_one_loop.drive_descriptor_loop_from_title_library(
            mode_one_memory,title_library,{step(),mode_one_resume_checked ? 256U : 1U});
        if(!result.accepted)throw std::runtime_error(result.error);
        mode_one_finished=result.returned;
    }
    assert(mode_one_finished&&mode_one_resume_checked
        &&mode_one_loop.checkpoint().continuation_address==0x1967);
    std::size_t translated_count=0;
    std::uint16_t admitted_mode_one_segment=0;
    for(const auto& effect:mode_one_loop.checkpoint().memory_effects)
        if(!effect.explicit_segment&&effect.segment==0&&effect.offset==0x010e
            &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word)
            admitted_mode_one_segment=effect.value;
    assert(admitted_mode_one_segment!=0);
    std::map<std::uint16_t,std::uint8_t> decoded_mode_one;
    for(const auto& effect:mode_one_loop.checkpoint().memory_effects){
        if(effect.instruction_address==0x14d5){
            assert(effect.explicit_segment&&effect.segment==admitted_mode_one_segment);
            const auto directory=0x4813U+12U*(effect.offset/368U);
            const auto record=static_cast<std::size_t>(title_library[directory]
                |title_library[directory+1]<<8U);
            const auto delta=static_cast<std::size_t>(title_library[record+26]
                |title_library[record+27]<<8U);
            const auto table=record+delta+28U+((title_library[record]&1U)?768U:0U);
            assert(decoded_mode_one.contains(effect.offset)
                &&effect.value==title_library[table+decoded_mode_one.at(effect.offset)]);
            ++translated_count;
        }
        if(effect.explicit_segment&&effect.segment==admitted_mode_one_segment){
            decoded_mode_one[effect.offset]=static_cast<std::uint8_t>(effect.value);
            if(effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word)
                decoded_mode_one[static_cast<std::uint16_t>(effect.offset+1)]=static_cast<std::uint8_t>(effect.value>>8U);
        }
    }
    assert(translated_count==37U*368U);
    other_success.observe_private_interrupt_result(
        {91,0x0127,0x0129,0xbeef,0x0202,0x2468,0x0fdf,
            observed_function_001a_record});
    const auto first_title_loop=other_success.checkpoint();
    assert(first_title_loop.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
        &&first_title_loop.last_sequence==91
        &&first_title_loop.post_descriptor_observed_ax==0xbeef
        &&first_title_loop.post_descriptor_observed_flags==0x0202
        &&first_title_loop.post_descriptor_observed_record
            ==observed_function_001a_record
        &&first_title_loop.boundary.result_observed
        &&first_title_loop.continuation_address==0x13aa
        &&first_title_loop.far_read_boundary.instruction_address==0x13aa
        &&first_title_loop.far_read_boundary.source_segment==0x3481
        &&first_title_loop.far_read_boundary.source_offset==0x000f
        &&first_title_loop.far_read_boundary.word_count==2
        &&first_title_loop.far_read_boundary.destination_segment==0x2468
        &&first_title_loop.far_read_boundary.destination_offset==0x138c
        &&first_title_loop.memory_effects.size()==18970
        &&first_title_loop.memory_effects[18958].offset==0x0fdf
        &&first_title_loop.memory_effects[18958].value==0x10
        &&first_title_loop.memory_effects[18967].offset==0x0fe8
        &&first_title_loop.memory_effects[18967].value==0x24
        &&first_title_loop.memory_effects[18968].offset==0x010c
        &&first_title_loop.memory_effects[18968].value==0x0170
        &&first_title_loop.memory_effects[18969].offset==0x0110
        &&first_title_loop.memory_effects[18969].value==0x0170);
    auto contradictory_first_loop_descriptor=other_success;
    // Start only at the real first directory read. No decoded source bytes
    // or lookup aliases are supplied by this complete-loop regression.
    std::vector<eon::MillenniumDosTitleInitializationMemoryEffect> complete_loop_effects;
    std::size_t complete_loop_observations=0;
    for(const std::size_t quantum : {256U,128U}){
        auto whole_loop=other_success;
        eon::NativeRuntimeMemory whole_memory;
        eon::NativeRuntimeEffectBatch image_batch{"whole-title-image",true,{}};
        for(const auto& byte : child.image_effects())
            image_batch.effects.push_back({image_batch.effects.size()+1,
                {eon::NativeRuntimeAddressSpace::dos_segmented,
                    first_title_loop.child_code_segment,byte.offset},
                eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian,byte.value});
        assert(whole_memory.apply(image_batch).accepted);
        std::size_t observations=0;
        bool returned=false;
        for(unsigned frame=0;frame<1024&&!returned;++frame){
            const auto before=whole_loop.checkpoint();
            const auto driven=whole_loop.drive_descriptor_loop_from_title_library(
                whole_memory,title_library,{before.last_sequence+1,quantum});
            if(!driven.accepted)throw std::runtime_error(driven.error);
            assert(driven.observation_count>0&&driven.observation_count<=quantum);
            observations+=driven.observation_count;returned=driven.returned;
        }
        const auto completed=whole_loop.checkpoint();
        assert(returned&&!whole_loop.descriptor_loop_can_drive()
            &&completed.state==eon::MillenniumDosTitleInitializationState::descriptor_loop_complete_boundary
            &&completed.continuation_address==0x1967);
        std::size_t output_bytes=0,clear_words=0;
        for(std::size_t i=first_title_loop.memory_effects.size();i<completed.memory_effects.size();++i){
            const auto& effect=completed.memory_effects[i];
            if(effect.instruction_address==0x16db){
                assert(effect.explicit_segment&&effect.segment==0x5000);
                ++output_bytes;
            }
            if(effect.instruction_address==0x16a6){
                assert(effect.explicit_segment&&effect.segment==0x5000&&effect.value==0);
                ++clear_words;
            }
        }
        assert(output_bytes==37U*184U&&clear_words==37U*92U);
        if(complete_loop_effects.empty()){
            complete_loop_effects=completed.memory_effects;
            complete_loop_observations=observations;
        }else{
            assert(observations==complete_loop_observations
                &&completed.memory_effects.size()==complete_loop_effects.size());
            for(std::size_t i=0;i<complete_loop_effects.size();++i){
                const auto& a=complete_loop_effects[i];const auto& b=completed.memory_effects[i];
                assert(a.instruction_address==b.instruction_address&&a.offset==b.offset
                    &&a.value==b.value&&a.width==b.width&&a.segment==b.segment
                    &&a.explicit_segment==b.explicit_segment);
            }
        }
        const auto caller_memory=whole_memory.checkpoint();
        auto wrong_sequence=whole_loop;
        rejected=false;
        try { wrong_sequence.advance_owned_descriptor_loop_caller(
            completed.last_sequence+2,whole_memory); }
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&wrong_sequence.checkpoint().last_sequence==completed.last_sequence);
        for(const bool only_low : {false,true}){
            auto missing=whole_loop;
            eon::NativeRuntimeMemory incomplete;
            if(only_low)assert(incomplete.apply({"only-low",true,{{1,
                {eon::NativeRuntimeAddressSpace::dos_segmented,completed.child_code_segment,0x1896},
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,10}}}).accepted);
            rejected=false;
            try{missing.advance_owned_descriptor_loop_caller(completed.last_sequence+1,incomplete);}
            catch(const std::runtime_error&){rejected=true;}
            assert(rejected&&missing.checkpoint().state==completed.state
                &&missing.checkpoint().last_sequence==completed.last_sequence
                &&missing.checkpoint().register_effects.size()==completed.register_effects.size());
        }
        whole_loop.advance_owned_descriptor_loop_caller(completed.last_sequence+1,whole_memory);
        const auto waiting=whole_loop.checkpoint();
        assert(waiting.state==eon::MillenniumDosTitleInitializationState::descriptor_loop_wait_private_interrupt_boundary
            &&waiting.continuation_address==0x0127&&waiting.boundary.call_address==0x1937
            &&waiting.boundary.function==0x0013&&waiting.boundary.interrupt==0x91
            &&waiting.boundary.record_segment==0&&waiting.boundary.record_offset==0
            &&!waiting.boundary.result_observed&&!waiting.boundary.stack_storage_modeled);
        assert(waiting.register_effects[completed.register_effects.size()].value==10
            &&waiting.register_effects[completed.register_effects.size()+1].value==5);
        assert(whole_memory.checkpoint().checksum==caller_memory.checksum
            &&whole_memory.checkpoint().applied_batch_count==caller_memory.applied_batch_count);
        rejected=false;
        try{whole_loop.observe_private_interrupt_result({waiting.last_sequence+1,0x0127,0x0129,0,0});}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&whole_loop.checkpoint().last_sequence==waiting.last_sequence);
        auto eon_retrace_loop=whole_loop;
        eon::MillenniumDosTitleEgaRetraceEonResult eon_retrace;
        eon_retrace.generation=7;
        eon_retrace.host_vblank_tick=3;
        eon_retrace.interrupt.ax=0x0008;
        eon_retrace.interrupt.dx=0x03da;
        eon_retrace.interrupt.di=0x0026;
        eon_retrace.interrupt.ds=0x4000;
        eon_retrace.interrupt.return_ip=0x0129;
        eon_retrace.interrupt.return_cs=completed.child_code_segment;
        eon_retrace.interrupt.return_flags=0x0202;
        eon_retrace.interrupt.port_reads={{2,0x0d3a,0x03da,0x00},
            {3,0x0d3f,0x03da,0x08}};
        auto stale_eon_retrace=eon_retrace;
        rejected=false;
        try{eon_retrace_loop.advance_eon_owned_ega_descriptor_retrace(
            waiting.last_sequence+1,8,stale_eon_retrace);}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&eon_retrace_loop.checkpoint().state==waiting.state
            &&eon_retrace_loop.checkpoint().last_sequence==waiting.last_sequence);
        auto wrong_vga_phase=whole_loop;
        auto malformed_retrace=eon_retrace;
        malformed_retrace.interrupt.port_reads[1].value=0;
        rejected=false;
        try{wrong_vga_phase.advance_eon_owned_ega_descriptor_retrace(
            waiting.last_sequence+1,7,malformed_retrace);}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&wrong_vga_phase.checkpoint().state==waiting.state
            &&wrong_vga_phase.checkpoint().last_sequence==waiting.last_sequence);
        auto original_vga_claim=whole_loop;
        auto incorrectly_claimed_retrace=eon_retrace;
        incorrectly_claimed_retrace.provenance=
            eon::MillenniumDosTitleEgaRetraceEonProvenance::original_vga_observation;
        rejected=false;
        try{original_vga_claim.advance_eon_owned_ega_descriptor_retrace(
            waiting.last_sequence+1,7,incorrectly_claimed_retrace);}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&original_vga_claim.checkpoint().state==waiting.state
            &&original_vga_claim.checkpoint().last_sequence==waiting.last_sequence);
        eon_retrace_loop.advance_eon_owned_ega_descriptor_retrace(
            waiting.last_sequence+1,7,eon_retrace);
        const auto retrace_return=eon_retrace_loop.checkpoint();
        assert(retrace_return.state
                ==eon::MillenniumDosTitleInitializationState::descriptor_loop_draw_helper_boundary
            &&retrace_return.continuation_address==0x193a
            &&!retrace_return.boundary.result_observed
            &&!retrace_return.boundary.stack_storage_modeled
            &&retrace_return.register_effects.size()==waiting.register_effects.size()
            &&retrace_return.observed_ax==waiting.observed_ax
            &&retrace_return.observed_flags==waiting.observed_flags
            &&retrace_return.eon_ega_retrace_result
            &&retrace_return.eon_ega_retrace_result->generation==7
            &&retrace_return.eon_ega_retrace_result->host_vblank_tick==3
            &&retrace_return.eon_ega_retrace_result->interrupt.ax==0x0008);
        rejected=false;
        try{whole_loop.advance_owned_descriptor_loop_caller(waiting.last_sequence+1,whole_memory);}
        catch(const std::runtime_error&){rejected=true;}
        assert(rejected&&whole_loop.checkpoint().state==waiting.state
            &&whole_loop.checkpoint().register_effects.size()==waiting.register_effects.size());
        // Detached arithmetic variations alter owned runtime memory only;
        // they do not replace or modify the admitted executable leaf.
        for(const std::uint16_t value : {0U,11U,65535U}){
            auto varied=wrong_sequence;
            auto varied_memory=whole_memory;
            assert(varied_memory.apply({"runtime-wait-variation",true,{{1,
                {eon::NativeRuntimeAddressSpace::dos_segmented,completed.child_code_segment,0x1896},
                eon::MemoryTransferElementWidth::word,eon::NativeRuntimeByteOrder::little_endian,value}}}).accepted);
            varied.advance_owned_descriptor_loop_caller(completed.last_sequence+1,varied_memory);
            const auto result=varied.checkpoint();
            assert(result.register_effects[completed.register_effects.size()].value==value
                &&result.register_effects[completed.register_effects.size()+1].value==(value>>1U)
                &&result.register_effects[completed.register_effects.size()+2].value==(value>>1U));
        }
    }
    auto stepped_loop=other_success;
    eon::NativeRuntimeMemory stepped_memory;
    for(unsigned step=0;step<64;++step){
        const auto before=stepped_loop.checkpoint();
        const auto accepted=stepped_loop.drive_descriptor_loop_from_title_library(
            stepped_memory,title_library,{before.last_sequence+1,1});
        if(!accepted.accepted)throw std::runtime_error(accepted.error);
        assert(accepted.observation_count==1&&!accepted.returned);
    }
    const auto stepped_before=stepped_loop.checkpoint();
    const auto memory_before=stepped_memory.checkpoint();
    for(const std::size_t invalid_budget : {0U,257U}){
        const auto rejected=stepped_loop.drive_descriptor_loop_from_title_library(
            stepped_memory,title_library,{stepped_before.last_sequence+1,invalid_budget});
        assert(!rejected.accepted&&rejected.observation_count==0
            &&stepped_loop.checkpoint().last_sequence==stepped_before.last_sequence
            &&stepped_memory.checkpoint().applied_batch_count==memory_before.applied_batch_count);
    }
    auto damaged_library=title_library;damaged_library.back()^=1;
    const auto wrong_loop_hash=stepped_loop.drive_descriptor_loop_from_title_library(
        stepped_memory,damaged_library,{stepped_before.last_sequence+1,1});
    assert(!wrong_loop_hash.accepted&&stepped_loop.checkpoint().memory_effects.size()==stepped_before.memory_effects.size());
    for(unsigned kind=0;kind<3;++kind){
        auto externally_mutated=stepped_loop;
        bool ownership_rejected=false;
        try{
            if(kind==0)externally_mutated.observe_far_byte({stepped_before.last_sequence+1,
                stepped_before.far_byte_boundary.instruction_address,
                stepped_before.far_byte_boundary.source_segment,
                stepped_before.far_byte_boundary.source_offset,0});
            else if(kind==1)externally_mutated.observe_far_word({stepped_before.last_sequence+1,
                stepped_before.far_read_boundary.instruction_address,
                stepped_before.far_read_boundary.source_segment,
                stepped_before.far_read_boundary.source_offset,0});
            else externally_mutated.observe_far_words({stepped_before.last_sequence+1,
                stepped_before.far_read_boundary.instruction_address,
                stepped_before.far_read_boundary.source_segment,
                stepped_before.far_read_boundary.source_offset,0,0});
        }catch(const std::runtime_error& error){
            ownership_rejected=std::string(error.what()).find("Owned descriptor loop")!=std::string::npos;
        }
        assert(ownership_rejected&&externally_mutated.checkpoint().last_sequence==stepped_before.last_sequence
            &&externally_mutated.checkpoint().state==stepped_before.state
            &&externally_mutated.checkpoint().memory_effects.size()==stepped_before.memory_effects.size()
            &&externally_mutated.checkpoint().far_byte_observations.size()==stepped_before.far_byte_observations.size()
            &&externally_mutated.checkpoint().far_single_word_observations.size()==stepped_before.far_single_word_observations.size()
            &&externally_mutated.checkpoint().far_word_observations.size()==stepped_before.far_word_observations.size());
    }
    bool contradictory_first_loop_descriptor_rejected=false;
    try { contradictory_first_loop_descriptor.observe_far_words(
        {92,0x13aa,0x3481,0x000f,0x0503,0x1f02}); }
    catch(const std::runtime_error&) {
        contradictory_first_loop_descriptor_rejected=true;
    }
    assert(contradictory_first_loop_descriptor_rejected
        &&contradictory_first_loop_descriptor.checkpoint().state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_far_read_boundary
        &&contradictory_first_loop_descriptor.checkpoint().memory_effects.size()==18970);
    other_success.observe_far_words(
        {92,0x13aa,0x3481,0x000f,0x2941,0x0000});
    // External arithmetic fixtures below cannot be promoted to an owned loop.
    assert(!other_success.descriptor_loop_can_drive());
    auto compact_owned_mode_two=other_success;
    const auto first_title_record=other_success.checkpoint();
    assert(first_title_record.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_record_word_read_boundary
        &&first_title_record.last_sequence==92
        &&first_title_record.continuation_address==0x13cd
        &&first_title_record.far_read_boundary.instruction_address==0x13cd
        &&first_title_record.far_read_boundary.source_segment==0x3294
        &&first_title_record.far_read_boundary.source_offset==0x0019
        &&first_title_record.far_read_boundary.word_count==1
        &&first_title_record.far_read_boundary.destination_segment==0x2468
        &&first_title_record.far_read_boundary.destination_offset==0x1359
        &&first_title_record.memory_effects.size()==18972
        &&first_title_record.memory_effects[18970].offset==0x138c
        &&first_title_record.memory_effects[18970].value==0x0001
        &&first_title_record.memory_effects[18971].offset==0x138e
        &&first_title_record.memory_effects[18971].value==0x3294);
    auto detached_first_title_record=other_success;
    bool detached_first_title_record_rejected=false;
    try { detached_first_title_record.observe_far_word(
        {93,0x13cd,0x3294,0x0018,0xa55a}); }
    catch(const std::runtime_error&) { detached_first_title_record_rejected=true; }
    assert(detached_first_title_record_rejected
        &&detached_first_title_record.checkpoint().last_sequence==92
        &&detached_first_title_record.checkpoint().far_single_word_observations.size()==3
        &&detached_first_title_record.checkpoint().memory_effects.size()==18972);
    other_success.observe_far_word({93,0x13cd,0x3294,0x0019,0xa55a});
    const auto first_title_second_word=other_success.checkpoint();
    assert(first_title_second_word.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_word_read_boundary
        &&first_title_second_word.last_sequence==93
        &&first_title_second_word.continuation_address==0x13d0
        &&first_title_second_word.far_single_word_observations.size()==4
        &&first_title_second_word.far_single_word_observations.back().word==0xa55a
        &&first_title_second_word.far_read_boundary.instruction_address==0x13d0
        &&first_title_second_word.far_read_boundary.source_segment==0x3294
        &&first_title_second_word.far_read_boundary.source_offset==0x0017
        &&first_title_second_word.far_read_boundary.word_count==1
        &&first_title_second_word.far_read_boundary.destination_offset==0x1357
        &&first_title_second_word.memory_effects.size()==18972);
    auto detached_first_title_second_word=other_success;
    bool detached_first_title_second_word_rejected=false;
    try { detached_first_title_second_word.observe_far_word(
        {94,0x13d0,0x3294,0x0016,0x0010}); }
    catch(const std::runtime_error&) {
        detached_first_title_second_word_rejected=true;
    }
    assert(detached_first_title_second_word_rejected
        &&detached_first_title_second_word.checkpoint().last_sequence==93
        &&detached_first_title_second_word.checkpoint().memory_effects.size()==18972);
    other_success.observe_far_word({94,0x13d0,0x3294,0x0017,0x0010});
    const auto first_title_third_word=other_success.checkpoint();
    assert(first_title_third_word.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_third_word_read_boundary
        &&first_title_third_word.last_sequence==94
        &&first_title_third_word.continuation_address==0x13e2
        &&first_title_third_word.far_single_word_observations.size()==5
        &&first_title_third_word.far_single_word_observations.back().word==0x0010
        &&first_title_third_word.far_read_boundary.instruction_address==0x13e2
        &&first_title_third_word.far_read_boundary.source_segment==0x3294
        &&first_title_third_word.far_read_boundary.source_offset==0x0015
        &&first_title_third_word.far_read_boundary.word_count==1
        &&first_title_third_word.far_read_boundary.destination_offset==0x138a
        &&first_title_third_word.memory_effects.size()==18975
        &&first_title_third_word.memory_effects[18972].offset==0x1357
        &&first_title_third_word.memory_effects[18972].value==0x0010
        &&first_title_third_word.memory_effects[18973].offset==0x1359
        &&first_title_third_word.memory_effects[18973].value==0xa55a
        &&first_title_third_word.memory_effects[18974].offset==0x133b
        &&first_title_third_word.memory_effects[18974].value==0x55a0);
    auto detached_first_title_third_word=other_success;
    bool detached_first_title_third_word_rejected=false;
    try { detached_first_title_third_word.observe_far_word(
        {95,0x13e2,0x3294,0x0014,0x0050}); }
    catch(const std::runtime_error&) {
        detached_first_title_third_word_rejected=true;
    }
    assert(detached_first_title_third_word_rejected
        &&detached_first_title_third_word.checkpoint().last_sequence==94
        &&detached_first_title_third_word.checkpoint().memory_effects.size()==18975);
    other_success.observe_far_word({95,0x13e2,0x3294,0x0015,0x0050});
    const auto first_title_byte=other_success.checkpoint();
    assert(first_title_byte.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_byte_read_boundary
        &&first_title_byte.last_sequence==95
        &&first_title_byte.continuation_address==0x13e9
        &&first_title_byte.far_single_word_observations.size()==6
        &&first_title_byte.far_single_word_observations.back().word==0x0050
        &&first_title_byte.far_byte_boundary.instruction_address==0x13e9
        &&first_title_byte.far_byte_boundary.source_segment==0x3294
        &&first_title_byte.far_byte_boundary.source_offset==0x0002
        &&first_title_byte.far_byte_boundary.destination_offset==0x1389
        &&first_title_byte.memory_effects.size()==18976
        &&first_title_byte.memory_effects.back().instruction_address==0x13e5
        &&first_title_byte.memory_effects.back().offset==0x138a
        &&first_title_byte.memory_effects.back().value==0x5550);
    auto detached_first_title_byte=other_success;
    bool detached_first_title_byte_rejected=false;
    try { detached_first_title_byte.observe_far_byte(
        {96,0x13e9,0x3294,0x0003,0xfe}); }
    catch(const std::runtime_error&) { detached_first_title_byte_rejected=true; }
    assert(detached_first_title_byte_rejected
        &&detached_first_title_byte.checkpoint().last_sequence==95
        &&detached_first_title_byte.checkpoint().memory_effects.size()==18976);
    other_success.observe_far_byte({96,0x13e9,0x3294,0x0002,0xfe});
    const auto first_title_second_byte=other_success.checkpoint();
    assert(first_title_second_byte.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_second_byte_read_boundary
        &&first_title_second_byte.last_sequence==96
        &&first_title_second_byte.continuation_address==0x13f2
        &&first_title_second_byte.far_byte_observations.size()==3
        &&first_title_second_byte.far_byte_observations.back().byte==0xfe
        &&first_title_second_byte.far_byte_boundary.instruction_address==0x13f2
        &&first_title_second_byte.far_byte_boundary.source_segment==0x3294
        &&first_title_second_byte.far_byte_boundary.source_offset==0x0005
        &&first_title_second_byte.far_byte_boundary.destination_offset==0x1388
        &&first_title_second_byte.memory_effects.size()==18977
        &&first_title_second_byte.memory_effects.back().instruction_address==0x13ee
        &&first_title_second_byte.memory_effects.back().offset==0x1389
        &&first_title_second_byte.memory_effects.back().value==0x00ff);
    auto encoded_first_title_record=other_success;
    encoded_first_title_record.observe_far_byte({97,0x13f2,0x3294,0x0005,0x01});
    const auto encoded_payload=encoded_first_title_record.checkpoint();
    assert(encoded_payload.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_payload_byte_boundary
        &&encoded_payload.last_sequence==97
        &&encoded_payload.continuation_address==0x1419
        &&encoded_payload.far_byte_observations.size()==4
        &&encoded_payload.far_byte_observations.back().byte==1
        &&encoded_payload.far_byte_boundary.instruction_address==0x1419
        &&encoded_payload.far_byte_boundary.source_segment==0x3294
        &&encoded_payload.far_byte_boundary.source_offset==0x001d
        &&encoded_payload.memory_effects.size()==18978
        &&encoded_payload.memory_effects.back().offset==0x1388
        &&encoded_payload.memory_effects.back().value==1);
    auto detached_encoded_payload=encoded_first_title_record;
    bool detached_encoded_payload_rejected=false;
    try { detached_encoded_payload.observe_far_byte(
        {98,0x1419,0x3294,0x001e,0x7a}); }
    catch(const std::runtime_error&) { detached_encoded_payload_rejected=true; }
    assert(detached_encoded_payload_rejected
        &&detached_encoded_payload.checkpoint().last_sequence==97
        &&detached_encoded_payload.checkpoint().memory_effects.size()==18978);
    encoded_first_title_record.observe_far_byte({98,0x1419,0x3294,0x001d,0x7a});
    const auto encoded_stream=encoded_first_title_record.checkpoint();
    assert(encoded_stream.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary
        &&encoded_stream.last_sequence==98
        &&encoded_stream.continuation_address==0x1428
        &&encoded_stream.far_byte_observations.size()==5
        &&encoded_stream.far_byte_observations.back().byte==0x7a
        &&encoded_stream.far_byte_boundary.instruction_address==0x1428
        &&encoded_stream.far_byte_boundary.source_segment==0x3294
        &&encoded_stream.far_byte_boundary.source_offset==0x001e
        &&encoded_stream.memory_effects.size()==18979
        &&encoded_stream.memory_effects.back().instruction_address==0x141c
        &&encoded_stream.memory_effects.back().offset==0x0170
        &&encoded_stream.memory_effects.back().value==0x7a);
    auto detached_encoded_stream=encoded_first_title_record;
    bool detached_encoded_stream_rejected=false;
    try { detached_encoded_stream.observe_far_byte(
        {99,0x1428,0x3294,0x001f,0xab}); }
    catch(const std::runtime_error&) { detached_encoded_stream_rejected=true; }
    assert(detached_encoded_stream_rejected
        &&detached_encoded_stream.checkpoint().last_sequence==98
        &&detached_encoded_stream.checkpoint().far_byte_observations.size()==5);
    auto encoded_escape=encoded_first_title_record;
    encoded_escape.observe_far_byte({99,0x1428,0x3294,0x001e,0x0f});
    const auto escape_word=encoded_escape.checkpoint();
    assert(escape_word.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_escape_word_boundary);
    assert(escape_word.continuation_address==0x1437);
    assert(escape_word.far_read_boundary.source_segment==0x3294);
    assert(escape_word.far_read_boundary.source_offset==0x001e);
    encoded_escape.observe_far_word({100,0x1437,0x3294,0x001e,0x1234});
    const auto escaped_output=encoded_escape.checkpoint();
    assert(escaped_output.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary);
    assert(escaped_output.continuation_address==0x1428);
    assert(escaped_output.far_byte_boundary.source_offset==0x001f);
    assert(escaped_output.memory_effects.back().offset==0x0171);
    assert(escaped_output.memory_effects.back().value==0x23);
    auto encoded_high_escape=encoded_escape;
    encoded_high_escape.observe_far_byte({101,0x1428,0x3294,0x001f,0xfa});
    assert(encoded_high_escape.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_escape_word_boundary);
    encoded_high_escape.observe_far_word({102,0x1437,0x3294,0x0020,0x004e});
    const auto high_escape_output=encoded_high_escape.checkpoint();
    assert(high_escape_output.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary);
    assert(high_escape_output.continuation_address==0x1428);
    assert(high_escape_output.far_byte_boundary.instruction_address==0x1428);
    assert(high_escape_output.far_byte_boundary.source_segment==0x3294);
    assert(high_escape_output.far_byte_boundary.source_offset==0x0021);
    assert(high_escape_output.memory_effects.back().offset==0x0172);
    assert(high_escape_output.memory_effects.back().value==0x4e);
    auto encoded_high_mode=encoded_escape;
    encoded_high_mode.observe_far_byte({101,0x1428,0x3294,0x001f,0xea});
    assert(encoded_high_mode.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_mode_two_word_boundary);
    encoded_high_mode.observe_far_word({102,0x144a,0x3294,0x0020,0x0003});
    const auto high_mode_output=encoded_high_mode.checkpoint();
    assert(high_mode_output.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary);
    assert(high_mode_output.far_byte_boundary.source_offset==0x0021);
    assert(high_mode_output.memory_effects.back().offset==0x0176);
    assert(high_mode_output.memory_effects.back().value==0x23);
    encoded_escape.observe_far_byte({101,0x1428,0x3294,0x001f,0x2a});
    const auto high_nibble_lookup=encoded_escape.checkpoint();
    assert(high_nibble_lookup.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_xlat_byte_boundary);
    assert(high_nibble_lookup.far_byte_boundary.source_offset==0x0008);
    encoded_escape.observe_far_byte({102,0x1470,0x3294,0x0008,0x10});
    const auto next_low_nibble=encoded_escape.checkpoint();
    assert(next_low_nibble.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary);
    assert(next_low_nibble.far_byte_boundary.source_offset==0x0020);
    auto mode_two_dispatch=encoded_first_title_record;
    mode_two_dispatch.observe_far_byte({99,0x1428,0x3294,0x001e,0x0e});
    assert(mode_two_dispatch.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_word_boundary);
    auto mode_two_extension=mode_two_dispatch;
    mode_two_extension.observe_far_word({100,0x144a,0x3294,0x001e,0x0ff0});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_escape_word_boundary);
    mode_two_extension.observe_far_word({101,0x1452,0x3294,0x001f,0x0550});
    const auto mode_two_second_extension=mode_two_extension.checkpoint();
    assert(mode_two_second_extension.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_mode_two_second_escape_word_boundary);
    assert(mode_two_second_extension.continuation_address==0x1458);
    assert(mode_two_second_extension.far_read_boundary.source_offset==0x0020);
    auto detached_mode_two_second_extension=mode_two_extension;
    const auto detached_mode_two_effect_count=detached_mode_two_second_extension.checkpoint().memory_effects.size();
    bool detached_mode_two_second_extension_rejected=false;
    try { detached_mode_two_second_extension.observe_far_word(
        {102,0x1458,0x3294,0x0021,0x04d0}); }
    catch(const std::runtime_error&) { detached_mode_two_second_extension_rejected=true; }
    assert(detached_mode_two_second_extension_rejected
        &&detached_mode_two_second_extension.checkpoint().last_sequence==101
        &&detached_mode_two_second_extension.checkpoint().memory_effects.size()==detached_mode_two_effect_count);
    mode_two_extension.observe_far_word({102,0x1458,0x3294,0x0020,0x04d0});
    const auto extended_mode_two_run=mode_two_extension.checkpoint();
    assert(extended_mode_two_run.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary);
    assert(extended_mode_two_run.continuation_address==0x1647);
    assert(extended_mode_two_run.far_byte_boundary.source_segment==0x3294);
    assert(extended_mode_two_run.far_byte_boundary.source_offset==0x0001);
    assert(extended_mode_two_run.memory_effects.size()==detached_mode_two_effect_count+0x554f);
    assert(extended_mode_two_run.memory_effects.back().value==0x7a);
    auto detached_post_record_header=mode_two_extension;
    const auto post_record_effect_count=detached_post_record_header.checkpoint().memory_effects.size();
    bool detached_post_record_header_rejected=false;
    try { detached_post_record_header.observe_far_byte({103,0x1647,0x3294,0x0002,0x05}); }
    catch(const std::runtime_error&) { detached_post_record_header_rejected=true; }
    assert(detached_post_record_header_rejected
        &&detached_post_record_header.checkpoint().last_sequence==102
        &&detached_post_record_header.checkpoint().memory_effects.size()==post_record_effect_count);
    mode_two_extension.observe_far_byte({103,0x1647,0x3294,0x0001,0x48});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_second_byte_boundary);
    assert(mode_two_extension.checkpoint().continuation_address==0x1653);
    assert(mode_two_extension.checkpoint().far_byte_boundary.source_offset==0x0002);
    mode_two_extension.observe_far_byte({104,0x1653,0x3294,0x0002,0x00});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_word_boundary);
    assert(mode_two_extension.checkpoint().continuation_address==0x1657);
    assert(mode_two_extension.checkpoint().far_read_boundary.source_offset==0x001b);
    auto detached_mode_two_header_word=mode_two_extension;
    const auto mode_two_header_effect_count=detached_mode_two_header_word.checkpoint().memory_effects.size();
    bool detached_mode_two_header_word_rejected=false;
    try { detached_mode_two_header_word.observe_far_word({105,0x1657,0x3294,0x001a,0x4000}); }
    catch(const std::runtime_error&) { detached_mode_two_header_word_rejected=true; }
    assert(detached_mode_two_header_word_rejected
        &&detached_mode_two_header_word.checkpoint().last_sequence==104
        &&detached_mode_two_header_word.checkpoint().memory_effects.size()==mode_two_header_effect_count);
    mode_two_extension.observe_far_word({105,0x1657,0x3294,0x001b,0x4000});
    const auto mode_two_source=mode_two_extension.checkpoint();
    assert(mode_two_source.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary);
    assert(mode_two_source.continuation_address==0x16b3);
    assert(mode_two_source.far_byte_boundary.instruction_address==0x16b3);
    assert(mode_two_source.far_byte_boundary.source_offset==0x0170);
    assert(mode_two_source.memory_effects[mode_two_header_effect_count].offset==0x14df);
    assert(mode_two_source.memory_effects[mode_two_header_effect_count].value==0x401e);
    {
        compact_owned_mode_two.observe_far_word({93,0x13cd,0x3294,0x0019,0x0002});
        compact_owned_mode_two.observe_far_word({94,0x13d0,0x3294,0x0017,0x0001});
        compact_owned_mode_two.observe_far_word({95,0x13e2,0x3294,0x0015,0x0001});
        compact_owned_mode_two.observe_far_byte({96,0x13e9,0x3294,0x0002,0xfe});
        compact_owned_mode_two.observe_far_byte({97,0x13f2,0x3294,0x0005,0x01});
        compact_owned_mode_two.observe_far_byte({98,0x1419,0x3294,0x001d,0x7a});
        compact_owned_mode_two.observe_far_byte({99,0x1647,0x3294,0x0001,0x48});
        compact_owned_mode_two.observe_far_byte({100,0x1653,0x3294,0x0002,0x00});
        compact_owned_mode_two.observe_far_word({101,0x1657,0x3294,0x001b,0x4000});
        const auto compact_source=compact_owned_mode_two.checkpoint();
        assert(compact_source.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary);
        auto owned_mode_two=compact_owned_mode_two;
        eon::NativeRuntimeMemory owned_memory;
        std::map<eon::NativeRuntimeLocation,std::uint8_t> final_bytes;
        for(const auto& effect:compact_source.memory_effects){
            const auto segment=effect.explicit_segment?effect.segment:compact_source.child_code_segment;
            const auto location=eon::NativeRuntimeLocation{
                eon::NativeRuntimeAddressSpace::dos_segmented,segment,effect.offset};
            final_bytes[location]=static_cast<std::uint8_t>(effect.value);
            if(effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word){
                auto high=location;++high.offset;
                final_bytes[high]=static_cast<std::uint8_t>(effect.value>>8U);
            }
        }
        // The compact test owns two bytes at the normalized first-buffer
        // addresses. Their value is the already admitted raw payload byte;
        // this exercises segmented aliasing, not a substitute game asset.
        final_bytes[{eon::NativeRuntimeAddressSpace::dos_segmented,0x4000,0x0170}]=0x7a;
        final_bytes[{eon::NativeRuntimeAddressSpace::dos_segmented,0x4000,0x0171}]=0x7a;
        final_bytes[{eon::NativeRuntimeAddressSpace::dos_segmented,0x3294,0x4098}]
            =title_library.at(0x459a);
        eon::NativeRuntimeEffectBatch seed{"millennium-dos-mode-two-owned-test",true,{}};
        for(const auto& [location,value]:final_bytes)
            seed.effects.push_back({seed.effects.size()+1,location,
                eon::MemoryTransferElementWidth::byte,
                eon::NativeRuntimeByteOrder::little_endian,value});
        assert(owned_memory.apply(seed).accepted);
        const auto before=owned_memory.checkpoint();
        const auto driven=owned_mode_two.drive_mode_two_from_owned_memory(
            owned_memory,{102,4});
        if(!driven.accepted)throw std::runtime_error(driven.error);
        assert(driven.accepted&&driven.returned&&driven.observation_count>0);
        const auto caller_connected=owned_mode_two.checkpoint();
        assert(caller_connected.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
            &&caller_connected.continuation_address==0x13aa);
        assert(owned_memory.checkpoint().applied_batch_count>before.applied_batch_count);
        auto phantom_result=owned_mode_two;
        bool phantom_rejected=false;
        try { phantom_result.observe_private_interrupt_result(
            {caller_connected.last_sequence+1,0x0127,0x0129,0x7777,0x0246}); }
        catch(const std::runtime_error&) { phantom_rejected=true; }
        assert(phantom_rejected&&phantom_result.checkpoint().last_sequence==caller_connected.last_sequence
            &&phantom_result.checkpoint().memory_effects.size()==caller_connected.memory_effects.size());
        const auto next_loop=owned_mode_two.checkpoint();
        assert(next_loop.far_read_boundary.source_segment==0x3481
            &&next_loop.far_read_boundary.source_offset==0x001b
            &&next_loop.memory_effects[next_loop.memory_effects.size()-2].offset==0x010c
            &&next_loop.memory_effects[next_loop.memory_effects.size()-2].value==0x02e0
            &&next_loop.memory_effects.back().offset==0x0110
            &&next_loop.memory_effects.back().value==0x02e0);
        auto rejected_automatic_pair=owned_mode_two;
        bool automatic_pair_rejected=false;
        try { rejected_automatic_pair.consume_next_descriptor_pair(
            next_loop.last_sequence+1,{}); }
        catch(const std::runtime_error&) { automatic_pair_rejected=true; }
        assert(automatic_pair_rejected
            &&rejected_automatic_pair.checkpoint().state
                ==eon::MillenniumDosTitleInitializationState::post_descriptor_next_loop_far_read_boundary
            &&rejected_automatic_pair.checkpoint().memory_effects.size()
                ==next_loop.memory_effects.size());
        owned_mode_two.consume_next_descriptor_pair(
            next_loop.last_sequence+1,title_library);
        const auto automatic_pair=owned_mode_two.checkpoint();
        assert(automatic_pair.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_next_loop_stream_byte_boundary
            &&automatic_pair.far_word_observations.back().first_word==0x2a16
            &&automatic_pair.far_word_observations.back().second_word==0x0000
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-11].offset==0x138c
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-11].value==0x0006
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-10].offset==0x138e
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-10].value==0x32a1
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-9].value==0x0017
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-8].value==0x0010
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-4].offset==0x1388
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-4].value==0x02
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-3].instruction_address==0x141c
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-3].offset==0x02e0
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-3].value==0x00
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-2].instruction_address==0x1484
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-2].offset==0x02e1
            &&automatic_pair.memory_effects[automatic_pair.memory_effects.size()-2].value==0x00
            &&automatic_pair.memory_effects.back().instruction_address==0x1484
            &&automatic_pair.memory_effects.back().offset==0x02e2
            &&automatic_pair.memory_effects.back().value==0x01
            &&automatic_pair.memory_effects.back().segment==0x4000
            &&automatic_pair.memory_effects.back().explicit_segment
            &&automatic_pair.far_byte_boundary.instruction_address==0x1428
            &&automatic_pair.far_byte_boundary.source_segment==0x32a1
            &&automatic_pair.far_byte_boundary.source_offset==0x0024
            &&automatic_pair.far_byte_boundary.destination_offset==0x02e3);
        auto complete_genuine_stream=owned_mode_two;
        std::size_t complete_observations=0;
        bool complete_boundary=false;
        for(unsigned budget=0;budget<16&&!complete_boundary;++budget){
            const auto current=complete_genuine_stream.checkpoint();
            const auto driven=complete_genuine_stream.drive_next_descriptor_stream_from_title_library(
                title_library,{current.last_sequence+1,256});
            if(!driven.accepted)throw std::runtime_error(driven.error);
            complete_observations+=driven.observation_count;
            complete_boundary=driven.stopped_at_boundary;
        }
        const auto complete_checkpoint=complete_genuine_stream.checkpoint();
        assert(complete_boundary&&complete_observations==618
            &&complete_checkpoint.continuation_address==0x1647
            &&complete_checkpoint.far_byte_boundary.source_segment==0x32a1
            &&complete_checkpoint.far_byte_boundary.source_offset==0x0006
            &&complete_checkpoint.state==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_header_byte_boundary);
        for(std::size_t index=automatic_pair.memory_effects.size();index<complete_checkpoint.memory_effects.size();++index){
            const auto& effect=complete_checkpoint.memory_effects[index];
            if(effect.explicit_segment&&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::byte)
                assert(effect.segment==0x4000);
        }
        auto canonical_mode_two=complete_genuine_stream;
        auto rejected_header=canonical_mode_two;
        bool header_rejected=false;
        try { rejected_header.consume_next_descriptor_mode_two_header(complete_checkpoint.last_sequence+1,{}); }
        catch(const std::runtime_error&){header_rejected=true;}
        assert(header_rejected&&rejected_header.checkpoint().last_sequence==complete_checkpoint.last_sequence
            &&rejected_header.checkpoint().memory_effects.size()==complete_checkpoint.memory_effects.size());
        canonical_mode_two.consume_next_descriptor_mode_two_header(complete_checkpoint.last_sequence+1,title_library);
        const auto canonical_header=canonical_mode_two.checkpoint();
        assert(canonical_header.continuation_address==0x16b3
            &&canonical_header.far_byte_boundary.source_segment==0x4000
            &&canonical_header.far_byte_boundary.source_offset==0x02e0
            &&canonical_header.memory_effects.size()==complete_checkpoint.memory_effects.size()+95);
        std::size_t canonical_clear_words=0;
        for(std::size_t index=complete_checkpoint.memory_effects.size();
            index<canonical_header.memory_effects.size();++index){
            const auto& effect=canonical_header.memory_effects[index];
            if(effect.instruction_address!=0x16a6)continue;
            assert(effect.explicit_segment&&effect.segment==0x5000
                &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word
                &&effect.value==0
                &&effect.offset==0x02e0+2*canonical_clear_words);
            ++canonical_clear_words;
        }
        assert(canonical_clear_words==92
            &&canonical_header.memory_effects.back().offset==0x0396);
        bool canonical_clear_count_seen=false;
        for(std::size_t index=complete_checkpoint.register_effects.size();
            index<canonical_header.register_effects.size();++index){
            const auto& effect=canonical_header.register_effects[index];
            if(effect.instruction_address==0x16a2&&effect.register_name=="CX"){
                assert(effect.value==92);
                canonical_clear_count_seen=true;
            }
        }
        assert(canonical_clear_count_seen);
        std::map<eon::NativeRuntimeLocation,std::uint8_t> canonical_bytes;
        for(const auto& effect:canonical_header.memory_effects){
            const auto segment=effect.explicit_segment?effect.segment:canonical_header.child_code_segment;
            auto location=eon::NativeRuntimeLocation{eon::NativeRuntimeAddressSpace::dos_segmented,segment,effect.offset};
            canonical_bytes[location]=static_cast<std::uint8_t>(effect.value);
            if(effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word){
                ++location.offset;canonical_bytes[location]=static_cast<std::uint8_t>(effect.value>>8U);
            }
        }
        for(unsigned index=0;index<256;++index)
            canonical_bytes[{eon::NativeRuntimeAddressSpace::dos_segmented,0x32a1,0x00d8+index}]
                =title_library.at(0x2ae8+index);
        eon::NativeRuntimeMemory canonical_memory;
        eon::NativeRuntimeEffectBatch canonical_seed{"canonical-mode-two-source",true,{}};
        for(const auto& [location,value]:canonical_bytes)
            canonical_seed.effects.push_back({canonical_seed.effects.size()+1,location,
                eon::MemoryTransferElementWidth::byte,eon::NativeRuntimeByteOrder::little_endian,value});
        assert(canonical_memory.apply(canonical_seed).accepted);
        std::size_t mode_two_observations=0;
        bool caller_returned=false;
        for(unsigned quantum=0;quantum<256&&!caller_returned;++quantum){
            const auto driven=canonical_mode_two.drive_mode_two_from_owned_memory(canonical_memory,
                {canonical_mode_two.checkpoint().last_sequence+1,4});
            if(!driven.accepted)throw std::runtime_error(driven.error);
            mode_two_observations+=driven.observation_count;caller_returned=driven.returned;
        }
        assert(caller_returned&&mode_two_observations==736
            &&canonical_mode_two.checkpoint().continuation_address==0x1963
            &&canonical_mode_two.checkpoint().state==eon::MillenniumDosTitleInitializationState::post_descriptor_loop_return_boundary);
        auto unowned_third=canonical_mode_two;
        bool unowned_third_rejected=false;
        try { unowned_third.observe_far_words({unowned_third.checkpoint().last_sequence+1,
            0x13aa,0x3481,0x0027,0x2a16,0}); }
        catch(const std::runtime_error&){unowned_third_rejected=true;}
        assert(unowned_third_rejected&&unowned_third.checkpoint().last_sequence==canonical_mode_two.checkpoint().last_sequence
            &&unowned_third.checkpoint().state==canonical_mode_two.checkpoint().state);
        const auto same_checkpoint=[](const auto& left,const auto& right){
            assert(left.state==right.state&&left.last_sequence==right.last_sequence
                &&left.continuation_address==right.continuation_address
                &&left.memory_effects.size()==right.memory_effects.size()
                &&left.register_effects.size()==right.register_effects.size()
                &&left.far_byte_observations.size()==right.far_byte_observations.size()
                &&left.far_single_word_observations.size()==right.far_single_word_observations.size()
                &&left.far_byte_boundary.instruction_address==right.far_byte_boundary.instruction_address
                &&left.far_byte_boundary.source_segment==right.far_byte_boundary.source_segment
                &&left.far_byte_boundary.source_offset==right.far_byte_boundary.source_offset);
            for(std::size_t i=0;i<left.memory_effects.size();++i){
                const auto& a=left.memory_effects[i];const auto& b=right.memory_effects[i];
                assert(a.instruction_address==b.instruction_address&&a.offset==b.offset
                    &&a.width==b.width&&a.value==b.value&&a.segment==b.segment
                    &&a.explicit_segment==b.explicit_segment);
            }
            for(std::size_t i=0;i<left.register_effects.size();++i){
                const auto& a=left.register_effects[i];const auto& b=right.register_effects[i];
                assert(a.instruction_address==b.instruction_address
                    &&a.register_name==b.register_name&&a.value==b.value);
            }
        };
        for(const std::size_t quantum : {1U,2U,3U,7U,256U}){
            auto resumed=owned_mode_two;
            std::size_t total=0;
            bool stopped=false;
            while(!stopped&&total<618){
                const auto before=resumed.checkpoint();
                const auto driven=resumed.drive_next_descriptor_stream_from_title_library(
                    title_library,{before.last_sequence+1,quantum});
                if(!driven.accepted)throw std::runtime_error(driven.error);
                assert(driven.observation_count>0&&driven.observation_count<=quantum);
                total+=driven.observation_count;
                stopped=driven.stopped_at_boundary;
            }
            assert(total==618&&stopped);
            same_checkpoint(resumed.checkpoint(),complete_checkpoint);
            const auto terminal=resumed.checkpoint();
            const auto rejected=resumed.drive_next_descriptor_stream_from_title_library(
                title_library,{terminal.last_sequence+1,quantum});
            assert(!rejected.accepted&&rejected.observation_count==0);
            same_checkpoint(resumed.checkpoint(),terminal);
        }
        // Pause at a word operand, then reject invalid requests transactionally.
        auto paused=owned_mode_two;
        const auto pause=paused.drive_next_descriptor_stream_from_title_library(
            title_library,{automatic_pair.last_sequence+1,1});
        assert(pause.accepted&&!pause.stopped_at_boundary&&pause.observation_count==1
            &&paused.checkpoint().continuation_address==0x144a);
        const auto paused_before=paused.checkpoint();
        for(const auto request : std::vector<eon::MillenniumDosTitleDescriptorStreamDriveRequest>{
            {paused_before.last_sequence+1,0},{paused_before.last_sequence+1,257},
            {paused_before.last_sequence,1}}){
            const auto rejected=paused.drive_next_descriptor_stream_from_title_library(title_library,request);
            assert(!rejected.accepted&&rejected.observation_count==0);
            same_checkpoint(paused.checkpoint(),paused_before);
        }
        auto changed_library=title_library;
        changed_library.back()^=1;
        const auto wrong_hash=paused.drive_next_descriptor_stream_from_title_library(
            changed_library,{paused_before.last_sequence+1,1});
        assert(!wrong_hash.accepted&&wrong_hash.observation_count==0);
        same_checkpoint(paused.checkpoint(),paused_before);
        auto rejected_stream=owned_mode_two;
        const auto stream_before=rejected_stream.checkpoint();
        const auto rejected_stream_result=rejected_stream.drive_next_descriptor_stream_from_title_library(
            {},{stream_before.last_sequence+1,2});
        assert(!rejected_stream_result.accepted
            &&rejected_stream.checkpoint().last_sequence==stream_before.last_sequence
            &&rejected_stream.checkpoint().memory_effects.size()==stream_before.memory_effects.size());
        const auto driven_stream=owned_mode_two.drive_next_descriptor_stream_from_title_library(
            title_library,{automatic_pair.last_sequence+1,2});
        if(!driven_stream.accepted)
            throw std::runtime_error(driven_stream.error);
        assert(driven_stream.accepted && !driven_stream.stopped_at_boundary
            &&driven_stream.observation_count==2);
        const auto after_stream=owned_mode_two.checkpoint();
        auto canonical_lookup_probe=owned_mode_two;
        const auto canonical_before=canonical_lookup_probe.checkpoint();
        canonical_lookup_probe.observe_far_byte({canonical_before.last_sequence+1,0x1428,
            0x32a1,0x0025,title_library.at(0x2a35)});
        const auto canonical_after=canonical_lookup_probe.checkpoint();
        assert(canonical_after.continuation_address==0x1470
            &&canonical_after.far_byte_boundary.source_offset==0x000d);
        assert(after_stream.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary
            &&after_stream.continuation_address==0x1428
            &&after_stream.far_byte_boundary.source_segment==0x32a1
            &&after_stream.far_byte_boundary.source_offset==0x0025
            &&after_stream.memory_effects.back().instruction_address==0x146b
            &&after_stream.memory_effects.back().offset==0x02e5
            &&after_stream.memory_effects.back().value==0x01);
        const auto extended_stream=owned_mode_two.drive_next_descriptor_stream_from_title_library(
            title_library,{after_stream.last_sequence+1,2});
        assert(extended_stream.accepted && !extended_stream.stopped_at_boundary
            &&extended_stream.observation_count==2);
        const auto after_extended_stream=owned_mode_two.checkpoint();
        assert(after_extended_stream.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary
            &&after_extended_stream.continuation_address==0x1428
            &&after_extended_stream.far_byte_boundary.source_segment==0x32a1
            &&after_extended_stream.far_byte_boundary.source_offset==0x0026
            &&after_extended_stream.memory_effects.back().instruction_address==0x1484
            &&after_extended_stream.memory_effects.back().offset==0x02e6
            &&after_extended_stream.memory_effects.back().value==0x02);
        const auto continued_stream=owned_mode_two.drive_next_descriptor_stream_from_title_library(
            title_library,{after_extended_stream.last_sequence+1,12});
        assert(continued_stream.accepted && !continued_stream.stopped_at_boundary
            &&continued_stream.observation_count==12);
        const auto after_continued_stream=owned_mode_two.checkpoint();
        assert(after_continued_stream.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_stream_byte_boundary
            &&after_continued_stream.continuation_address==0x1428
            &&after_continued_stream.far_byte_boundary.source_segment==0x32a1
            &&after_continued_stream.far_byte_boundary.source_offset==0x002b
            &&after_continued_stream.memory_effects.back().instruction_address==0x146b
            &&after_continued_stream.memory_effects.back().offset==0x02f0
            &&after_continued_stream.memory_effects.back().value==0x02);

        auto missing_mode_two=compact_owned_mode_two;
        eon::NativeRuntimeMemory missing_memory;
        const auto missing_before=missing_mode_two.checkpoint();
        const auto rejected_drive=missing_mode_two.drive_mode_two_from_owned_memory(
            missing_memory,{102,4});
        assert(!rejected_drive.accepted&&!rejected_drive.returned
            &&rejected_drive.observation_count==0);
        assert(missing_mode_two.checkpoint().last_sequence==missing_before.last_sequence
            &&missing_mode_two.checkpoint().memory_effects.size()==missing_before.memory_effects.size());
        assert(missing_memory.diagnostics().initialized_byte_count==0);

        // A physically equivalent DOS location is not an owned runtime
        // source. The native continuation reads the exact current
        // segment:offset boundary and must not reintroduce a DOS alias table.
        auto physical_alias_mode_two=compact_owned_mode_two;
        eon::NativeRuntimeMemory physical_alias_memory;
        eon::NativeRuntimeEffectBatch physical_alias_seed{
            "millennium-dos-mode-two-physical-alias-rejection",true,{
                {1,{eon::NativeRuntimeAddressSpace::dos_segmented,0x3fff,0x0180},
                    eon::MemoryTransferElementWidth::byte,
                    eon::NativeRuntimeByteOrder::little_endian,0x7a}}};
        assert(physical_alias_memory.apply(physical_alias_seed).accepted);
        const auto physical_alias_before=physical_alias_mode_two.checkpoint();
        const auto rejected_physical_alias=physical_alias_mode_two.drive_mode_two_from_owned_memory(
            physical_alias_memory,{102,4});
        assert(!rejected_physical_alias.accepted&&!rejected_physical_alias.returned
            &&rejected_physical_alias.observation_count==0);
        assert(physical_alias_mode_two.checkpoint().last_sequence==physical_alias_before.last_sequence
            &&physical_alias_mode_two.checkpoint().memory_effects.size()
                ==physical_alias_before.memory_effects.size());
    }
    mode_two_extension.observe_far_byte({106,0x16b3,0x4000,0x0170,0x7a});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_first_lookup_byte_boundary);
    assert(mode_two_extension.checkpoint().far_byte_boundary.source_segment==0x3294);
    assert(mode_two_extension.checkpoint().far_byte_boundary.source_offset==0x4098);
    auto detached_mode_two_lookup=mode_two_extension;
    const auto lookup_effect_count=detached_mode_two_lookup.checkpoint().memory_effects.size();
    bool detached_mode_two_lookup_rejected=false;
    try { detached_mode_two_lookup.observe_far_byte({107,0x16bb,0x3294,0x4099,0x00}); }
    catch(const std::runtime_error&) { detached_mode_two_lookup_rejected=true; }
    assert(detached_mode_two_lookup_rejected
        &&detached_mode_two_lookup.checkpoint().last_sequence==106
        &&detached_mode_two_lookup.checkpoint().memory_effects.size()==lookup_effect_count);
    mode_two_extension.observe_far_byte({107,0x16bb,0x3294,0x4098,0x00});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_source_byte_boundary);
    assert(mode_two_extension.checkpoint().far_byte_boundary.source_offset==0x0171);
    mode_two_extension.observe_far_byte({108,0x16c8,0x4000,0x0171,0x7a});
    assert(mode_two_extension.checkpoint().state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_second_lookup_byte_boundary);
    assert(mode_two_extension.checkpoint().far_byte_boundary.source_offset==0x4098);
    mode_two_extension.observe_far_byte({109,0x16d0,0x3294,0x4098,0x00});
    const auto mode_two_pair=mode_two_extension.checkpoint();
    assert(mode_two_pair.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_mode_two_source_byte_boundary);
    assert(mode_two_pair.continuation_address==0x16b3);
    assert(mode_two_pair.far_byte_boundary.source_offset==0x0172);
    assert(mode_two_pair.memory_effects.back().explicit_segment);
    assert(mode_two_pair.memory_effects.back().offset==0x0170);
    assert(mode_two_pair.memory_effects.back().value==0);
    mode_two_dispatch.observe_far_word({100,0x144a,0x3294,0x001e,0x0030});
    const auto mode_two_run=mode_two_dispatch.checkpoint();
    assert(mode_two_run.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary);
    assert(mode_two_run.continuation_address==0x1428);
    assert(mode_two_run.far_byte_boundary.source_offset==0x001f);
    assert(mode_two_run.memory_effects.size()==18984);
    assert(mode_two_run.memory_effects.back().offset==0x0175);
    assert(mode_two_run.memory_effects.back().value==0x7a);
    encoded_first_title_record.observe_far_byte({99,0x1428,0x3294,0x001e,0xab});
    const auto encoded_xlat=encoded_first_title_record.checkpoint();
    assert(encoded_xlat.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_xlat_byte_boundary);
    assert(encoded_xlat.last_sequence==99);
    assert(encoded_xlat.continuation_address==0x1470);
    assert(encoded_xlat.far_byte_boundary.source_segment==0x3294);
    assert(encoded_xlat.far_byte_boundary.source_offset==0x0011);
    encoded_first_title_record.observe_far_byte({100,0x1470,0x3294,0x0011,0x10});
    const auto xlat_output=encoded_first_title_record.checkpoint();
    assert(xlat_output.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_first_loop_encoded_high_nibble_byte_boundary);
    assert(xlat_output.continuation_address==0x1428);
    assert(xlat_output.far_byte_boundary.source_offset==0x001e);
    assert(xlat_output.memory_effects.back().offset==0x0171);
    assert(xlat_output.memory_effects.back().value==0x8a);
    auto detached_first_title_second_byte=other_success;
    bool detached_first_title_second_byte_rejected=false;
    try { detached_first_title_second_byte.observe_far_byte(
        {97,0x13f2,0x3294,0x0006,0x03}); }
    catch(const std::runtime_error&) { detached_first_title_second_byte_rejected=true; }
    assert(detached_first_title_second_byte_rejected
        &&detached_first_title_second_byte.checkpoint().last_sequence==96
        &&detached_first_title_second_byte.checkpoint().memory_effects.size()==18977);
    other_success.observe_far_byte({97,0x13f2,0x3294,0x0005,0x03});
    const auto second_title_loop=other_success.checkpoint();
    assert(second_title_loop.state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_far_read_boundary
        &&second_title_loop.last_sequence==97
        &&second_title_loop.continuation_address==0x13aa
        &&second_title_loop.far_byte_observations.size()==4
        &&second_title_loop.far_byte_observations.back().byte==3
        &&second_title_loop.far_read_boundary.instruction_address==0x13aa
        &&second_title_loop.far_read_boundary.source_segment==0x3481
        &&second_title_loop.far_read_boundary.source_offset==0x001b
        &&second_title_loop.far_read_boundary.word_count==2
        &&second_title_loop.far_read_boundary.destination_offset==0x138c
        &&second_title_loop.memory_effects.size()==18980
        &&second_title_loop.memory_effects[18977].offset==0x1388
        &&second_title_loop.memory_effects[18977].value==3
        &&second_title_loop.memory_effects[18978].offset==0x010c
        &&second_title_loop.memory_effects[18978].value==0x02e0
        &&second_title_loop.memory_effects[18979].offset==0x0110
        &&second_title_loop.memory_effects[18979].value==0x02e0);
    auto detached_second_descriptor=other_success;
    bool detached_second_descriptor_rejected=false;
    try { detached_second_descriptor.observe_far_words(
        {98,0x13aa,0x3481,0x001b,0xc800,0x4001}); }
    catch(const std::runtime_error&) { detached_second_descriptor_rejected=true; }
    assert(detached_second_descriptor_rejected
        &&detached_second_descriptor.checkpoint().last_sequence==97
        &&detached_second_descriptor.checkpoint().memory_effects.size()==18980);
    other_success.observe_far_words({98,0x13aa,0x3481,0x001b,0x2a16,0x0000});
    const auto second_descriptor=other_success.checkpoint();
    assert(second_descriptor.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_record_word_read_boundary);
    assert(second_descriptor.last_sequence==98);
    assert(second_descriptor.continuation_address==0x13cd);
    assert(second_descriptor.far_word_observations.size()==5);
    assert(second_descriptor.far_word_observations.back().first_word==0x2a16);
    assert(second_descriptor.far_word_observations.back().second_word==0x0000);
    assert(second_descriptor.far_read_boundary.instruction_address==0x13cd);
    assert(second_descriptor.far_read_boundary.source_segment==0x32a1);
    assert(second_descriptor.far_read_boundary.source_offset==0x001e);
    assert(second_descriptor.memory_effects.size()==18982);
    assert(second_descriptor.memory_effects[18980].offset==0x138c);
    assert(second_descriptor.memory_effects[18980].value==6);
    assert(second_descriptor.memory_effects[18981].offset==0x138e);
    assert(second_descriptor.memory_effects[18981].value==0x32a1);
    auto detached_second_record_word=other_success;
    bool detached_second_record_word_rejected=false;
    try { detached_second_record_word.observe_far_word(
        {99,0x13cd,0x32a1,0x001f,0x2468}); }
    catch(const std::runtime_error&) { detached_second_record_word_rejected=true; }
    assert(detached_second_record_word_rejected
        &&detached_second_record_word.checkpoint().last_sequence==98
        &&detached_second_record_word.checkpoint().far_single_word_observations.size()==6);
    other_success.observe_far_word({99,0x13cd,0x32a1,0x001e,0x2468});
    const auto second_record_second_word=other_success.checkpoint();
    assert(second_record_second_word.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_word_read_boundary);
    assert(second_record_second_word.last_sequence==99);
    assert(second_record_second_word.continuation_address==0x13d0);
    assert(second_record_second_word.far_read_boundary.source_segment==0x32a1);
    assert(second_record_second_word.far_read_boundary.source_offset==0x001c);
    assert(second_record_second_word.far_single_word_observations.back().word==0x2468);
    other_success.observe_far_word({100,0x13d0,0x32a1,0x001c,0x0010});
    const auto second_record_third_word=other_success.checkpoint();
    assert(second_record_third_word.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_third_word_read_boundary);
    assert(second_record_third_word.continuation_address==0x13e2);
    assert(second_record_third_word.far_read_boundary.source_segment==0x32a1);
    assert(second_record_third_word.far_read_boundary.source_offset==0x001a);
    assert(second_record_third_word.memory_effects.back().offset==0x133b);
    assert(second_record_third_word.memory_effects.back().value==0x4680);
    auto compact_second_record=other_success;
    other_success.observe_far_word({101,0x13e2,0x32a1,0x001a,0x0080});
    const auto second_record_first_byte=other_success.checkpoint();
    assert(second_record_first_byte.state
        ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_byte_read_boundary);
    assert(second_record_first_byte.continuation_address==0x13e9);
    assert(second_record_first_byte.far_byte_boundary.source_segment==0x32a1);
    assert(second_record_first_byte.far_byte_boundary.source_offset==0x0007);
    assert(second_record_first_byte.memory_effects.back().offset==0x138a);
    assert(second_record_first_byte.memory_effects.back().value==0x4600);
    // The executable/library identities above are genuine media. These raw
    // external-byte cases exercise arithmetic; they are not captured values.
    for(const auto invalid : std::vector<eon::MillenniumDosTitleFarByteObservation>{
        {101,0x13e9,0x32a1,0x0007,0xff},
        {102,0x13ea,0x32a1,0x0007,0xff},
        {102,0x13e9,0x3c81,0x0001,0xff},
        {102,0x13e9,0x32a1,0x0008,0xff}}){
        auto detached=other_success;
        bool rejected=false;
        try { detached.observe_far_byte(invalid); }
        catch(const std::runtime_error&) { rejected=true; }
        const auto after=detached.checkpoint();
        assert(rejected&&after.state==second_record_first_byte.state
            &&after.last_sequence==second_record_first_byte.last_sequence
            &&after.memory_effects.size()==second_record_first_byte.memory_effects.size()
            &&after.far_byte_observations.size()==second_record_first_byte.far_byte_observations.size());
    }
    for(const auto raw : {std::uint8_t{0},std::uint8_t{0xff}}){
        auto continued=other_success;
        continued.observe_far_byte({102,0x13e9,0x32a1,0x0007,raw});
        const auto after=continued.checkpoint();
        assert(after.state==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_second_byte_read_boundary
            &&after.last_sequence==102&&after.continuation_address==0x13f2
            &&after.far_byte_boundary.instruction_address==0x13f2
            &&after.far_byte_boundary.source_segment==0x32a1
            &&after.far_byte_boundary.source_offset==0x000a
            &&after.far_byte_boundary.destination_offset==0x1388);
        assert(after.memory_effects.size()==second_record_first_byte.memory_effects.size()+1
            &&after.memory_effects.back().instruction_address==0x13ee
            &&after.memory_effects.back().offset==0x1389
            &&after.memory_effects.back().value==static_cast<std::uint8_t>(raw+1U));
        continued.observe_far_byte({103,0x13f2,0x32a1,0x000a,0});
        assert(continued.checkpoint().state
            ==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_local_return_boundary
            &&continued.checkpoint().continuation_address==0x1405);
    }
    // Synthetic raw count and bytes, connected through the genuine second
    // descriptor. These do not describe a captured display or decoder format.
    compact_second_record.observe_far_word({101,0x13e2,0x32a1,0x001a,0x467d});
    auto zero_limit_record=compact_second_record;
    zero_limit_record.observe_far_byte({102,0x13e9,0x32a1,0x0007,0xff});
    zero_limit_record.observe_far_byte({103,0x13f2,0x32a1,0x000a,2});
    zero_limit_record.observe_far_byte({104,0x1419,0x32a1,0x0022,0xfe});
    zero_limit_record.observe_far_byte({105,0x1428,0x32a1,0x0023,0});
    zero_limit_record.observe_far_byte({106,0x1470,0x32a1,0x000b,3});
    assert(zero_limit_record.checkpoint().memory_effects.back().value==1);
    compact_second_record.observe_far_byte({102,0x13e9,0x32a1,0x0007,3});
    compact_second_record.observe_far_byte({103,0x13f2,0x32a1,0x000a,2});
    assert(compact_second_record.checkpoint().far_byte_boundary.source_offset==0x0022);
    compact_second_record.observe_far_byte({104,0x1419,0x32a1,0x0022,1});
    const auto second_payload=compact_second_record.checkpoint();
    std::uint16_t expected_second_segment=0;
    for(const auto& effect : second_record_first_byte.memory_effects)
        if(!effect.explicit_segment&&effect.segment==0&&effect.offset==0x010e
            &&effect.width==eon::MillenniumDosTitleInitializationEffectWidth::word)
            expected_second_segment=effect.value;
    assert(expected_second_segment==0x4000);
    bool observed_distinct_library_byte=false;
    for(const auto& effect : second_record_first_byte.memory_effects){
        if(effect.instruction_address==0x057c){
            assert(effect.explicit_segment);
            if(effect.offset==0x010e&&effect.segment==0x3000){
                observed_distinct_library_byte=true;
                assert(effect.width==eon::MillenniumDosTitleInitializationEffectWidth::byte
                    &&effect.value==title_library.at(0x010e));
            }
        }
    }
    assert(observed_distinct_library_byte);
    assert(second_payload.memory_effects.back().offset==0x02e0
        &&second_payload.memory_effects.back().explicit_segment
        &&second_payload.memory_effects.back().segment==expected_second_segment
        &&second_payload.memory_effects.back().value==1);
    compact_second_record.observe_far_byte({105,0x1428,0x32a1,0x0023,0x10});
    assert(compact_second_record.checkpoint().far_byte_boundary.source_offset==0x000b);
    auto stale_lookup=compact_second_record;
    bool stale_lookup_rejected=false;
    try { stale_lookup.observe_far_byte({106,0x1470,0x32a1,0x0008,1}); }
    catch(const std::runtime_error&) { stale_lookup_rejected=true; }
    assert(stale_lookup_rejected&&stale_lookup.checkpoint().last_sequence==105
        &&stale_lookup.checkpoint().memory_effects.size()==compact_second_record.checkpoint().memory_effects.size()
        &&stale_lookup.checkpoint().state==compact_second_record.checkpoint().state
        &&stale_lookup.checkpoint().continuation_address==compact_second_record.checkpoint().continuation_address
        &&stale_lookup.checkpoint().register_effects.size()==compact_second_record.checkpoint().register_effects.size()
        &&stale_lookup.checkpoint().far_byte_observations.size()==compact_second_record.checkpoint().far_byte_observations.size()
        &&stale_lookup.checkpoint().far_byte_boundary.source_offset==compact_second_record.checkpoint().far_byte_boundary.source_offset);
    compact_second_record.observe_far_byte({106,0x1470,0x32a1,0x000b,1});
    assert(compact_second_record.checkpoint().memory_effects.back().offset==0x02e1
        &&compact_second_record.checkpoint().memory_effects.back().segment==expected_second_segment);
    compact_second_record.observe_far_byte({107,0x1428,0x32a1,0x0023,0x10});
    assert(compact_second_record.checkpoint().far_byte_boundary.source_offset==0x000c);
    compact_second_record.observe_far_byte({108,0x1470,0x32a1,0x000c,1});
    const auto second_complete=compact_second_record.checkpoint();
    assert(second_complete.state==eon::MillenniumDosTitleInitializationState::post_descriptor_second_loop_decoded_record_boundary
        &&second_complete.continuation_address==0x1488
        &&second_complete.memory_effects.back().offset==0x02e2
        &&second_complete.memory_effects.back().segment==expected_second_segment
        &&second_complete.memory_effects.back().value==3);
    assert(second_complete.boundary.call_address==second_payload.boundary.call_address
        &&second_complete.boundary.result_observed==second_payload.boundary.result_observed);
    other_mode.observe_dos_memory_result({28,0x1b3f,0x1b41,true,0x8000,0,1});
    const auto allocation_failure=other_mode.checkpoint();
    assert(allocation_failure.state
        ==eon::MillenniumDosTitleInitializationState::allocation_failure_boundary
        &&allocation_failure.failure_address==0x1c6a
        &&allocation_failure.dos_results.size()==4
        &&allocation_failure.memory_effects.size()==8
        &&allocation_failure.memory_effects[5].offset==0x1aa2
        &&allocation_failure.memory_effects[5].value==0x7000
        &&allocation_failure.memory_effects[6].offset==0x010e
        &&allocation_failure.memory_effects[6].value==0x8000
        &&allocation_failure.memory_effects[7].offset==0x1a9c
        &&allocation_failure.memory_effects[7].value==0x8000);
    bool detached_initialization_rejected=false;
    try {
        eon::MillenniumDosTitleInitializationSession detached(titles,0x2468,2);
        detached.execute_exact_startup(4,0x1b80,0x1b95,0x0122,0x91);
    } catch(const std::runtime_error&) { detached_initialization_rejected=true; }
    assert(detached_initialization_rejected);
    bool detached_result_rejected=false;
    try {
        eon::MillenniumDosTitleInitializationSession detached(titles,0x2468,2);
        detached.execute_exact_startup(3,0x1b80,0x1b95,0x0122,0x91);
        detached.observe_private_interrupt_result({4,0x0128,0x0129,0,0});
    } catch(const std::runtime_error&) { detached_result_rejected=true; }
    assert(detached_result_rejected);
    bool detached_callee_rejected=false;
    try {
        eon::MillenniumDosTitleInitializationSession detached(titles,0x2468,2);
        detached.execute_exact_startup(3,0x1b80,0x1b95,0x0122,0x91);
        detached.observe_private_interrupt_result({4,0x0127,0x0129,0x0101,0});
        detached.execute_selected_callee_start(5,0x1bb2,0x1ada);
    } catch(const std::runtime_error&) { detached_callee_rejected=true; }
    assert(detached_callee_rejected);
    bool detached_second_result_rejected=false;
    try {
        eon::MillenniumDosTitleInitializationSession detached(titles,0x2468,2);
        detached.execute_exact_startup(3,0x1b80,0x1b95,0x0122,0x91);
        detached.observe_private_interrupt_result({4,0x0127,0x0129,0x0101,0});
        detached.execute_selected_callee_start(5,0x1bad,0x1ac6);
        detached.observe_selected_callee_private_interrupt_result(
            {6,0x0127,0x0129,0x1ae5,0,0});
    } catch(const std::runtime_error&) { detached_second_result_rejected=true; }
    assert(detached_second_result_rejected);
    bool duplicate_bios_rejected=false;
    try {
        initialization.observe_bios_palette_result(
            {24,0x046d,0x046f,0,0},titles);
    } catch(const std::runtime_error&) { duplicate_bios_rejected=true; }
    assert(duplicate_bios_rejected);
}
