#pragma once

#include "engine/deuteros_amiga_shuttle_cargo_eon.hpp"

namespace eon {

// Kind one branches from $307fa to $30830. The indexed stream sets the
// position and colour before drawing the label. Stop before the duration call.
[[nodiscard]] inline bool advance_deuteros_shuttle_eta_eon(NativeRuntimeMemory& memory,
    std::uint32_t record, const DeuterosShuttleFuelEon& fuel, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2), display = read(memory, 0x1f168, 4);
    const bool en = language == 0xc33, fr = language == 0xd0c, de = language == 0xd22;
    const auto stream = en ? 0x1d774U : fr ? 0x1d880U : 0x1d8cfU;
    if (identity.empty() || !(en || fr || de) || fuel.stop_before != 0x307fa
        || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record, 2) != 0
        || read(memory, record + 2, 2) != 1 || read(memory, record + 7, 1) != 0
        || !display || *display < 0x70000U || *display > 0x1000000U - 0x7d00U
        || fuel.free_position != *display + 0x290U || read(memory, 0x1f974, 4) != *display + 0x3d0U
        || read(memory, 0x1f978, 4) != *display + 0x3d0U || read(memory, 0x1faec, 2) != 0x1002
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f93c || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f97c, 4) != 0x1c482
        || read(memory, 0x1c482 + 2U*0xfeU, 2) != stream - 0x1c482U)
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x307fa, 0x40, "6834c3a75b54ae9687b692953487c2404fe9db8fbf38b83f962456083068d6de"},
        {0x1ff08, 0xc0, "5bfb08542243cbecc925ba1d6c8cc78aba60f5dceb92e2569ae3902de7d46022"},
        {0x1fbce, 0x18, "2e3e72a406b9cc938d7429a29c7bdd70ab89e0683a6898df77226306d83269c9"},
        {0x1f9f6, 0xa, "09f064934c7b1f243d1889420eddf16bc8fde118f901333d0febf6ab57f3c948"},
        {0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"},
        {stream, 13, en ? "de8bb648a4f54433757d9390bef97c3f007fdc1f2851d155ae62176ac447019b"
            : fr ? "daf59bb771b4ab375b39edd400dd9025be7540f83aca81227bb47f9434cc0629"
                 : "3d750ec19e24c6f9cb79df16fb59e0cbd31e26597ee594cd1e28ac2e9abf46fd"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg = memory.read_linear_range(0x1f904, 8), text = memory.read_linear_range(stream, 13);
    if (!font || !fg || !text || !read(memory, record + 8, 2)) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t value) {
        batch.effects.push_back({batch.effects.size()+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,NativeRuntimeByteOrder::big_endian,value});
    };
    const auto position = *display + 22U*160U + 16U;
    for (unsigned x=0;x<4;++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
        const auto at=position+x+y*40U+p*0x1f40U;
        const auto old=read(memory,at,1);
        const auto ch=(*text)[5U+x];
        if (!old || ch<0x20 || ch>0x7e) return false;
        const auto bits=(*font)[(ch-0x20U)*8U+y];
        add(at,W::byte,(*old & static_cast<std::uint8_t>(~bits)) | ((*fg)[2U*p+1U]&bits));
    }
    add(0x1f96c,W::longword,0x1f904);
    add(0x1f974,W::longword,*display+24U*160U+16U);
    return memory.apply(batch).accepted;
}

} // namespace eon
