#include "data/sha256.hpp"

#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <vector>

int main() {
    struct Vector { std::size_t size; std::string_view digest; };
    constexpr std::array vectors{
        Vector{0, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"},
        Vector{3, "b39fad1a1075f64570b3226d339ea818f9c66ecd2f1c59fd8b9c5a32b54c513f"},
        Vector{55, "2900465fcb533e05a158fd2b3be0e5e3b03740d83060aa3580e0d98a96bf2384"},
        Vector{56, "31454ff48ef36af2f08fd511bdc37d9d5855ac23e992e5ff5445cb6b7674a674"},
        Vector{63, "5f6401b96532c36de4e65beec0409b69b1d181864c8009b7a04f43e5d56350d1"},
        Vector{64, "94eb5de4943613fd048dc93393ab06877405faa39c11f53e9386083339833e7e"},
        Vector{65, "fc518669b6eb4b4dd91827ecacef86689c725bd5bab888fd3b26dbb196eec954"},
        Vector{4096, "4e441a3533bb2c10cd5649981d395744213e09a336746b5a3458fee4057205ec"},
    };
    for (const auto& test : vectors) {
        std::vector<std::uint8_t> bytes(test.size);
        for (std::size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<std::uint8_t>(i * 37U + 11U);
        if (eon::to_hex(eon::sha256(bytes)) != test.digest) {
            std::cerr << "SHA-256 vector failed at size " << test.size << '\n';
            return 1;
        }
    }
}
