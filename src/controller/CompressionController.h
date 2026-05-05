#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "core/FileHandler.h"
#include "core/HuffmanTree.h"
#include "core/HuffNode.h"

struct CodeTableEntry {
    unsigned char character;
    int frequency;
    std::string code;
    int bitsPerSymbol;
    int bitsSavedPerSymbol;
};

struct CompressionStats {
    std::uint64_t originalBytes = 0;
    std::uint64_t compressedBytes = 0;
    std::uint64_t staticHuffmanBytes = 0;
    std::uint64_t adaptiveHuffmanBytes = 0;
    std::uint64_t deltaHuffmanBytes = 0;
    std::uint64_t rleCompressedBytes = 0;
    std::uint64_t storedBytes = 0;
    std::uint64_t encodedBits = 0;
    std::uint64_t characterCount = 0;
    std::int64_t bitsSaved = 0;
    double compressionRatioPercent = 0.0;
    double rleCompressionRatioPercent = 0.0;
    double entropyBitsPerCharacter = 0.0;
    int uniqueSymbols = 0;
    bool codeTriePrefixValid = true;
    CompressionAlgorithm selectedAlgorithm = CompressionAlgorithm::StaticHuffman;
};

struct CompressionResult {
    std::string inputPath;
    std::string outputPath;
    std::string originalExtension;
    std::array<int, 256> frequencies{};
    std::vector<CodeTableEntry> codeTable;
    HuffmanTree tree;
    CompressionStats stats;
};

struct DecompressionResult {
    std::string inputPath;
    std::string outputPath;
    std::string originalExtension;
    std::uint64_t outputBytes = 0;
    bool roundTripVerified = false;
    bool integrityChecked = false;
    bool integrityVerified = false;
    std::uint32_t expectedChecksum = 0;
    std::uint32_t decodedChecksum = 0;
};

class CompressionController {
public:
    using CompressionProgressCallback =
        std::function<void(int, const std::string&, const std::array<int, 256>&)>;
    using DecompressionProgressCallback = std::function<void(int, const std::string&)>;

    enum class CompressionMode {
        Auto = 0,
        StaticHuffman = 1,
        DeltaHuffman = 2
    };

    CompressionResult compressFile(const std::string& inputPath,
                                   const std::string& outputPath,
                                   CompressionMode mode = CompressionMode::Auto,
                                   const CompressionProgressCallback& progressCallback = {});
    DecompressionResult decompressFile(const std::string& inputPath,
                                       const std::string& outputPath,
                                       const std::string& originalPath = "",
                                       const DecompressionProgressCallback& progressCallback = {});
    std::string inferOriginalExtension(const std::string& compressedPath) const;
    bool verifyRoundTrip(const std::string& originalPath, const std::string& candidatePath) const;
};
