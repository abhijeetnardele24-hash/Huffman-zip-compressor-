#include <chrono>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "controller/CompressionController.h"

namespace {

std::string uniqueSuffix() {
    const auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
    std::ostringstream stream;
    stream << ::testing::UnitTest::GetInstance()->random_seed() << "_" << now;
    return stream.str();
}

}  // namespace

TEST(CompressionControllerTest, CompressesAndDecompressesRoundTrip) {
    std::ostringstream directoryName;
    directoryName << "huffzip_tests_" << uniqueSuffix();

    const std::filesystem::path tempDir = std::filesystem::temp_directory_path() / directoryName.str();
    std::filesystem::create_directories(tempDir);

    const std::filesystem::path inputPath = tempDir / "input.txt";
    const std::filesystem::path compressedPath = tempDir / "output.huff";
    const std::filesystem::path decodedPath = tempDir / "decoded.txt";

    {
        std::ofstream input(inputPath, std::ios::binary);
        input << "adaptive huffman with splay tree lookup";
    }

    CompressionController controller;
    const CompressionResult compressed =
        controller.compressFile(inputPath.string(), compressedPath.string());
    const DecompressionResult decompressed =
        controller.decompressFile(compressedPath.string(), decodedPath.string(), inputPath.string());

    EXPECT_GT(compressed.stats.encodedBits, 0u);
    EXPECT_EQ(compressed.originalExtension, "txt");
    EXPECT_EQ(decompressed.outputBytes, std::filesystem::file_size(inputPath));
    EXPECT_EQ(decompressed.originalExtension, "txt");
    EXPECT_TRUE(decompressed.roundTripVerified);

    std::filesystem::remove_all(tempDir);
}

TEST(CompressionControllerTest, DeltaModeRoundTripsCorrelatedBinaryData) {
    std::ostringstream directoryName;
    directoryName << "huffzip_delta_" << uniqueSuffix();

    const std::filesystem::path tempDir = std::filesystem::temp_directory_path() / directoryName.str();
    std::filesystem::create_directories(tempDir);

    const std::filesystem::path inputPath = tempDir / "input.raw";
    const std::filesystem::path compressedPath = tempDir / "output.huff";
    const std::filesystem::path decodedPath = tempDir / "decoded.raw";

    {
        std::ofstream input(inputPath, std::ios::binary);
        unsigned char value = 0;
        for (int index = 0; index < 5000; ++index) {
            value = static_cast<unsigned char>((value + 1) % 256);
            input.put(static_cast<char>(value));
        }
    }

    CompressionController controller;
    const CompressionResult compressed = controller.compressFile(
        inputPath.string(),
        compressedPath.string(),
        CompressionController::CompressionMode::DeltaHuffman);
    const DecompressionResult decompressed =
        controller.decompressFile(compressedPath.string(), decodedPath.string(), inputPath.string());

    EXPECT_EQ(compressed.stats.selectedAlgorithm, CompressionAlgorithm::DeltaHuffman);
    EXPECT_TRUE(decompressed.roundTripVerified);
    EXPECT_EQ(decompressed.outputBytes, std::filesystem::file_size(inputPath));
    EXPECT_TRUE(decompressed.integrityChecked);
    EXPECT_TRUE(decompressed.integrityVerified);

    std::filesystem::remove_all(tempDir);
}
