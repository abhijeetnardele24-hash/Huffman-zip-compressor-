#pragma once

#include <cstdint>
#include <string>

class RleCodec {
public:
    static std::string encode(const std::string& text);
    static std::string decode(const std::string& encoded);
    static std::uint64_t encodedSize(const std::string& text);
};

