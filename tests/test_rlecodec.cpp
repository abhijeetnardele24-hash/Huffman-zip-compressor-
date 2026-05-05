#include <string>

#include <gtest/gtest.h>

#include "core/RleCodec.h"

TEST(RleCodecTest, RoundTripsRepeatedInput) {
    const std::string input = "aaabbbbbccccccccccdddd";
    const std::string encoded = RleCodec::encode(input);

    EXPECT_EQ(RleCodec::decode(encoded), input);
    EXPECT_EQ(RleCodec::encodedSize(input), encoded.size());
}

TEST(RleCodecTest, HandlesLongRunsBySplittingThem) {
    const std::string input(300, 'x');
    const std::string encoded = RleCodec::encode(input);

    EXPECT_EQ(encoded.size(), 4u);
    EXPECT_EQ(RleCodec::decode(encoded), input);
}
