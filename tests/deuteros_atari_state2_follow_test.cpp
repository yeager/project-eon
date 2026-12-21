#include "engine/deuteros_atari_state2_follow.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc != 3 || !std::filesystem::exists(argv[1]) || !std::filesystem::exists(argv[2])) return 77;
    const auto a = eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    const auto b = eon::extract_verified_asset_by_sha256(argv[2],
        "7842adb599dbc4cf79827e31e912740f259af45718c124d5806e1c8860f2253d",
        "5501ce3fd79c9b37cf695692a8012267db23dacd8a2cc64c0c7b7e4305971193");
    assert(a && b);
    const auto load=eon::read_atari_state2_disk(*a,*b,1,2);
    assert(load);
    const auto first = eon::project_atari_state2_first_frame(*load);
    assert(first);
    const auto second = eon::project_atari_state2_second_frame(*load, *first);
    assert(second);
    eon::AtariState2FollowState state{*second};
    // Independent 68000 source execution checkpoints, with source VBLs and
    // palette traps observed. No source pixels or executable bytes are stored.
    struct Checkpoint {
        unsigned frame;
        const char* screen;
        const char* slots;
        unsigned palette;
    };
    constexpr Checkpoint checks[] = {
        {3, "3ac22b023803aa7b575078441d324ca62cf836ef7f7c5975ff32883ddfcb309b",
            "90ef97f8880d57433ab68840d52259210b384a098c6b2f12804a911c8100b5ef", 0x27e6e},
        {4, "3ac22b023803aa7b575078441d324ca62cf836ef7f7c5975ff32883ddfcb309b",
            "1a4eafd6449e1b6821f2ed52de48e7770b3169f167cbc2bef87a9a7993231bdd", 0x27e8e},
        {50, "3ac22b023803aa7b575078441d324ca62cf836ef7f7c5975ff32883ddfcb309b",
            "801c4fea5127684b8ea05bddd2357b83f43a6ffcffe362f443c5714f3ede6586", 0x2802e},
        {100, "34ee2f6ee31f96249980dd8ac777238a259051e908fe10ff4f4f036c46e3635b",
            "a428aaed6623a433d57647d0d92082a8aec48f71fd74dfcbe2353dfae8032143", 0x2802e},
        {150, "4f7dae429452bfe9fc4722059003b08a76bf25d6e23966a1da4a375553effa9f",
            "4c980e8040deacd8c943b3f621e7a67b6deb30bc6ef3feb7056890bf1becc020", 0x2802e},
        {200, "02f5b189974debf70b180ec72509b02a3bdea00f11fc723edeb1b428431917d6",
            "0ab6fd8b9de0a4a5192b9989981b0759510776dc5fdd0364ea4e9eae4a230712", 0x2802e}
    };
    unsigned checkpoint = 0;
    for (unsigned frame = 3; frame <= 200; ++frame) {
        auto next = eon::advance_atari_state2_follow(*load, state, static_cast<std::uint16_t>(frame-1));
        assert(next && next->frame.display_flag == 1);
        if (frame == checks[checkpoint].frame) {
            const auto& c = checks[checkpoint++];
            assert(eon::to_hex(eon::sha256(next->frame.screen)) == c.screen);
            assert(eon::to_hex(eon::sha256(next->frame.slots)) == c.slots);
            assert(next->frame.palette_address == c.palette);
        }
        state = std::move(*next);
    }
    assert(checkpoint == std::size(checks));
    auto damaged = *load;
    damaged.payload[0] ^= 1;
    assert(!eon::advance_atari_state2_follow(damaged, state, 200));
}
