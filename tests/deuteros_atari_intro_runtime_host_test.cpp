#include "engine/runtime_host.hpp"
#include "platform/game_data.hpp"

#include <algorithm>
#include <cassert>

int test_deuteros_atari_intro_runtime_host(const std::filesystem::path& root) {
    using namespace eon;
    ReleaseScanner scanner(root);
    while (!scanner.advance(64)) {}
    const auto release = std::find_if(scanner.releases().begin(), scanner.releases().end(),
        [](const auto& r) {
            return r.game == Game::deuteros && r.platform == Platform::atari_st
                && r.sha256 == "c6856d0a7ccda925289c60f0675e7aaed616f8a0289c74698e87e1ee11e6c653";
        });
    if (release == scanner.releases().end()) return 77;
    using Kind = DeuterosAtariIntroHostEventKind;
    using Result = DeuterosAtariIntroHostDisposition;
    RuntimeHost host;
    assert(!host.deuteros_atari_intro_snapshot());
    assert(!host.begin_deuteros_atari_intro());
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 4, false) == Result::rejected);
    LaunchRequest request;
    request.game = release->game;
    request.platform = release->platform;
    request.release_language = release->language;
    request.release_sha256 = release->sha256;
    assert(host.launch_direct(request, scanner.releases()).accepted());
    assert(!host.deuteros_atari_intro_snapshot());
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 4, false) == Result::rejected);
    host.set_input_suppressed(true);
    assert(!host.begin_deuteros_atari_intro());
    host.set_input_suppressed(false);
    assert(host.begin_deuteros_atari_intro());
    const auto initial = host.deuteros_atari_intro_snapshot();
    assert(initial && initial->waiting && !initial->restored && initial->sequence > 0);
    assert(initial->frame.width == 320 && initial->frame.height == 200
        && initial->frame.rgba.size() == 320U * 200U * 4U);
    assert(!host.begin_deuteros_atari_intro());
    host.set_input_suppressed(true);
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 4, false) == Result::rejected);
    host.set_input_suppressed(false);
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 4, true) == Result::ignored);
    const auto waiting = host.deuteros_atari_intro_snapshot();
    assert(waiting && waiting->waiting && waiting->frame.rgba == initial->frame.rgba);
    assert(host.submit_deuteros_atari_intro(Kind::key_up, 4, false) == Result::ignored);
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 4, false) == Result::restored);
    const auto restored = host.deuteros_atari_intro_snapshot();
    assert(restored && restored->restored && !restored->waiting
        && restored->sequence > initial->sequence);
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 5, false) == Result::rejected);
    host.begin_source_revocation();
    assert(!host.deuteros_atari_intro_snapshot() && !host.begin_deuteros_atari_intro());
    assert(host.submit_deuteros_atari_intro(Kind::key_down, 5, false) == Result::rejected);
    host.finish_source_revocation();
    assert(!host.deuteros_atari_intro_snapshot());
    return 0;
}
