#include "core/RleCodec.h"

#include <stdexcept>

std::string RleCodec::encode(const std::string& text) {
    std::string encoded;
    if (text.empty()) {
        return encoded;
    }

    std::size_t index = 0;
    while (index < text.size()) {
        unsigned char count = 1;
        while ((index + count) < text.size() && text[index + count] == text[index] && count < 255) {
            ++count;
        }

        encoded.push_back(static_cast<char>(count));
        encoded.push_back(text[index]);
        index += count;
    }

    return encoded;
}

std::string RleCodec::decode(const std::string& encoded) {
    if ((encoded.size() % 2) != 0) {
        throw std::runtime_error("Invalid RLE payload");
    }

    std::string decoded;
    for (std::size_t index = 0; index < encoded.size(); index += 2) {
        const unsigned char count = static_cast<unsigned char>(encoded[index]);
        decoded.append(count, encoded[index + 1]);
    }

    return decoded;
}

std::uint64_t RleCodec::encodedSize(const std::string& text) {
    return static_cast<std::uint64_t>(encode(text).size());
}

