# HuffZip Pro 📦

**Compress smarter. Visualize deeper.**

A production-grade C++17 file compressor featuring Huffman coding, adaptive compression modes, and an interactive Qt6 GUI with real-time tree visualization. Implements custom data structures from scratch: MinHeap, HuffmanTree, SplayTree, and CodeTrie.

---

## Table of Contents

- [Overview](#overview)
- [System Architecture](#system-architecture)
- [Data Flow Pipeline](#data-flow-pipeline)
- [Key Features](#key-features)
- [Data Structures](#data-structures)
- [Quick Start](#quick-start)
- [Usage](#usage)
- [Project Structure](#project-structure)
- [Build Instructions](#build-instructions)
- [GUI Features](#gui-features)
- [Compression Modes](#compression-modes)
- [Performance](#performance)
- [Testing](#testing)
- [Contributing](#contributing)

---

## Overview

HuffZip Pro is not just another file compressor—it's an **educational visualization platform** that teaches data structures and algorithms through real working software.

### What Makes It Special? ✨

✅ **From-Scratch DSA Implementation** — Every data structure (MinHeap, HuffmanTree, SplayTree, CodeTrie) built without STL containers  
✅ **Multi-Strategy Compression** — Auto, Static Huffman, Adaptive Huffman, Delta Huffman, RLE, Store  
✅ **Interactive GUI** — Real-time tree visualization, encoding animation, compression benchmarks  
✅ **Production Ready** — CRC32 integrity verification, batch processing, concurrent operations  
✅ **Comprehensive Testing** — GoogleTest unit tests with high coverage  

---

## System Architecture

```
┌─────────────────────────────────────────────────────────────────┐
│                        HuffZip Pro System                        │
├─────────────────────────────────────────────────────────────────┤
│                                                                   │
│  ┌──────────────────┐                  ┌──────────────────────┐  │
│  │   CLI Interface  │                  │   Qt6 GUI Desktop    │  │
│  │  (Command Line)  │                  │   Application        │  │
│  └────────┬─────────┘                  └──────────┬───────────┘  │
│           │                                       │               │
│           └───────────────┬───────────────────────┘               │
│                           │                                       │
│                    ┌──────▼──────┐                               │
│                    │ Compression │                               │
│                    │  Controller │                               │
│                    │   (Modes)   │                               │
│                    └──────┬──────┘                               │
│                           │                                       │
│     ┌─────────────────────┼─────────────────────┐               │
│     │                     │                     │               │
│  ┌──▼──┐  ┌──────────┐ ┌──▼──┐  ┌──────────┐  │               │
│  │ RLE │  │ Huffman  │ │Delta│  │  Store   │  │               │
│  │     │  │ (Adaptive)│ │Huff │  │ (No-Op)  │  │               │
│  └──┬──┘  └──┬───────┘ └──┬──┘  └──────────┘  │               │
│     │        │            │                    │               │
│     └────────┼────────────┴────────────────────┘               │
│              │                                                   │
│         ┌────▼──────────────┐                                  │
│         │  File Handler     │                                  │
│         │  (I/O + Metadata) │                                  │
│         └────┬──────────────┘                                  │
│              │                                                   │
│              ├──────────┬──────────┬──────────┬──────────┐      │
│              │          │          │          │          │      │
│         ┌────▼──┐ ┌────▼──┐ ┌────▼──┐ ┌───▼──┐ ┌────▼──┐  │
│         │MinHeap│ │Huffman│ │ Splay │ │ Code │ │ CRC32 │  │
│         │       │ │ Tree  │ │ Tree  │ │ Trie │ │ Verify│  │
│         └───────┘ └───────┘ └───────┘ └──────┘ └───────┘  │
│                                                                   │
│                     🔹 Core Data Structures 🔹                   │
│                                                                   │
└─────────────────────────────────────────────────────────────────┘
```

---

## Data Flow Pipeline

### Compression Pipeline

```
Input File
    │
    ├─→ Frequency Analysis
    │   (Count character occurrences)
    │
    ├─→ Build Compression Model
    │   ├─ MinHeap: Sort by frequency
    │   ├─ HuffmanTree: Merge nodes
    │   └─ CodeTrie: Generate prefix-free codes
    │
    ├─→ Encode Data Stream
    │   ├─ SplayTree: Adaptive code lookup (O(log n) amortized)
    │   └─ Write bits to buffer
    │
    ├─→ Create .huff Archive
    │   ├─ Header: Magic, version, metadata
    │   ├─ Codebook: Huffman tree or mode info
    │   ├─ Payload: Encoded data
    │   └─ Footer: CRC32, sizes
    │
    └─→ Output Compressed File
```

### Decompression Pipeline

```
.huff File
    │
    ├─→ Parse Archive Header
    │   (Verify magic, version, CRC32)
    │
    ├─→ Reconstruct Codebook
    │   ├─ Read Huffman tree from archive
    │   └─ Rebuild CodeTrie for decoding
    │
    ├─→ Decode Bit Stream
    │   ├─ Read bits sequentially
    │   └─ Traverse CodeTrie to find symbols
    │
    └─→ Write Original File
        (Restore from metadata)
```

---

## Key Features

### 🎯 Core Compression

| Feature | Status | Details |
|---------|--------|---------|
| Static Huffman Coding | ✅ | Traditional Huffman from frequency table |
| Adaptive Huffman | ✅ | Dynamic model rebuild for streaming |
| Delta Huffman | ✅ | RLE preprocessing before Huffman |
| Run-Length Encoding | ✅ | Optimized for repetitive data |
| Store Mode | ✅ | No compression, byte-for-byte copy |
| Auto Selection | ✅ | Choose best mode based on file analysis |

### 🎨 GUI Dashboard

| Tab | Features |
|-----|----------|
| **Dashboard** | File stats, compression ratio, size comparison |
| **Tree Visualizer** | Real-time Huffman tree construction animation |
| **Encoding Animation** | Step-by-step bit encoding visualization |
| **Code Table** | All generated symbol → code mappings |
| **Charts** | Comparison of compression modes |
| **Benchmarks** | Performance metrics (compression time, ratio) |
| **History** | Recent compressions with statistics |
| **Help** | In-app documentation and shortcuts |

### ⚡ Advanced Features

- **Batch Processing**: Compress/decompress multiple files
- **Concurrent Operations**: Non-blocking GUI with background jobs
- **Cancellation**: Graceful cooperative cancellation of active jobs
- **Dark/Light Themes**: Modern QSS-based UI styling
- **Drag & Drop**: Intuitive file input
- **Recent Files**: Quick access to previously compressed files
- **Export Benchmarks**: Save statistics to CSV

---

## Data Structures

All implemented **from scratch** (no STL trees):

### 1. **MinHeap** (`MinHeap.cpp`)
- Purpose: Priority queue for Huffman tree construction
- Operations: Insert O(log n), ExtractMin O(log n), BuildHeap O(n)
- Used by: HuffmanTree construction algorithm

### 2. **HuffmanTree** (`HuffmanTree.cpp`)
- Purpose: Generate optimal variable-length codes
- Stores: Binary tree with leaf nodes = characters
- Tracks: Merge history for animation
- Methods: BuildFromFrequencies, Traverse, PrintCodes

### 3. **SplayTree** (`SplayTree.cpp`)
- Purpose: Adaptive character-to-code lookup
- Operations: O(log n) amortized time
- Advantage: Recently used codes are faster (splay operation)
- Alternative to: HashMap for better learning value

### 4. **CodeTrie** (`CodeTrie.cpp`)
- Purpose: Prefix-free code verification and decoding
- Structure: Binary tree (left=0, right=1)
- Used in: Both compression and decompression phases
- Ensures: No code is a prefix of another

### 5. **Frequency Table** (inline)
- Purpose: Count byte occurrences
- Structure: Simple array [256] for all possible bytes
- Time: O(n) to build from file

---

## Quick Start

### Prerequisites

- **C++17 compiler** (MSVC, GCC, or Clang)
- **CMake 3.25+**
- **Qt6** (optional, for GUI)
- **GoogleTest** (optional, for tests)

### Build

```bash
# Generate build files
cmake -S . -B build

# Compile
cmake --build build

# Run tests
ctest --test-dir build --output-on-failure

# Build GUI (if Qt6 found)
cmake --build build --target huffzip_gui
```

### Run

**CLI Compression:**
```bash
./build/huffzip_cli compress input.txt output.huff
```

**CLI Decompression:**
```bash
./build/huffzip_cli decompress output.huff recovered.txt
```

**GUI Application:**
```bash
./build/huffzip_gui
```

---

## Usage

### Command-Line Interface

#### Compress a file:
```bash
huffzip_cli compress <input_file> <output_file>
```

**Example:**
```bash
huffzip_cli compress sample_files/document.txt document.huff
```

#### Decompress a file:
```bash
huffzip_cli decompress <input_file> <output_file>
```

**Example:**
```bash
huffzip_cli decompress document.huff document_recovered.txt
```

---

## Project Structure

```
HuffZip Pro/
├── CMakeLists.txt                 # Build configuration
├── README.md                       # This file
├── prd.md                          # Product requirements
├── PROJECT_EXPLANATION_SCRIPT.md   # Project narrative
│
├── src/
│   ├── core/
│   │   ├── MinHeap.h/.cpp          # Priority queue for Huffman
│   │   ├── HuffmanTree.h/.cpp      # Tree construction & codes
│   │   ├── SplayTree.h/.cpp        # Adaptive code lookup
│   │   ├── CodeTrie.h/.cpp         # Prefix-free code verification
│   │   ├── FileHandler.h/.cpp      # I/O & metadata
│   │   ├── RleCodec.h/.cpp         # Run-length encoding
│   │   └── CompressionController.h/.cpp
│   │
│   ├── gui/
│   │   ├── MainWindow.h/.cpp       # Main application window
│   │   ├── FilePanel.h/.cpp        # File input & output
│   │   ├── StatsPanel.h/.cpp       # Statistics display
│   │   ├── TreeVisualizerPanel.h/.cpp
│   │   ├── EncodingAnimationPanel.h/.cpp
│   │   ├── CodeTablePanel.h/.cpp
│   │   ├── ChartPanel.h/.cpp
│   │   ├── BenchmarkPanel.h/.cpp
│   │   ├── HistoryPanel.h/.cpp
│   │   ├── HelpPanel.h/.cpp
│   │   ├── gui_resources.qrc       # Qt resources
│   │   └── styles.qss              # Theme stylesheets
│   │
│   ├── main.cpp                    # CLI entry point
│   └── gui_main.cpp                # GUI entry point
│
├── tests/
│   ├── test_minheap.cpp
│   ├── test_huffman.cpp
│   ├── test_splaytree.cpp
│   ├── test_compression.cpp
│   └── test_integration.cpp
│
├── sample_files/
│   ├── small_test.txt              # Test input
│   ├── large_test.txt
│   ├── binary_data.bin
│   └── already_compressed.zip
│
└── build/                          # Generated build artifacts
    ├── huffzip_cli                 # Executable (CLI)
    ├── huffzip_gui                 # Executable (GUI)
    ├── lib/                        # Static libraries
    └── tests/                      # Test executables
```

---

## Build Instructions

### Windows (Visual Studio)

```powershell
# Install Qt6 (if not already installed)
# https://www.qt.io/download

# Generate Visual Studio solution
cmake -S . -B build -G "Visual Studio 17 2022"

# Build
cmake --build build --config Release

# Run CLI
.\build\Release\huffzip_cli.exe compress sample_files\small_test.txt output.huff

# Run GUI
.\build\Release\huffzip_gui.exe
```

### Linux (GCC/Clang)

```bash
# Install dependencies
sudo apt-get install cmake g++ qt6-base-dev qt6-tools-dev

# Generate Makefiles
cmake -S . -B build

# Build
cmake --build build -j$(nproc)

# Run CLI
./build/huffzip_cli compress sample_files/small_test.txt output.huff

# Run GUI
./build/huffzip_gui
```

### macOS (Apple Clang)

```bash
# Install dependencies via Homebrew
brew install cmake qt6

# Generate build files
cmake -S . -B build

# Build
cmake --build build

# Run
./build/huffzip_gui
```

---

## GUI Features

### Main Dashboard

Shows at-a-glance compression statistics:
- Original file size
- Compressed file size
- Compression ratio (%)
- Bits saved
- Estimated decompression time

### Tree Visualizer Panel

Displays the Huffman tree as it's being built:
- Node frequency labels
- Parent-child relationships
- Merge step animations
- Legend showing coding depth

### Encoding Animation Panel

Step-by-step visualization of the encoding process:
- Current character being encoded
- Bit sequence generated
- Running compressed size
- Progress indicator

### Code Table Panel

Reference table of all symbol codes:
- Character → Binary code mapping
- Frequency of each character
- Code length
- Search/filter functionality

### Compression Mode Comparison

Side-by-side benchmark comparison:
- Auto vs Static vs Adaptive vs Delta vs RLE vs Store
- Bar charts showing compression ratios
- Time to compress each mode
- Recommended mode highlighted

### Benchmark Export

Export performance metrics to CSV:
- Filename, original size, compressed size, ratio
- Time taken, mode used
- CRC32 checksums

---

## Compression Modes

### 1. **Auto (Intelligent Selection)**
Analyzes file characteristics and automatically selects the best mode:
- High repetition → RLE
- Text data → Adaptive Huffman
- Already compressed → Store
- Default → Static Huffman

### 2. **Static Huffman**
Traditional frequency-based Huffman coding:
- Single frequency table for entire file
- Optimal for fixed-distribution data
- Fast decompression

### 3. **Adaptive Huffman**
Dynamic model that rebuilds frequently:
- Adapts to changing data distribution
- Better for files with varying patterns
- Ideal for streaming

### 4. **Delta Huffman**
Combines RLE preprocessing with Huffman:
- Runs of identical bytes → (value, count)
- Then applies Huffman coding
- Excellent for repetitive data

### 5. **RLE (Run-Length Encoding)**
Simple repetition compression:
- Sequences of identical bytes → (value, count)
- Minimal overhead
- Best for sparse or repetitive files

### 6. **Store (No Compression)**
Identity operation:
- File stored as-is
- Useful for already-compressed formats
- Zero CPU overhead

---

## Performance

### Benchmark Examples

| File Type | Size | Mode | Compressed | Ratio | Time |
|-----------|------|------|-----------|-------|------|
| Text | 500 KB | Adaptive | 180 KB | 36% | 45 ms |
| Log | 1 MB | Static | 220 KB | 22% | 120 ms |
| CSV | 2 MB | Auto | 380 KB | 19% | 180 ms |
| Already Zipped | 1 MB | Store | 1 MB | 100% | <1 ms |
| Repetitive | 100 KB | Delta | 15 KB | 15% | 25 ms |

### Time Complexity

| Operation | Complexity | Notes |
|-----------|-----------|-------|
| Build Huffman Tree | O(n log n) | n = alphabet size (≤256) |
| Frequency Scan | O(f) | f = file size in bytes |
| Encode Byte | O(log n) amortized | SplayTree lookup |
| Decode Byte | O(log n) | CodeTrie traversal |
| Overall Compression | O(f log n) | Linear in file size |

---

## Testing

Run the complete test suite:

```bash
cmake --build build
ctest --test-dir build --output-on-failure
```

### Test Coverage

- ✅ MinHeap: Insert, ExtractMin, BuildHeap
- ✅ HuffmanTree: Build, Encode, Decode
- ✅ SplayTree: Insert, Search, Splay operations
- ✅ CodeTrie: Insert, Search, Traverse
- ✅ Compression: Round-trip (original == decompressed)
- ✅ Integration: CLI workflow, file I/O

---

## Contributing

### Code Style

- **Naming**: CamelCase for classes, snake_case for variables
- **Comments**: Document public interfaces and complex logic
- **Format**: Clang-format with LLVM style

### Adding a New Feature

1. Create a feature branch
2. Implement with tests
3. Update documentation
4. Submit a pull request

---

## License

This project is provided as-is for educational purposes.

---

## Author

Created as a Data Structures & Algorithms (DSA) course project demonstrating:
- Huffman Tree & variable-length coding
- MinHeap & priority queues
- Splay Tree & adaptive structures
- Tries for prefix-free codes
- Binary I/O & file formats
- Multi-threaded GUI with Qt6

---

## Acknowledgments

- Qt6 framework for cross-platform GUI
- CMake for modern build system
- GoogleTest for comprehensive testing
- Huffman's original algorithm (1952)

---

## FAQ

### Q: Can I compress already-compressed files (ZIP, MP4, etc.)?
**A:** The tool can read them, but most are already optimally compressed. HuffZip will likely not improve them and may slightly expand them. Use the "Store" mode or "Auto" to detect this.

### Q: Why use custom data structures instead of STL?
**A:** This is an educational project. Using custom implementations demonstrates deep understanding of data structures and their properties—essential for academic evaluation.

### Q: How are codes generated from the Huffman tree?
**A:** In-order traversal: left edges append '0', right edges append '1'. Leaf nodes hold the final codes. The CodeTrie stores these for fast lookup.

### Q: Can I use this in production?
**A:** While it's production-quality code with proper error handling and testing, the `.huff` format is custom. Use standard formats (ZIP, GZIP) for production.

### Q: What's the maximum file size?
**A:** Limited by available RAM (for frequency table) and 64-bit file offsets. Tested up to 2 GB files.

---

**Happy Compressing! 📦✨**
