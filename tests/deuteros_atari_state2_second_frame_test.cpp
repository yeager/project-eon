#include "engine/deuteros_atari_state2_second_frame.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>
int main(int argc, char** argv) {
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    auto a=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    auto b=eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(a && b);
    const auto load=eon::read_atari_state2_disk(*a,*b,1,2);
    auto first=eon::project_atari_state2_first_frame(*load); assert(first);
    auto second=eon::project_atari_state2_second_frame(*load,*first); assert(second);
    assert(eon::to_hex(eon::sha256(second->slots)) ==
        "740d37904229bbb5e1802a197742b29d93bec4ae608a67a7bd90c398b40183c0");
    assert(eon::to_hex(eon::sha256(second->screen)) ==
        "3ac22b023803aa7b575078441d324ca62cf836ef7f7c5975ff32883ddfcb309b");
    assert(second->display_flag==1 && second->palette_address==0x27e4e);
    first->slots[0]^=1; assert(!eon::project_atari_state2_second_frame(*load,*first));
}
