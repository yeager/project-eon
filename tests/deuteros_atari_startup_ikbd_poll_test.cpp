#include "engine/deuteros_atari_startup_ikbd_poll.hpp"
#include "data/zip_archive.hpp"
#include <cassert>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc!=2 || !std::filesystem::exists(argv[1])) return 77;
    const auto disk=eon::extract_verified_asset_by_sha256(argv[1],
        "a9318feb83ff34b79f5a5ea1e5ffcb45828e4432ac75a859f55c3de97d724c93",
        "aba874134807360ccde0ff98d6b82a965f57dcae5800b5b54394472522ef5bee");
    assert(disk);
    auto bad=*disk;
    bad[0]^=1;
    assert(!eon::AtariStartupIkbdPoll::begin(bad));
    const auto poll=eon::AtariStartupIkbdPoll::begin(*disk);
    assert(poll);
    eon::AtariStartupIkbdState rejected{1,2,3,4};
    assert(!poll->poll(rejected,0,9,0) && rejected.previous_scan==2);
    std::vector<std::uint8_t> transcript;
    for (unsigned scan=0;scan<256;++scan)
        for (const unsigned caps:{0,1})
            for (const bool same:{false,true})
                for (const unsigned joy:{0,128})
                    for (const unsigned previous_joy:{0,128}) {
                        eon::AtariStartupIkbdState state{
                            static_cast<std::uint8_t>(caps),
                            static_cast<std::uint8_t>(same ? scan : 0),
                            static_cast<std::uint8_t>(previous_joy),0x55};
                        const auto key=poll->poll(state,1,scan,joy);
                        assert(key);
                        transcript.insert(transcript.end(),{*key,state.caps,state.previous_scan,
                            state.previous_joystick,state.last_key});
                    }
    assert(eon::to_hex(eon::sha256(transcript))==
        "07e3ef3572619264f22c01230ca6a29d0e9be7e02dd5b5f83b8a76d1d952ead2");
}
