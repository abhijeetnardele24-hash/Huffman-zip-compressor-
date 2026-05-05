#include "core/FileHandler.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace {

constexpr std::uint32_t kMetadataMarker = 0x4558544Eu;  // "EXTN"
constexpr std::uint8_t kExtendedVersion = 2;

std::string normalizeExtension(std::string extension) {
    if (!extension.empty() && extension.front() == '.') {
        extension.erase(extension.begin());
    }

    for (char& ch : extension) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }

    return extension;
}

std::uint8_t algorithmToByte(CompressionAlgorithm algorithm) {
    return static_cast<std::uint8_t>(algorithm);
}

CompressionAlgorithm byteToAlgorithm(std::uint8_t value) {
    switch (value) {
    case 0:
        return CompressionAlgorithm::StaticHuffman;
    case 1:
        return CompressionAlgorithm::AdaptiveHuffman;
    case 2:
        return CompressionAlgorithm::Rle;
    case 3:
        return CompressionAlgorithm::Store;
    case 4:
        return CompressionAlgorithm::DeltaHuffman;
    default:
        throw std::runtime_error("Unknown compression algorithm in .huff header");
    }
}

}  // namespace

std::string compressionAlgorithmLabel(CompressionAlgorithm algorithm) {
    switch (algorithm) {
    case CompressionAlgorithm::StaticHuffman:
        return "Static Huffman";
    case CompressionAlgorithm::AdaptiveHuffman:
        return "Adaptive Huffman";
    case CompressionAlgorithm::Rle:
        return "RLE";
    case CompressionAlgorithm::Store:
        return "Store";
    case CompressionAlgorithm::DeltaHuffman:
        return "Delta Huffman";
    default:
        return "Unknown";
    }
}

std::uint32_t computeCrc32(const std::string& data) {
    static const std::array<std::uint32_t, 256> table = []() {
        std::array<std::uint32_t, 256> generated{};
        for (std::uint32_t index = 0; index < 256; ++index) {
            std::uint32_t value = index;
            for (int bit = 0; bit < 8; ++bit) {
                value = (value & 1u) != 0u ? (0xEDB88320u ^ (value >> 1u)) : (value >> 1u);
            }
            generated[index] = value;
        }
        return generated;
    }();

    std::uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char byte : data) {
        const std::uint32_t tableIndex = (crc ^ byte) & 0xFFu;
        crc = table[tableIndex] ^ (crc >> 8u);
    }
    return crc ^ 0xFFFFFFFFu;
}

std::string FileHandler::readTextFile(const std::string& path) const {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file: " + path);
    }

    return std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
}

std::string FileHandler::readTextFileWithProgress(const std::string& path,
                                                  std::array<int, 256>& frequencies,
                                                  const FrequencyProgressCallback& progressCallback) const {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open input file: " + path);
    }

    frequencies.fill(0);
    const std::uint64_t totalBytes = std::filesystem::file_size(path);
    if (totalBytes == 0) {
        if (progressCallback) {
            progressCallback(100, frequencies);
        }
        return "";
    }

    std::string text;
    text.reserve(static_cast<std::size_t>(totalBytes));

    constexpr std::size_t kChunkSize = 4096;
    std::array<char, kChunkSize> buffer{};
    std::uint64_t processed = 0;

    while (input) {
        input.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize bytesRead = input.gcount();
        if (bytesRead <= 0) {
            break;
        }

        text.append(buffer.data(), static_cast<std::size_t>(bytesRead));
        for (std::streamsize index = 0; index < bytesRead; ++index) {
            ++frequencies[static_cast<unsigned char>(buffer[static_cast<std::size_t>(index)])];
        }

        processed += static_cast<std::uint64_t>(bytesRead);
        if (progressCallback) {
            const int percent = static_cast<int>((processed * 100ull) / totalBytes);
            progressCallback(std::min(percent, 100), frequencies);
        }
    }

    return text;
}

void FileHandler::writeTextFile(const std::string& path, const std::string& contents) const {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Failed to open output file: " + path);
    }

    output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
}

void FileHandler::buildFreqTable(const std::string& text, std::array<int, 256>& frequencies) const {
    frequencies.fill(0);
    for (unsigned char character : text) {
        ++frequencies[character];
    }
}

void FileHandler::writeCompressed(const std::string& path,
                                  const std::array<int, 256>& frequencies,
                                  const std::string& encodedBits,
                                  const std::string& originalExtension) const {
    writeCompressedWithAlgorithm(path,
                                 CompressionAlgorithm::StaticHuffman,
                                 frequencies,
                                 encodedBits,
                                 "",
                                 originalExtension);
}

void FileHandler::writeCompressedWithAlgorithm(const std::string& path,
                                               CompressionAlgorithm algorithm,
                                               const std::array<int, 256>& frequencies,
                                               const std::string& encodedBits,
                                               const std::string& payload,
                                               const std::string& originalExtension,
                                               std::uint32_t originalChecksum) const {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Failed to create compressed file: " + path);
    }

    const std::string normalizedExtension = normalizeExtension(originalExtension);
    if (normalizedExtension.size() > 255) {
        throw std::runtime_error("Original extension is too long to store in .huff header");
    }
    const std::uint16_t extensionLength = static_cast<std::uint16_t>(normalizedExtension.size());

    output.write(reinterpret_cast<const char*>(&kMagic), sizeof(kMagic));
    output.write(reinterpret_cast<const char*>(&kExtendedHeaderMarker), sizeof(kExtendedHeaderMarker));
    output.put(static_cast<char>(kExtendedVersion));
    output.put(static_cast<char>(algorithmToByte(algorithm)));
    output.write(reinterpret_cast<const char*>(&extensionLength), sizeof(extensionLength));
    if (extensionLength > 0) {
        output.write(normalizedExtension.data(), static_cast<std::streamsize>(extensionLength));
    }
    output.write(reinterpret_cast<const char*>(&originalChecksum), sizeof(originalChecksum));

    switch (algorithm) {
    case CompressionAlgorithm::StaticHuffman:
    case CompressionAlgorithm::DeltaHuffman: {
        std::uint32_t uniqueSymbols = 0;
        for (int frequency : frequencies) {
            if (frequency > 0) {
                ++uniqueSymbols;
            }
        }

        const std::vector<std::uint8_t> packedBits = packBits(encodedBits);
        const std::uint32_t bitCount = static_cast<std::uint32_t>(encodedBits.size());

        output.write(reinterpret_cast<const char*>(&uniqueSymbols), sizeof(uniqueSymbols));
        for (int index = 0; index < static_cast<int>(frequencies.size()); ++index) {
            if (frequencies[index] <= 0) {
                continue;
            }
            const std::uint8_t symbol = static_cast<std::uint8_t>(index);
            const std::uint32_t frequency = static_cast<std::uint32_t>(frequencies[index]);
            output.write(reinterpret_cast<const char*>(&symbol), sizeof(symbol));
            output.write(reinterpret_cast<const char*>(&frequency), sizeof(frequency));
        }
        output.write(reinterpret_cast<const char*>(&bitCount), sizeof(bitCount));
        if (!packedBits.empty()) {
            output.write(reinterpret_cast<const char*>(packedBits.data()), static_cast<std::streamsize>(packedBits.size()));
        }
        break;
    }
    case CompressionAlgorithm::AdaptiveHuffman: {
        const std::vector<std::uint8_t> packedBits = packBits(encodedBits);
        const std::uint32_t bitCount = static_cast<std::uint32_t>(encodedBits.size());
        output.write(reinterpret_cast<const char*>(&bitCount), sizeof(bitCount));
        if (!packedBits.empty()) {
            output.write(reinterpret_cast<const char*>(packedBits.data()), static_cast<std::streamsize>(packedBits.size()));
        }
        break;
    }
    case CompressionAlgorithm::Rle:
    case CompressionAlgorithm::Store: {
        const std::uint64_t payloadSize = static_cast<std::uint64_t>(payload.size());
        output.write(reinterpret_cast<const char*>(&payloadSize), sizeof(payloadSize));
        if (payloadSize > 0) {
            output.write(payload.data(), static_cast<std::streamsize>(payloadSize));
        }
        break;
    }
    default:
        throw std::runtime_error("Unsupported compression algorithm");
    }
}

CompressedFileData FileHandler::readCompressed(const std::string& path) const {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Failed to open compressed file: " + path);
    }

    CompressedFileData data;

    std::uint32_t magic = 0;
    std::uint32_t uniqueSymbolsOrMarker = 0;
    input.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    input.read(reinterpret_cast<char*>(&uniqueSymbolsOrMarker), sizeof(uniqueSymbolsOrMarker));

    if (!input || magic != kMagic) {
        throw std::runtime_error("Invalid .huff file: " + path);
    }

    if (uniqueSymbolsOrMarker == kExtendedHeaderMarker) {
        std::uint8_t version = 0;
        std::uint8_t algorithmByte = 0;
        input.read(reinterpret_cast<char*>(&version), sizeof(version));
        input.read(reinterpret_cast<char*>(&algorithmByte), sizeof(algorithmByte));
        if (!input || version == 0 || version > kExtendedVersion) {
            throw std::runtime_error("Unsupported .huff header version");
        }

        data.algorithm = byteToAlgorithm(algorithmByte);

        std::uint16_t extensionLength = 0;
        input.read(reinterpret_cast<char*>(&extensionLength), sizeof(extensionLength));
        if (!input) {
            throw std::runtime_error("Corrupt extension metadata in .huff header: " + path);
        }
        if (extensionLength > 0) {
            std::string extension(static_cast<std::size_t>(extensionLength), '\0');
            input.read(extension.data(), static_cast<std::streamsize>(extensionLength));
            if (!input) {
                throw std::runtime_error("Corrupt extension bytes in .huff header: " + path);
            }
            data.originalExtension = normalizeExtension(extension);
        }
        if (version >= 2) {
            std::uint32_t checksum = 0;
            input.read(reinterpret_cast<char*>(&checksum), sizeof(checksum));
            if (!input) {
                throw std::runtime_error("Missing checksum metadata in .huff header");
            }
            data.hasChecksum = true;
            data.originalChecksum = checksum;
        }

        if (data.algorithm == CompressionAlgorithm::StaticHuffman ||
            data.algorithm == CompressionAlgorithm::DeltaHuffman) {
            std::uint32_t uniqueSymbols = 0;
            input.read(reinterpret_cast<char*>(&uniqueSymbols), sizeof(uniqueSymbols));
            if (!input || uniqueSymbols > 256) {
                throw std::runtime_error("Invalid static Huffman header in .huff file");
            }
            for (std::uint32_t index = 0; index < uniqueSymbols; ++index) {
                std::uint8_t symbol = 0;
                std::uint32_t frequency = 0;
                input.read(reinterpret_cast<char*>(&symbol), sizeof(symbol));
                input.read(reinterpret_cast<char*>(&frequency), sizeof(frequency));
                if (!input) {
                    throw std::runtime_error("Corrupt .huff static frequency header");
                }
                data.frequencies[symbol] = static_cast<int>(frequency);
            }

            std::uint32_t bitCount = 0;
            input.read(reinterpret_cast<char*>(&bitCount), sizeof(bitCount));
            if (!input) {
                throw std::runtime_error("Missing static bit count in .huff file");
            }
            const std::string remainingBytes(
                (std::istreambuf_iterator<char>(input)),
                std::istreambuf_iterator<char>());
            std::vector<std::uint8_t> packedBits;
            packedBits.reserve(remainingBytes.size());
            for (unsigned char byte : remainingBytes) {
                packedBits.push_back(byte);
            }
            data.encodedBits = unpackBits(packedBits, bitCount);
            return data;
        }

        if (data.algorithm == CompressionAlgorithm::AdaptiveHuffman) {
            std::uint32_t bitCount = 0;
            input.read(reinterpret_cast<char*>(&bitCount), sizeof(bitCount));
            if (!input) {
                throw std::runtime_error("Missing adaptive bit count in .huff file");
            }
            const std::string remainingBytes(
                (std::istreambuf_iterator<char>(input)),
                std::istreambuf_iterator<char>());
            std::vector<std::uint8_t> packedBits;
            packedBits.reserve(remainingBytes.size());
            for (unsigned char byte : remainingBytes) {
                packedBits.push_back(byte);
            }
            data.encodedBits = unpackBits(packedBits, bitCount);
            return data;
        }

        std::uint64_t payloadSize = 0;
        input.read(reinterpret_cast<char*>(&payloadSize), sizeof(payloadSize));
        if (!input) {
            throw std::runtime_error("Missing payload size in .huff file");
        }
        data.payload.resize(static_cast<std::size_t>(payloadSize));
        if (payloadSize > 0) {
            input.read(data.payload.data(), static_cast<std::streamsize>(payloadSize));
            if (!input) {
                throw std::runtime_error("Corrupt payload in .huff file");
            }
        }
        return data;
    }

    data.algorithm = CompressionAlgorithm::StaticHuffman;
    const std::uint32_t uniqueSymbols = uniqueSymbolsOrMarker;
    if (uniqueSymbols > 256) {
        throw std::runtime_error("Invalid static Huffman symbol count in .huff file");
    }
    for (std::uint32_t index = 0; index < uniqueSymbols; ++index) {
        std::uint8_t symbol = 0;
        std::uint32_t frequency = 0;
        input.read(reinterpret_cast<char*>(&symbol), sizeof(symbol));
        input.read(reinterpret_cast<char*>(&frequency), sizeof(frequency));
        if (!input) {
            throw std::runtime_error("Corrupt .huff header: " + path);
        }
        data.frequencies[symbol] = static_cast<int>(frequency);
    }

    std::uint32_t markerOrBitCount = 0;
    input.read(reinterpret_cast<char*>(&markerOrBitCount), sizeof(markerOrBitCount));
    if (!input) {
        throw std::runtime_error("Missing bit count metadata in .huff file: " + path);
    }
    std::uint32_t bitCount = 0;
    if (markerOrBitCount == kMetadataMarker) {
        std::uint16_t extensionLength = 0;
        input.read(reinterpret_cast<char*>(&extensionLength), sizeof(extensionLength));
        if (!input) {
            throw std::runtime_error("Corrupt extension metadata in .huff header: " + path);
        }
        if (extensionLength > 0) {
            std::string extension(static_cast<std::size_t>(extensionLength), '\0');
            input.read(extension.data(), static_cast<std::streamsize>(extensionLength));
            if (!input) {
                throw std::runtime_error("Corrupt extension bytes in .huff header: " + path);
            }
            data.originalExtension = normalizeExtension(extension);
        }
        input.read(reinterpret_cast<char*>(&bitCount), sizeof(bitCount));
        if (!input) {
            throw std::runtime_error("Missing bit count in .huff file: " + path);
        }
    } else {
        bitCount = markerOrBitCount;
    }

    const std::string remainingBytes(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>());
    std::vector<std::uint8_t> packedBits;
    packedBits.reserve(remainingBytes.size());
    for (unsigned char byte : remainingBytes) {
        packedBits.push_back(byte);
    }

    data.encodedBits = unpackBits(packedBits, bitCount);
    return data;
}

std::uint64_t FileHandler::getFileSize(const std::string& path) const {
    return std::filesystem::file_size(path);
}

bool FileHandler::filesEqual(const std::string& leftPath, const std::string& rightPath) const {
    return readTextFile(leftPath) == readTextFile(rightPath);
}

std::vector<std::uint8_t> FileHandler::packBits(const std::string& encodedBits) {
    std::vector<std::uint8_t> packed;
    packed.reserve((encodedBits.size() + 7) / 8);

    std::uint8_t currentByte = 0;
    int bitIndex = 0;

    for (char bit : encodedBits) {
        currentByte <<= 1;
        if (bit == '1') {
            currentByte |= 1u;
        } else if (bit != '0') {
            throw std::runtime_error("Bitstream contains invalid character");
        }

        ++bitIndex;
        if (bitIndex == 8) {
            packed.push_back(currentByte);
            currentByte = 0;
            bitIndex = 0;
        }
    }

    if (bitIndex != 0) {
        currentByte <<= (8 - bitIndex);
        packed.push_back(currentByte);
    }

    return packed;
}

std::string FileHandler::unpackBits(const std::vector<std::uint8_t>& bytes, std::uint32_t bitCount) {
    std::string bits;
    bits.reserve(bitCount);

    std::uint32_t produced = 0;
    for (std::uint8_t byte : bytes) {
        for (int shift = 7; shift >= 0 && produced < bitCount; --shift) {
            bits.push_back(((byte >> shift) & 1u) != 0u ? '1' : '0');
            ++produced;
        }
    }

    if (produced != bitCount) {
        throw std::runtime_error("Packed bitstream shorter than declared bit count");
    }

    return bits;
}
