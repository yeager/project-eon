#pragma once

#include <cstddef>

#include "engine/millennium_amiga_graphics_unpack_decoder.hpp"

#include <algorithm>
#include <utility>

namespace eon {

struct MillenniumAmigaFullUnpack {
    MillenniumAmigaUnpackDecoded decoded;
    std::size_t already_written_words=0;
};

// The caller supplies live owned source and destination bytes. Only the
// unwritten suffix of the returned word list may be applied to memory.
[[nodiscard]] inline std::optional<MillenniumAmigaFullUnpack>
millennium_amiga_graphics_unpack_full(std::span<const std::uint8_t> stage,
    std::uint32_t allocation_begin,std::uint32_t allocation_end_exclusive,
    std::span<const std::uint8_t> owned_prefix,std::size_t expected_prefix_size) {
    if (expected_prefix_size!=owned_prefix.size() || (expected_prefix_size&1U)
        || expected_prefix_size>32000) return std::nullopt;
    auto decoded=millennium_amiga_graphics_unpack_decode(stage,allocation_begin,
        allocation_end_exclusive,16000);
    if (!decoded || !decoded->finished || decoded->next_instruction!=0x41acc
        || decoded->writes.size()!=16000 || decoded->a5!=allocation_begin+32000
        || decoded->d5!=0 || decoded->d6!=0 || decoded->d7!=0)
        return std::nullopt;
    std::vector<std::uint8_t> bytes;
    bytes.reserve(32000);
    for (std::size_t i=0;i<decoded->writes.size();++i) {
        const auto& word=decoded->writes[i];
        if (word.address!=allocation_begin+i*2) return std::nullopt;
        bytes.push_back(static_cast<std::uint8_t>(word.value>>8U));
        bytes.push_back(static_cast<std::uint8_t>(word.value));
    }
    if (!std::equal(owned_prefix.begin(),owned_prefix.end(),bytes.begin())
        || to_hex(sha256(bytes))!="3813630f431f5082ef4df7ecf033fec09797f1ae17a2b7c6dcec4e8ff2e26530")
        return std::nullopt;
    const auto already_written=expected_prefix_size/2;
    decoded->writes.erase(decoded->writes.begin(),
        decoded->writes.begin()+static_cast<std::ptrdiff_t>(already_written));
    return MillenniumAmigaFullUnpack{std::move(*decoded),already_written};
}

} // namespace eon
