#pragma once

#include "engine/deuteros_amiga_callback_action_planar_eon.hpp"

namespace eon {

// $20372 uses the active sequence and the upper three phase bits to
// select a 3-byte by 16-row image. The hashes identify the source rows
// of each frame in copy order, independently of display contents.
inline constexpr std::array<std::array<std::string_view, 8>, 8> deuteros_vbl_sequence_images{{
    {{
        "cc6978a9308eb4c36ba4ea8cd40be515848337580782deb0078361d131d37d5b",
        "b37cdbad442c6e7722716f4bc527d717ae757fbebd48633dd5a69f3b66201e15",
        "02e87045c97daf52e4947d17030aa6dcb2bea3036e69d6be3137c5fbbf8ae5a6",
        "ed115d40e05dc7e412d0861ffe0a6df2727f31888f110b3f85a8aaf34896fd8d",
        "02a2f70e79f00d8e44a697b61eaf4026f5cf1b93836a9b9d5a01ccbb83f561b0",
        "4832a73715f19dc5df20f933db9ae87a82b3ffcb3d18cd858ad9aa4f74e45595",
        "58a36f68fa0360d4670865d688a149fd0251db954b2a35c28d47f8809d2c843a",
        "ac64f7c64faf0cada002b4b4a44a960fe84a5b1a7a18cf6dc4b8b52c13129b72"
    }},
    {{
        "0f9c47ba2285ad173558448d436c525a9018c99f369a4db74d87d830588e9029",
        "51bc61632db84dfc88304c521a5ddb410a5dc351775f7ea72e11941b6f1630c9",
        "846a9e8134050e4c5a49475ad5b40ebf164b54225050d5cfe2b462ae3ae7d1c9",
        "e840e7192633a627a011e9a3ec56747c546434b026363212ce367a835a1c29bb",
        "1585a75d32f0f17b4009e8442d50e909dfe1e2b53cd6874a219c6ef37c6e6890",
        "e840e7192633a627a011e9a3ec56747c546434b026363212ce367a835a1c29bb",
        "846a9e8134050e4c5a49475ad5b40ebf164b54225050d5cfe2b462ae3ae7d1c9",
        "51bc61632db84dfc88304c521a5ddb410a5dc351775f7ea72e11941b6f1630c9"
    }},
    {{
        "f39e186ad624b5d358c2435e5d9572963940fe3fc10dd2bd20f481a67efa7074",
        "4c25ab3b09e0aadd2c05acd4c3c4c5e0dd7f6ccaef2ce81b502808d0ac012ae8",
        "41b857360248c985bc5643df31fd124e79cd8ffdfdd81e459b94ef234d854a9d",
        "92cd027d9f7a022d9919ef3a5b1bccbfaaa44ae5362762f2430e49c10623da20",
        "36474ebf584fd744d4daaeb14028304b85843f68da3a7c43e7a70234056a588c",
        "f39e186ad624b5d358c2435e5d9572963940fe3fc10dd2bd20f481a67efa7074",
        "9441514fb4cc0854e0e009984c601250ec8dfb2f584d3febc1e9a49069404224",
        "97cce4518b151291923449b011759cf853fd5d4dfd347584695aae67005d88dc"
    }},
    {{
        "c6764707dcbe7d3647148f3c2957e280c462b228690736f3d923c42ffeb6212f",
        "f9f9501f155de78d5575b40db76c23d03bb8840b92d5d3e167e76c283a66834a",
        "c6764707dcbe7d3647148f3c2957e280c462b228690736f3d923c42ffeb6212f",
        "295179e7620d34e289c6f5ea8a84bf1701c57aacd77cea83c138e80be33e5755",
        "fd175626c660f309b110c6685409815e24a1a509c9c3e13a8da798812e107fc8",
        "4d7048e77189ab0e7f864e5de3bdb2a0b5acdbec816c69a8923673d5ac6d3c29",
        "e212d85fc330b91a738d2dea2366a2c312b1cf38f53cff70ed150f93f79f94bf",
        "4d7048e77189ab0e7f864e5de3bdb2a0b5acdbec816c69a8923673d5ac6d3c29"
    }},
    {{
        "96636601029b2a25c73dce21faad6e9987a6d5d4ef7aa2b67d4ad85408324efc",
        "7df5b113305e418fe60c8deb16808fca65496f39c82e8a7e9a500801b17eeedc",
        "02d94c1ef88e559c964d3464d866e86fae36fdd9008906c5e7ee76e9e6d62e03",
        "9e4d79f6e5ffc364307eb0c4da50549eb04b59762244048aa1b1d7a814d8f0dc",
        "f77d4d3fbad1c5276290033eaa5c8e1f511d16d72788ba6e4d9cfdecf6e7713a",
        "34f8c1dd067fd4cc2091c6c6280913a7f08e9b9cb124371b5f741132ef2fb3bd",
        "527af1ac8ffdf88f4b5e47b60e692cbec27923f952405c2c7cbf76a130f910e2",
        "c59fb6d872de2ac2b4bcbe77a9e2ca6599809d91d909ff071b22e7f1c17d9f60"
    }},
    {{
        "ba1332d81287e4b76e1ffbefa2aeafea38e50526b9474527d598f95dd73c2a83",
        "490b9fa5b5c7dba3f79fe72ace90f286036c6087fe857e2bbabcdebffccfdf18",
        "1fd437765ac869784cc863912d531dc7bb965af2884b42ab9e11ed5b2400e7cf",
        "25549617c027ce4eecd0822eeb44b951bbeecb64f2bc12f4c1a7e854f225887c",
        "c5af13149406d93d1f625b22d98cda731a7bb1417cad4cdb948feb5c596f361c",
        "f72f986047592e599d26d9149f92f7fe313c89856011df2ad653721a05045625",
        "15b21e5139378733cc7ffa0c7b3c4e593bbd0e989c599ef0b76a8dd4b72406c5",
        "916944a451452910a5952fa36a166ebf552179a77d1b6241728163fff2c63ff8"
    }},
    {{
        "31677127bdea50bbec9c3bf28033ecf41e4b6e9e0eb05e70d42361ab2b8a0433",
        "943bec9dd8045621844c0807713e9e17894c84abf7952742dd3bb95f22c5e12c",
        "2362b318feb5c730280d5ec306117ac60dedfd0788b72705c2f5a903a93df726",
        "692c7d868c55a2dfce07624f538c0e4223f426fec263a23a35dc01bed6874b25",
        "791246d23cc9a4b7e044358cb3241fbdd33ea71bb54198b6f69726c147de544e",
        "d48b0d6929dfbc9d9dd24e7bd206b95c7915b14b22d6200eec0745d0d25c7c01",
        "bf5621c8be1c8d62934c08c2a6848a9e4a98bd4c9b07e4cdfb67812719f4e71b",
        "80671d880e162559c3c05515c1a24ade7b75808ad4c808a68242799f3dbef967"
    }},
    {{
        "176d9d03b0d5e1a60e0e66831e898eafd7400dc7ad7cb283668e2333a7d464e2",
        "3305056c59f1a02ec985887374b776d6142425bfd2fb3b6d358f21e96ae41dae",
        "1dac3cff4f36f079777b0b9de5954b3c98d353c5e284c75082baa90014e93f1a",
        "8b84f2f9abd70131f9a1252c48564915705dcafa5e2a817883139c7b8c9bbc79",
        "3f5c889b142dcde52096387be02343b5c3c5b8f5a3b562b070571e14e2fe1219",
        "a68d984b7092cbbe65d1dc0248987494f3d62428098628d79130a07affc4ed15",
        "a66b1e2f24e2415f01ed801ce1fd4d8ddaa4a754f155050dabc8d3871faa4556",
        "da618992592853ea14884b942e34421a0ded1553fed47292e819dad784cbc033"
    }}
}};

[[nodiscard]] inline bool draw_deuteros_amiga_vbl_sequence(
    std::uint64_t generation, std::uint64_t pulse, std::uint8_t phase,
    const DeuterosAmigaGraphicsEonCheckpoint& graphics, NativeRuntimeMemory& memory) {
    using namespace deuteros_action_button_detail;
    const auto sequence = read(memory, 0x202bc, 2);
    if (!generation || !pulse || generation != graphics.generation || (phase & 7U)
        || read(memory, 0x202ba, 1) != phase || !sequence || !*sequence || *sequence > 8
        || graphics.display_byte_count != 0x7d00
        || static_cast<std::uint64_t>(graphics.display_base) + 0x7d00U > 0x1000000U
        || read(memory, 0x410d8, 4) != graphics.display_base || read(memory, 0x42086, 4) != 0x22748
        || !matches(memory, 0x20372, 0x32, "5e7847e20e047bdd0900fafe8ac959d4b21f934ed0a94c8fa46654804a06be0f")
        || !matches(memory, 0x20a14, 32, "972b54c64d95b17049337ffb96e7a5c98b32f332e4b8e29d59ef6f83578591bb")
        || !matches(memory, 0x41a68, 0x56, "4a5f97b6de4b66f79ed2cbb2d74d052c215813b5cf4ffb9c9119d4e29d9052d8")
        || !matches(memory, 0x41b24, 0x2a, "617f61c21c0657b6b8bccc2df9bbeee455f12a049831624f42e69c5cfbe722ec"))
        return false;
    const auto group = *sequence - 1U, frame = (phase & 63U) >> 3U;
    const auto detail = read(memory, 0x20a16U + group * 4U, 2);
    if (!detail) return false;
    const auto offset = (*detail >> 8U) + (*detail & 255U) * 0x28U;
    if (offset + 15U * 0x28U + 3U > 0x1f40U) return false;
    const auto source = 0x422faU + 0x22748U + 4U + group * 0x700U + frame * 12U;
    std::vector<std::uint8_t> pixels;
    pixels.reserve(192);
    for (std::uint32_t row = 0; row < 16; ++row) {
        const auto bytes = memory.read_linear_range(source + row * 0x70U, 12);
        if (!bytes) return false;
        pixels.insert(pixels.end(), bytes->begin(), bytes->end());
    }
    if (to_hex(sha256(pixels)) != deuteros_vbl_sequence_images[group][frame]) return false;
    NativeRuntimeEffectBatch effects{"deuteros-vbl-sequence-" + std::to_string(generation)
        + "-" + std::to_string(pulse), true, {}};
    for (std::uint32_t row = 0; row < 16; ++row)
        for (std::uint32_t column = 0; column < 3; ++column)
            for (std::uint32_t plane = 0; plane < 4; ++plane) {
                const auto address = graphics.display_base + offset + row * 0x28U + column + plane * 0x1f40U;
                if (!memory.read_linear_range(address, 1)) return false;
                effects.effects.push_back({effects.effects.size() + 1U,
                    {NativeRuntimeAddressSpace::linear, std::nullopt, address},
                    MemoryTransferElementWidth::byte, NativeRuntimeByteOrder::big_endian,
                    pixels[row * 12U + column * 4U + plane]});
            }
    return memory.apply(effects).accepted;
}

} // namespace eon
