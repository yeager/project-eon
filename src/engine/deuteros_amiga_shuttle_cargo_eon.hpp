#pragma once

#include "engine/deuteros_amiga_shuttle_fuel_eon.hpp"

namespace eon {

// $30720 takes the kind-one, clear-flags route. $3078c patches the
// text-position instruction; $30872 then prints $ca and $50 at $307fa.
[[nodiscard]] inline bool advance_deuteros_shuttle_cargo_eon(NativeRuntimeMemory& memory,
    std::uint32_t record, const DeuterosShuttleFuelEon& fuel, const std::string& identity) {
    using namespace deuteros_action_button_detail;
    using W = MemoryTransferElementWidth;
    const auto language = read(memory, 0x1c5da, 2);
    const bool en = language == 0xc33, fr = language == 0xd0c, de = language == 0xd22;
    const auto display = read(memory, 0x1f168, 4);
    const auto cargo = en ? 0x1d3c5U : fr ? 0x1d4bcU : 0x1d500U;
    const auto free = en ? 0x1cb0cU : fr ? 0x1cb51U : 0x1cb4cU;
    const auto free_size = fr ? 5U : 4U;
    if (identity.empty() || !(en || fr || de) || fuel.stop_before != 0x30720
        || record < 0x1a376 || record >= 0x1a376 + 16 * 0x18 || (record - 0x1a376) % 0x18
        || read(memory, 0x19d30, 4) != record || read(memory, record, 2) != 0
        || read(memory, record + 2, 2) != 1 || read(memory, record + 0xf, 1) != 0
        || read(memory, record + 7, 1) != 0 || !display || *display < 0x70000U
        || *display > 0x1000000U - 0x7d00U
        || fuel.status_position != *display + 21U*160U + 2U
        || read(memory, 0x1f974, 4) != fuel.status_position + (fr ? 12U : de ? 14U : 13U)
        || read(memory, 0x1f98c, 1) != 1 || read(memory, 0x1f98e, 1) != 0
        || read(memory, 0x1f99c, 4) != 0x1f46e || read(memory, 0x1f9a0, 4) != 1
        || read(memory, 0x1f96c, 4) != 0x1f95c || read(memory, 0x1f970, 4) != 0x1f8ec
        || read(memory, 0x1f97c, 4) != 0x1c482 || !read(memory, 0x1faec, 2)
        || read(memory, 0x1c482 + 2U*0xcaU, 2) != cargo - 0x1c482U
        || read(memory, 0x1c482 + 2U*0x50U, 2) != free - 0x1c482U)
        return false;
    for (const auto& [at, size, hash] : {
        std::tuple<std::uint32_t, std::size_t, std::string_view>{0x30720, 0x3c, "b912836bb2ec3a4bf3c8699c84e634667f61f73aad8e250a7f1185d68ce974de"},
        {0x3075e, 0x2e, "c52bda5ce26ac314ef212ded5d69cb767ee520338c997f56984b8e852d4f5398"},
        {0x3078c, 0x26, "a5276ce28a0766acc172017c87923465ce905f6faa5603eec91ef977224ab458"},
        {0x30872, 0x1a, "6d1792d1fc20e4616a8a7f6a803332ac084d1febfe99c879ac26162c3122d610"},
        {0x1faee, 0x10, "66e402b288ec8189c1f7972a8e855d427e58cf338157625a81654620c50ade51"},
        {0x1fb00, 0x3a, "617e05e145ee984b224a3e2c58bcc7dfaa0cf66b91dfff98ecda2d7aca94a660"},
        {cargo, 5, "902af9c6cfe25a0cdbb9f3c97ef63d2e1e83aacc3d82d3a399d54af573f2fb22"},
        {cargo+5U, de ? 8U : 7U, en || fr ? "9a081e216dc89d64b3091775430a177a8fdb30a64590a32ab67d61eb4c4134e2" : "23767deeda6190bf3e4a6b075fc07a4d4683d8eff539813e3dbc47b2044d28c9"},
        {free, free_size+1U, en ? "8bb596f26dae9ef2255fc7e99e068f072ecf8cc86b70deb58154bf6bcd1031e7"
            : fr ? "8157099f486ecc550d62566c831b07aa30e6415cd63f592997e0324ffdafe928"
                 : "d0d1498949149cddbff475dc4d05bb7a946709286299b3bdf110213d495fe81a"},
        {0x1fc22, 0xe8, "462ee99cb31e7973684e15bb0df26b6858f98384b888ca30671fb3928706c548"},
        {0x1f46e, 0x2f8, "78a226e56981c1853a2acab20513aa32966e5e45ec86fde0df8818fd99439438"}})
        if (!matches(memory, at, size, hash)) return false;
    const auto font = memory.read_linear_range(0x1f46e, 0x2f8);
    const auto fg1 = memory.read_linear_range(0x1f964, 8), fg2 = memory.read_linear_range(0x1f93c, 8);
    const auto stream = memory.read_linear_range(cargo, de ? 12U : 11U), value = memory.read_linear_range(free, free_size);
    if (!font || !fg1 || !fg2 || !stream || !value) return false;
    NativeRuntimeEffectBatch batch{identity, true, {}};
    const auto add = [&batch](std::uint32_t at, W width, std::uint32_t data) {
        batch.effects.push_back({batch.effects.size()+1U,
            {NativeRuntimeAddressSpace::linear,std::nullopt,at},width,NativeRuntimeByteOrder::big_endian,data});
    };
    const auto draw = [&](std::uint32_t position, std::span<const std::uint8_t> chars,
                          std::span<const std::uint8_t> fg) {
        for (unsigned x=0;x<chars.size();++x) for(unsigned y=0;y<8;++y) for(unsigned p=0;p<4;++p) {
            const auto at=position+x+y*40U+p*0x1f40U;
            const auto old=read(memory,at,1);
            if (!old || chars[x]<0x20 || chars[x]>0x7e) return false;
            const auto bits=(*font)[(chars[x]-0x20U)*8U+y];
            add(at,W::byte,(*old & static_cast<std::uint8_t>(~bits)) | (fg[p*2U+1U]&bits));
        }
        return true;
    };
    if (!draw(*display+0x150U,std::span(*stream).subspan(5,de ? 7U : 6U),*fg1)
        || !draw(*display+0x290U,*value,*fg2)) return false;
    add(0x1faec,W::word,0x1002);
    add(0x1f96c,W::longword,0x1f93c);
    add(0x1f978,W::longword,*display+0x3d0U);
    add(0x1f974,W::longword,*display+0x3d0U);
    return memory.apply(batch).accepted;
}

} // namespace eon
