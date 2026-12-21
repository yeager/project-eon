#include "engine/deuteros_atari_intro_start_choice.hpp"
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
    using Choice = eon::AtariIntroStartChoice;
    assert(!Choice::begin(*disk1, 0, 0x27b7a, 0));
    assert(!Choice::begin(*disk1, 1, 0x26a00, 0));
    assert(!Choice::begin(*disk1, 1, 0x27b7a, 2));
    assert(!Choice::begin(*disk2, 1, 0x27b7a, 0));
    auto choice = Choice::begin(*disk1, 1, 0x27b7a, 0);
    assert(choice && !choice->project_image());
    choice->poll_key('2');
    assert(!choice->selection());
    choice->poll_key(0);
    choice->poll_key('4');
    assert(!choice->selection());
    choice->poll_key('2');
    assert(choice->selection() == 2);
    choice->poll_key('3');
    assert(choice->selection() == 2);
    const auto image = choice->project_image();
    const auto graphics = eon::read_deuteros_atari_physical_raw_range(*disk1, 0x10e00, 0x5200);
    assert(image && graphics && image->size() == 0x2880);
    assert(eon::to_hex(eon::sha256(*image))
        == "25b32a8ecc7e9e5bb492b6ec75b800bd97577b5598988dd873459b6661947f6c");
    assert(std::equal(image->begin(), image->end(), graphics->begin()));
    assert(!choice->project_two_after_disk_check(*disk1, 0));
    assert(!choice->project_two_after_disk_check(*disk2, 1));
    const auto data = choice->project_two_after_disk_check(*disk2, 0);
    const auto source = eon::read_deuteros_atari_physical_raw_range(*disk2, 0x13200, 0x1200);
    assert(data && source && data->size() == 0xe00);
    assert(eon::to_hex(eon::sha256(*data))
        == "178b46ea4d15c735ba64309dbe714118b87527351672d6205b5c41eef99270f0");
    assert(std::equal(data->begin(), data->end(), source->begin()));
    auto third = Choice::begin(*disk1, 2, 0x27b7a, 0);
    assert(third);
    third->poll_key(0);
    third->poll_key('3');
    const auto third_image = third->project_image();
    assert(third_image && std::equal(third_image->begin(), third_image->end(), graphics->begin() + 0x2880));
    assert(eon::to_hex(eon::sha256(*third_image))
        == "ec34a52b6d6a97764659a00774f99e30c1588a7353cfb87ec780ab0afeffed51");
    assert(!third->project_two_after_disk_check(*disk2, 0));
}
