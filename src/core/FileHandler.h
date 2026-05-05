#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

enum class CompressionAlgorithm : std::uint8_t {
    StaticHuffman = 0,
    AdaptiveHuffman = 1,
    Rle = 2,
    Store = 3,
    DeltaHuffman = 4
};

std::string compressionAlgorithmLabel(CompressionAlgorithm algorithm);
std::uint32_t computeCrc32(const std::string& data);

struct CompressedFileData {
    CompressionAlgorithm algorithm = CompressionAlgorithm::StaticHuffman;
    std::array<int, 256> frequencies{};
    std::string encodedBits;
    std::string payload;
    std::string originalExtension;
    bool hasChecksum = false;
    std::uint32_t originalChecksum = 0;
};  

class FileHandler {
public:
    using FrequencyProgressCallback = std::function<void(int, const std::array<int, 256>&)>;

    std::string readTextFile(const std::string& path) const;
    std::string readTextFileWithProgress(const std::string& path,
                                         std::array<int, 256>& frequencies,
                                         const FrequencyProgressCallback& progressCallback = {}) const;
    void writeTextFile(const std::string& path, const std::string& contents) const;
    void buildFreqTable(const std::string& text, std::array<int, 256>& frequencies) const;
    void writeCompressed(const std::string& path,
                         const std::array<int, 256>& frequencies,
                         const std::string& encodedBits,
                         const std::string& originalExtension = "") const;
    void writeCompressedWithAlgorithm(const std::string& path,
                                      CompressionAlgorithm algorithm,
                                      const std::array<int, 256>& frequencies,
                                      const std::string& encodedBits,
                                      const std::string& payload,
                                      const std::string& originalExtension = "",
                                      std::uint32_t originalChecksum = 0) const;
    CompressedFileData readCompressed(const std::string& path) const;
    std::uint64_t getFileSize(const std::string& path) const;
    bool filesEqual(const std::string& leftPath, const std::string& rightPath) const;

private:
    static constexpr std::uint32_t kMagic = 0x48554646u;
    static constexpr std::uint32_t kExtendedHeaderMarker = 0xFFFFFFFFu;

    static std::vector<std::uint8_t> packBits(const std::string& encodedBits);
    static std::string unpackBits(const std::vector<std::uint8_t>& bytes, std::uint32_t bitCount);
};
