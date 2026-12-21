#include "engine/deuteros_atari_state2_initial.hpp"
#include "engine/deuteros_atari_psg_control.hpp"
#include "engine/deuteros_atari_state2_resume.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    const auto disk1 = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    const auto disk2 = eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(disk1 && disk2);
    assert(!eon::read_atari_state2_disk(*disk1, *disk2, 0, 2));
    assert(!eon::read_atari_state2_disk(*disk1, *disk2, 9, 1));
    assert(!eon::read_atari_state2_disk(*disk1, *disk1, 9, 2));
    assert(!eon::read_atari_state2_disk(*disk2, *disk1, 9, 2));
    assert(!eon::read_atari_state2_disk(*disk1, {}, 9, 2));
    const auto load = eon::read_atari_state2_disk(*disk1, *disk2, 9, 2);
    assert(load && load->boot_signature == 0x8b632804 && load->requested_bytes == 0x13b36);
    assert(load->game.size() == 0x4800 && load->header_read.size() == 0x400
        && load->payload.size() == 0x13c00);
    const auto frame = eon::project_atari_state2_first_frame(*load);
    assert(frame && frame->generation == 9 && frame->stop_before_address == 0x155c4);
    assert(frame->palette_address == 0x273a2 + 0xa8c && frame->sound_address == 0x273a2 + 0x176c);
    assert(frame->sound_number == 2);
    assert(eon::to_hex(eon::sha256(frame->slots)) ==
        "29e9c2eae6f9ce9d314aed86323173a1ed67f731cd120495b985a0bb7db68fd4");
    assert(eon::to_hex(eon::sha256(frame->screen)) ==
        "0c92bddb4e96f3ea9ec9f0f64a668255a6c15527ac09f6f119cafde60c7c4a39");
    assert((frame->required_services == std::array<std::uint32_t, 3>{0x15236, 0x155d6, 0x14afe}));
    auto sound = eon::DeuterosAtariPsgControl::create_state2(*load);
    assert(sound && sound->playing());
    assert(eon::to_hex(eon::sha256(sound->control_snapshot())) ==
        "b5327eca960cd90dc9f69f1eeadb51548a3a6d4ac72adfd68f872405944d322e");
    assert(sound->tick_vbl());
    assert(eon::to_hex(eon::sha256(sound->control_snapshot())) ==
        "79e9e27cba37fb11d4079102212c52cc23761c45ccbb2ffd1fb321d77b2b52a3");
    for (unsigned i = 1; i < 512; ++i) assert(sound->tick_vbl());
    assert(eon::to_hex(eon::sha256(sound->control_snapshot())) ==
        "43aa15056c66e233ac395f828d98abb8e414a1f82d5767f2388ffb5795d3216f");
    assert(!eon::AtariState2Resume::create(*disk1, *disk2, 9, 1, 100));
    auto resume = eon::AtariState2Resume::create(*disk1, *disk2, 9, 2, UINT32_MAX - 3U);
    assert(resume && !resume->frame() && resume->vbl_slot() == 0x14a8e
        && resume->stop_before_address() == 0x155c4);
    assert(resume->deliver_first_vbl() && resume->frame());
    assert(resume->clock_200hz() == 0 && resume->stop_before_address() == 0x1390e
        && !resume->deliver_first_vbl());
    const auto control = resume->sound_control();
    assert(control && eon::to_hex(eon::sha256(*control)) ==
        "79e9e27cba37fb11d4079102212c52cc23761c45ccbb2ffd1fb321d77b2b52a3");
    auto damaged = *load;
    damaged.payload[0] ^= 1;
    assert(!eon::project_atari_state2_first_frame(damaged));
    assert(!eon::DeuterosAtariPsgControl::create_state2(damaged));
    auto wrong_disk = *disk2;
    wrong_disk[0x3fc] ^= 1;
    assert(!eon::read_atari_state2_disk(*disk1, wrong_disk, 9, 2));
}
