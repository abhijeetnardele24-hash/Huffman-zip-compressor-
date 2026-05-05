#include "controller/CompressionController.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <stdexcept>
#include <utility>

#include "core/CodeTrie.h"
#include "core/FileHandler.h"
#include "core/HuffmanTree.h"
#include "core/RleCodec.h"
#include "core/SplayTree.h"

namespace {

using CompressionMode = CompressionController::CompressionMode;

double calculateEntropy(const std::array<int, 256>& frequencies, std::uint64_t totalSymbols) {
    if (totalSymbols == 0) {
        return 0.0;
    }

    double entropy = 0.0;
    for (int frequency : frequencies) {
        if (frequency <= 0) {
            continue;
        }
        const double probability = static_cast<double>(frequency) / static_cast<double>(totalSymbols);
        entropy -= probability * std::log2(probability);
    }
    return entropy;
}

std::string extractExtensionWithoutDot(const std::string& path) {
    std::string extension = std::filesystem::path(path).extension().string();
    if (!extension.empty() && extension.front() == '.') {
        extension.erase(extension.begin());
    }
    std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return extension;
}

std::uint64_t packedByteCount(std::size_t bitCount) {
    return static_cast<std::uint64_t>((bitCount + 7) / 8);
}

std::uint64_t staticHeaderBytes(std::size_t extensionLength, std::uint32_t uniqueSymbols) {
    // magic + marker + version + algorithm + extLen + ext + checksum + uniqueSymbols + entries + bitCount
    return static_cast<std::uint64_t>(24 + extensionLength + (5u * uniqueSymbols));
}

std::array<int, 256> buildFrequencies(const std::string& text) {
    std::array<int, 256> frequencies{};
    frequencies.fill(0);
    for (unsigned char character : text) {
        ++frequencies[character];
    }
    return frequencies;
}

std::uint32_t countUniqueSymbols(const std::array<int, 256>& frequencies) {
    std::uint32_t uniqueSymbols = 0;
    for (int frequency : frequencies) {
        if (frequency > 0) {
            ++uniqueSymbols;
        }
    }
    return uniqueSymbols;
}

std::string encodeStaticWithSplay(const std::string& inputText,
                                  const std::array<std::string, 256>& codes) {
    SplayTree lookupTree;
    for (int index = 0; index < static_cast<int>(codes.size()); ++index) {
        if (!codes[static_cast<std::size_t>(index)].empty()) {
            lookupTree.insert(static_cast<unsigned char>(index), codes[static_cast<std::size_t>(index)]);
        }
    }

    std::string encodedBits;
    encodedBits.reserve(inputText.size());
    for (unsigned char character : inputText) {
        encodedBits += lookupTree.search(character);
    }
    return encodedBits;
}

std::string deltaEncode(const std::string& inputText) {
    if (inputText.empty()) {
        return {};
    }

    std::string delta;
    delta.resize(inputText.size());
    delta[0] = inputText[0];

    for (std::size_t index = 1; index < inputText.size(); ++index) {
        const unsigned char current = static_cast<unsigned char>(inputText[index]);
        const unsigned char previous = static_cast<unsigned char>(inputText[index - 1]);
        delta[index] = static_cast<char>((256 + current - previous) % 256);
    }

    return delta;
}

std::string deltaDecode(const std::string& deltaText) {
    if (deltaText.empty()) {
        return {};
    }

    std::string decoded;
    decoded.resize(deltaText.size());
    decoded[0] = deltaText[0];

    for (std::size_t index = 1; index < deltaText.size(); ++index) {
        const unsigned char previous = static_cast<unsigned char>(decoded[index - 1]);
        const unsigned char delta = static_cast<unsigned char>(deltaText[index]);
        decoded[index] = static_cast<char>((previous + delta) % 256);
    }

    return decoded;
}

std::string decodeAdaptive(const std::string& encodedBits) {
    if (encodedBits.empty()) {
        return {};
    }

    std::array<int, 256> frequencies{};
    frequencies.fill(1);

    std::string decoded;
    decoded.reserve(encodedBits.size() / 4);

    HuffmanTree tree;
    std::size_t cursor = 0;
    while (cursor < encodedBits.size()) {
        tree.build(frequencies);
        HuffNode* node = tree.getRoot();
        if (node == nullptr) {
            throw std::runtime_error("Adaptive Huffman decoder tree is empty");
        }

        while (!node->isLeaf()) {
            if (cursor >= encodedBits.size()) {
                throw std::runtime_error("Adaptive Huffman bitstream ended mid-symbol");
            }

            const char bit = encodedBits[cursor++];
            if (bit == '0') {
                node = node->left;
            } else if (bit == '1') {
                node = node->right;
            } else {
                throw std::runtime_error("Adaptive Huffman bitstream contains invalid characters");
            }

            if (node == nullptr) {
                throw std::runtime_error("Adaptive Huffman bitstream does not match decoder state");
            }
        }

        decoded.push_back(static_cast<char>(node->character));
        ++frequencies[node->character];
    }

    return decoded;
}

CompressionAlgorithm resolveAlgorithm(CompressionMode mode,
                                      std::uint64_t staticBytes,
                                      std::uint64_t deltaBytes) {

    switch (mode) {
    case CompressionMode::StaticHuffman:
        return CompressionAlgorithm::StaticHuffman;
    case CompressionMode::DeltaHuffman:
        return CompressionAlgorithm::DeltaHuffman;
    case CompressionMode::Auto:
    default:
        break;
    }

    return deltaBytes < staticBytes ? CompressionAlgorithm::DeltaHuffman : CompressionAlgorithm::StaticHuffman;
}

}  // namespace

CompressionResult CompressionController::compressFile(const std::string& inputPath,
                                                      const std::string& outputPath,
                                                      CompressionMode mode,
                                                      const CompressionProgressCallback& progressCallback) {
    FileHandler fileHandler;
    std::array<int, 256> frequencies{};
    const std::string inputText = fileHandler.readTextFileWithProgress(
        inputPath,
        frequencies,
        [progressCallback](int percent, const std::array<int, 256>& snapshot) {
            if (progressCallback) {
                progressCallback(percent / 4, "Reading file and building frequency table", snapshot);
            }
        });

    if (progressCallback) {
        progressCallback(30, "Building static Huffman baseline", frequencies);
    }
    HuffmanTree staticTree;
    staticTree.build(frequencies);
    const std::array<std::string, 256>& staticCodes = staticTree.getCodes();

    std::string staticBits;
    if (!inputText.empty()) {
        staticBits = encodeStaticWithSplay(inputText, staticCodes);
    }

    if (progressCallback) {
        progressCallback(50, "Building delta Huffman stream", frequencies);
    }
    const std::string deltaPayload = deltaEncode(inputText);
    const std::array<int, 256> deltaFrequencies = buildFrequencies(deltaPayload);
    HuffmanTree deltaTree;
    deltaTree.build(deltaFrequencies);
    const std::array<std::string, 256>& deltaCodes = deltaTree.getCodes();
    std::string deltaBits;
    if (!deltaPayload.empty()) {
        deltaBits = encodeStaticWithSplay(deltaPayload, deltaCodes);
    }

    if (progressCallback) {
        progressCallback(70, "Scoring compression strategies", frequencies);
    }

    const std::uint32_t uniqueSymbols = countUniqueSymbols(frequencies);
    const std::uint32_t deltaUniqueSymbols = countUniqueSymbols(deltaFrequencies);

    const std::string extension = extractExtensionWithoutDot(inputPath);
    const std::uint32_t originalChecksum = computeCrc32(inputText);
    const std::size_t extensionLength = extension.size();

    const std::uint64_t staticBytes =
        staticHeaderBytes(extensionLength, uniqueSymbols) + packedByteCount(staticBits.size());
    const std::uint64_t deltaBytes =
        staticHeaderBytes(extensionLength, deltaUniqueSymbols) + packedByteCount(deltaBits.size());

    const CompressionAlgorithm selectedAlgorithm = resolveAlgorithm(
        mode,
        staticBytes,
        deltaBytes);

    if (progressCallback) {
        progressCallback(84, "Writing selected .huff output", frequencies);
    }

    switch (selectedAlgorithm) {
    case CompressionAlgorithm::StaticHuffman:
        fileHandler.writeCompressedWithAlgorithm(outputPath,
                                                 selectedAlgorithm,
                                                 frequencies,
                                                 staticBits,
                                                 "",
                                                 extension,
                                                 originalChecksum);
        break;
    case CompressionAlgorithm::DeltaHuffman:
        fileHandler.writeCompressedWithAlgorithm(outputPath,
                                                 selectedAlgorithm,
                                                 deltaFrequencies,
                                                 deltaBits,
                                                 "",
                                                 extension,
                                                 originalChecksum);
        break;
    default:
        throw std::runtime_error("Unsupported compression strategy selection");
    }

    CompressionResult result;
    result.inputPath = inputPath;
    result.outputPath = outputPath;
    result.originalExtension = extension;
    result.frequencies = frequencies;
    result.stats.originalBytes = static_cast<std::uint64_t>(inputText.size());
    result.stats.compressedBytes = fileHandler.getFileSize(outputPath);
    result.stats.staticHuffmanBytes = staticBytes;
    result.stats.deltaHuffmanBytes = deltaBytes;
    result.stats.adaptiveHuffmanBytes = 0;
    result.stats.rleCompressedBytes = 0;
    result.stats.storedBytes = 0;
    result.stats.selectedAlgorithm = selectedAlgorithm;
    if (selectedAlgorithm == CompressionAlgorithm::StaticHuffman) {
        result.stats.encodedBits = static_cast<std::uint64_t>(staticBits.size());
    } else if (selectedAlgorithm == CompressionAlgorithm::DeltaHuffman) {
        result.stats.encodedBits = static_cast<std::uint64_t>(deltaBits.size());
    } else {
        result.stats.encodedBits = 0u;
    }
    result.stats.characterCount = static_cast<std::uint64_t>(inputText.size());
    result.stats.bitsSaved =
        static_cast<std::int64_t>(result.stats.originalBytes * 8ull) -
        static_cast<std::int64_t>(result.stats.compressedBytes * 8ull);
    result.stats.entropyBitsPerCharacter = calculateEntropy(frequencies, result.stats.characterCount);

    if (result.stats.originalBytes > 0) {
        result.stats.compressionRatioPercent =
            (1.0 - (static_cast<double>(result.stats.compressedBytes) /
                    static_cast<double>(result.stats.originalBytes))) * 100.0;
    }

    CodeTrie trie;
    trie.clear();
    const std::array<int, 256>* tableFrequencies =
        selectedAlgorithm == CompressionAlgorithm::DeltaHuffman ? &deltaFrequencies : &frequencies;
    const std::array<std::string, 256>* tableCodes =
        selectedAlgorithm == CompressionAlgorithm::DeltaHuffman ? &deltaCodes : &staticCodes;

    for (int index = 0; index < static_cast<int>(tableFrequencies->size()); ++index) {
        if ((*tableFrequencies)[static_cast<std::size_t>(index)] <= 0 ||
            (*tableCodes)[static_cast<std::size_t>(index)].empty()) {
            continue;
        }

        const std::string& code = (*tableCodes)[static_cast<std::size_t>(index)];
        result.codeTable.push_back(CodeTableEntry{
            static_cast<unsigned char>(index),
            (*tableFrequencies)[static_cast<std::size_t>(index)],
            code,
            static_cast<int>(code.size()),
            8 - static_cast<int>(code.size())
        });
        trie.insert(code);
        ++result.stats.uniqueSymbols;
    }
    result.stats.codeTriePrefixValid = trie.isPrefixFree();

    std::sort(result.codeTable.begin(), result.codeTable.end(), [](const CodeTableEntry& left, const CodeTableEntry& right) {
        if (left.frequency != right.frequency) {
            return left.frequency > right.frequency;
        }
        return left.character < right.character;
    });

    result.tree = selectedAlgorithm == CompressionAlgorithm::DeltaHuffman
                      ? std::move(deltaTree)
                      : std::move(staticTree);

    if (progressCallback) {
        progressCallback(100, "Compression complete (" + compressionAlgorithmLabel(selectedAlgorithm) + ")", frequencies);
    }
    return result;
}

DecompressionResult CompressionController::decompressFile(const std::string& inputPath,
                                                          const std::string& outputPath,
                                                          const std::string& originalPath,
                                                          const DecompressionProgressCallback& progressCallback) {
    FileHandler fileHandler;
    if (progressCallback) {
        progressCallback(20, "Reading compressed file");
    }
    const CompressedFileData compressedData = fileHandler.readCompressed(inputPath);

    if (progressCallback) {
        progressCallback(55, "Decoding payload");
    }

    std::string decoded;
    switch (compressedData.algorithm) {
    case CompressionAlgorithm::StaticHuffman: {
        HuffmanTree tree;
        tree.build(compressedData.frequencies);
        decoded = tree.decode(compressedData.encodedBits);
        break;
    }
    case CompressionAlgorithm::AdaptiveHuffman:
        decoded = decodeAdaptive(compressedData.encodedBits);
        break;
    case CompressionAlgorithm::Rle:
        decoded = RleCodec::decode(compressedData.payload);
        break;
    case CompressionAlgorithm::Store:
        decoded = compressedData.payload;
        break;
    case CompressionAlgorithm::DeltaHuffman: {
        HuffmanTree tree;
        tree.build(compressedData.frequencies);
        const std::string delta = tree.decode(compressedData.encodedBits);
        decoded = deltaDecode(delta);
        break;
    }
    default:
        throw std::runtime_error("Unsupported compression algorithm in archive");
    }

    const std::uint32_t decodedChecksum = computeCrc32(decoded);
    if (compressedData.hasChecksum && decodedChecksum != compressedData.originalChecksum) {
        throw std::runtime_error("Integrity check failed: archive payload is corrupt (CRC32 mismatch)");
    }

    fileHandler.writeTextFile(outputPath, decoded);

    DecompressionResult result;
    result.inputPath = inputPath;
    result.outputPath = outputPath;
    result.originalExtension = compressedData.originalExtension;
    result.outputBytes = static_cast<std::uint64_t>(decoded.size());
    result.integrityChecked = compressedData.hasChecksum;
    result.integrityVerified = !compressedData.hasChecksum || decodedChecksum == compressedData.originalChecksum;
    result.expectedChecksum = compressedData.hasChecksum ? compressedData.originalChecksum : 0u;
    result.decodedChecksum = decodedChecksum;
    if (!originalPath.empty()) {
        result.roundTripVerified = verifyRoundTrip(originalPath, outputPath);
    }
    if (progressCallback) {
        progressCallback(100, "Decompression complete");
    }

    return result;
}

std::string CompressionController::inferOriginalExtension(const std::string& compressedPath) const {
    FileHandler fileHandler;
    return fileHandler.readCompressed(compressedPath).originalExtension;
}

bool CompressionController::verifyRoundTrip(const std::string& originalPath, const std::string& candidatePath) const {
    FileHandler fileHandler;
    return fileHandler.filesEqual(originalPath, candidatePath);
}
