#include <exception>
#include <iostream>
#include <string>

#include "controller/CompressionController.h"

namespace {

void printUsage() {
    std::cout
        << "HuffZip Pro CLI\n"
        << "Usage:\n"
    << "  huffzip_cli compress <input-file> <output.huff> [auto|static|delta]\n"
        << "  huffzip_cli decompress <input.huff> <output-file>\n";
}

CompressionController::CompressionMode parseMode(const std::string& modeText) {
    if (modeText == "auto") {
        return CompressionController::CompressionMode::Auto;
    }
    if (modeText == "static") {
        return CompressionController::CompressionMode::StaticHuffman;
    }
    if (modeText == "delta") {
        return CompressionController::CompressionMode::DeltaHuffman;
    }
    throw std::runtime_error("Unknown compression mode: " + modeText);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 4 || argc > 5) {
        printUsage();
        return 1;
    }

    const std::string command = argv[1];
    const std::string inputPath = argv[2];
    const std::string outputPath = argv[3];

    CompressionController controller;

    try {
        if (command == "compress") {
            const CompressionController::CompressionMode mode =
                argc == 5 ? parseMode(argv[4]) : CompressionController::CompressionMode::Auto;
            const CompressionResult result = controller.compressFile(inputPath, outputPath, mode);
            std::cout
                << "Compressed: " << result.inputPath << '\n'
                << "Output: " << result.outputPath << '\n'
                << "Original bytes: " << result.stats.originalBytes << '\n'
                << "Compressed bytes: " << result.stats.compressedBytes << '\n'
                << "Selected algorithm: " << compressionAlgorithmLabel(result.stats.selectedAlgorithm) << '\n'
                << "Static Huffman bytes: " << result.stats.staticHuffmanBytes << '\n'
                << "Delta Huffman bytes: " << result.stats.deltaHuffmanBytes << '\n'
                << "Encoded bits: " << result.stats.encodedBits << '\n'
                << "Unique symbols: " << result.stats.uniqueSymbols << '\n'
                << "Trie prefix-free check: " << (result.stats.codeTriePrefixValid ? "pass" : "fail") << '\n'
                << "Compression ratio (% saved): " << result.stats.compressionRatioPercent << '\n';
            return 0;
        }

        if (command == "decompress") {
            const DecompressionResult result = controller.decompressFile(inputPath, outputPath);
            std::cout
                << "Decompressed: " << result.inputPath << '\n'
                << "Output: " << result.outputPath << '\n'
                << "Decoded bytes: " << result.outputBytes << '\n'
                << "Integrity check: "
                << (result.integrityChecked ? (result.integrityVerified ? "pass" : "fail") : "not available")
                << '\n';
            return 0;
        }

        printUsage();
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 2;
    }
}
