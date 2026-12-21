#include "engine/deuteros_atari_intro_selector2_loader.hpp"
#include "engine/deuteros_atari_intro_selector2.hpp"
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
    using Exchange = eon::AtariIntroSelector2Exchange;
    using Phase = eon::AtariIntroSelector2Phase;
    assert(!Exchange::begin(*disk1, 0, 0x26a00, 0));
    assert(!Exchange::begin(*disk1, 1, 0x26a00, 1));
    assert(!Exchange::begin(*disk1, 1, 0x26a42, 0));
    assert(!Exchange::begin(*disk2, 1, 0x26a00, 0));
    auto exchange = Exchange::begin(*disk1, 1, 0x26a00, 0);
    assert(exchange && exchange->phase() == Phase::menu_key);
    // Distinct owned test bytes exercise the source RAM copy direction.
    std::vector<std::uint8_t> workspace(0x9392);
    for (std::size_t i = 0; i < workspace.size(); ++i)
        workspace[i] = static_cast<std::uint8_t>(i ^ (i >> 8U));
    assert(!exchange->finish(*disk1, *disk2, workspace));
    exchange->poll_key(true);
    assert(exchange->phase() == Phase::menu_key);
    exchange->poll_key(false);
    exchange->poll_key(true);
    assert(exchange->phase() == Phase::disk_prompt);
    assert(!exchange->select_disk2(*disk1));
    assert(exchange->select_disk2(*disk2));
    exchange->poll_key(true);
    assert(exchange->phase() == Phase::disk_prompt);
    exchange->poll_key(false);
    exchange->poll_key(true);
    assert(exchange->phase() == Phase::admitted);
    assert(!exchange->finish(*disk1, *disk2, {}));
    auto receipt = exchange->finish(*disk1, *disk2, workspace);
    assert(receipt && receipt->source_address() == 0x271f8 && receipt->copy_destination() == 0x57a00);
    assert(std::equal(workspace.begin(), workspace.end(), receipt->saved_b006().begin()));
    assert(receipt->generation() == 1 && receipt->selector() == 2);
    assert(!exchange->finish(*disk1, *disk2, workspace));
    assert(eon::read_atari_state2_disk(*disk1, *disk2, receipt->generation(), receipt->selector()));
    assert(!eon::project_atari_intro_selector2_loader(*receipt,*disk1,*disk2,0,false));
    assert(!eon::project_atari_intro_selector2_loader(*receipt,*disk1,*disk2,0x71100,false));
    assert(!eon::project_atari_intro_selector2_loader(*receipt,*disk1,*disk2,0,true));
    const auto loaded=eon::project_atari_intro_selector2_loader(*receipt,*disk1,*disk2,0x71100,true);
    assert(loaded && loaded->stop_before==0x13200 && loaded->incoming_d0==2 && loaded->table_entry==0x1f50);
    assert(eon::to_hex(eon::sha256(loaded->game))=="78b1755e6bdd25de58c969a1a471d6247f55181565ef111d496bb8bb1bf9714c");
}
