# HuffZip Pro — Product Requirements Document (PRD)
### Adaptive Huffman + Splay Tree File Compressor with Live Tree Visualization
**Version:** 1.0  
**Author:** [Your Name]  
**Subject:** Advanced Data Structures (ADS)  
**Year:** 2nd Year B.Tech — Computer Science  
**Document Type:** Complete Project Requirements Document  

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Problem Statement](#2-problem-statement)
3. [Goals and Objectives](#3-goals-and-objectives)
4. [Syllabus Mapping](#4-syllabus-mapping)
5. [Tech Stack](#5-tech-stack)
6. [System Architecture](#6-system-architecture)
7. [Data Structures Used](#7-data-structures-used)
8. [Feature List](#8-feature-list)
9. [UI Design Specification](#9-ui-design-specification)
10. [Module Breakdown](#10-module-breakdown)
11. [File Structure](#11-file-structure)
12. [Algorithm Flow](#12-algorithm-flow)
13. [Time and Space Complexity](#13-time-and-space-complexity)
14. [Week-by-Week Build Plan](#14-week-by-week-build-plan)
15. [Testing Plan](#15-testing-plan)
16. [Project Report Outline](#16-project-report-outline)
17. [What Makes This Unique](#17-what-makes-this-unique)

---

## 1. Project Overview

**Project Name:** HuffZip Pro  
**Tagline:** Compress smarter. Visualize deeper.

HuffZip Pro is a desktop file compression application built entirely in C++ with a Qt6 GUI. It uses a hybrid approach — combining a **Huffman Tree** for generating optimal variable-length codes and a **Splay Tree** for fast adaptive character code lookup during encoding. The application also includes a **live step-by-step tree visualization** engine that shows users exactly how the Huffman Tree is built, merge by merge, in real time.

This is **not just a compressor** — it is an educational visualization tool and a fully working compressor/decompressor that can handle real files.

---

## 2. Problem Statement

Standard file compression tools (like WinZip or 7-Zip) are black boxes. Students and learners cannot see what is happening internally. Existing open-source student projects on GitHub:

- Only implement Huffman without any additional data structure from the syllabus
- Have no GUI or have a very basic text-based UI
- Do not visualize the tree building process
- Do not use Splay Trees or any adaptive structure for code lookup
- Cannot show step-by-step merge animations

HuffZip Pro solves all of these problems by building a production-quality tool that is also a live educational visualizer.

---

## 3. Goals and Objectives

### Primary Goals
- Compress any `.txt`, `.csv`, `.log`, or `.cpp` file using Huffman coding
- Decompress the file back to the original with zero data loss (lossless)
- Visualize the Huffman Tree being built node by node in the GUI
- Use a Splay Tree for O(log n) amortized code lookup instead of a hash map

### Secondary Goals
- Show a live frequency table updating as the file is read
- Display compression ratio, bits saved, original size vs compressed size
- Step-by-step animation — user clicks "Next Step" to see each tree merge
- Show the generated binary codes for each character in a table
- Save and load `.huff` compressed files

### Stretch Goals
- Compare Huffman vs RLE (Run Length Encoding) on the same file
- Compression history log (which files were compressed, ratios)
- Dark mode and light mode UI toggle

---

## 4. Syllabus Mapping

This project directly covers the following units from the ADS syllabus:

| Unit | Topic from Syllabus | Where Used in Project |
|------|--------------------|-----------------------|
| Unit 1 | Huffman Tree | Core compression tree |
| Unit 1 | Heap Tree (Min Heap) | Building the priority queue for Huffman construction |
| Unit 1 | Splay Tree | Adaptive code lookup during encoding |
| Unit 2 | Priority Queue (Min Heap) | Selecting the two minimum frequency nodes at each step |
| Unit 2 | Double Ended Priority Queue | Used in the comparison mode (RLE stretch goal) |
| Unit 3 | Tries (optional add-on) | Storing generated codes as a Trie for prefix verification |

Every core data structure implemented is written **from scratch** in C++ — no STL trees, no map for code storage. This is critical for academic evaluation.

---

## 5. Tech Stack

This tech stack is specifically chosen to be different from every existing GitHub project in this space.

### 5.1 Core Language
- **C++17** — mandatory for structured bindings, `std::optional`, `std::filesystem`
- Standard: ISO C++17 (`-std=c++17` compiler flag)

### 5.2 GUI Framework
- **Qt 6.6** (Qt Widgets + Qt Charts + Qt Concurrent)
- Why Qt and not others: Qt has `QGraphicsScene` which allows drawing tree nodes as interactive graphics objects — perfect for the Huffman tree visualizer
- Qt is free for open-source projects (LGPL license)
- **Qt Creator IDE** — free, cross-platform, integrates with CMake

### 5.3 Build System
- **CMake 3.25+** — not qmake (qmake is outdated; CMake is industry standard)
- `CMakeLists.txt` manages all Qt module linking and C++17 flags

### 5.4 Qt Modules Used (each serves a specific purpose)

| Qt Module | Purpose |
|-----------|---------|
| `Qt::Widgets` | Main window, buttons, labels, layouts |
| `Qt::Charts` | Bar chart showing compression ratio visually |
| `Qt::Concurrent` | Run compression in background thread (no UI freeze) |
| `Qt::Core` | File I/O, QByteArray for binary data |
| `Qt::Gui` | QFont, QPainter for custom tree node drawing |

### 5.5 Custom Data Structures (all written from scratch in C++)
- Custom `MinHeap<T>` templated class
- Custom `HuffmanTree` class
- Custom `SplayTree<K,V>` templated class
- Custom `TrieNode` (optional, for code prefix validation)

### 5.6 No STL containers for core DS
- No `std::priority_queue` — you write your own `MinHeap`
- No `std::map` or `std::unordered_map` for code lookup — you use your `SplayTree`
- `std::vector` is allowed for dynamic arrays only
- `std::string` and `std::fstream` allowed for I/O

### 5.7 Testing
- **Google Test (gtest)** — unit test each data structure independently
- Added as a CMake dependency via FetchContent

### 5.8 Version Control
- **Git** with GitHub — commit after each feature module

---

## 6. System Architecture

```
┌─────────────────────────────────────────────────┐
│                   Qt GUI Layer                   │
│  MainWindow → FilePanel → VisualizerPanel        │
│  StatsPanel → StepControlPanel → CodeTablePanel  │
└────────────────────┬────────────────────────────┘
                     │ calls
┌────────────────────▼────────────────────────────┐
│               Controller Layer                   │
│  CompressionController  DecompressionController  │
│  VisualizationController                         │
└────────────────────┬────────────────────────────┘
                     │ uses
┌────────────────────▼────────────────────────────┐
│            Core Engine Layer (C++)               │
│                                                  │
│  ┌──────────────┐  ┌──────────────┐             │
│  │  HuffmanTree │  │  MinHeap     │             │
│  │  (Unit 1)    │  │  (Unit 2)    │             │
│  └──────────────┘  └──────────────┘             │
│                                                  │
│  ┌──────────────┐  ┌──────────────┐             │
│  │  SplayTree   │  │  FileHandler │             │
│  │  (Unit 1)    │  │  (I/O)       │             │
│  └──────────────┘  └──────────────┘             │
└────────────────────┬────────────────────────────┘
                     │ reads/writes
┌────────────────────▼────────────────────────────┐
│                 File System                      │
│  input.txt  →  input.huff  →  output.txt        │
└─────────────────────────────────────────────────┘
```

---

## 7. Data Structures Used

### 7.1 MinHeap (Priority Queue)
**Purpose:** At each step of Huffman tree construction, we need the two nodes with the lowest frequency. A MinHeap gives us this in O(log n).

**Operations needed:**
- `insert(Node*)` — O(log n)
- `extractMin()` — O(log n)
- `size()` — O(1)
- `heapifyUp(int index)` — internal
- `heapifyDown(int index)` — internal

**Internal storage:** `std::vector<Node*>` (array-based heap)

**Why not STL `priority_queue`:** Academic requirement — must implement from scratch to demonstrate understanding of Unit 2.

---

### 7.2 HuffmanTree
**Purpose:** The core compression data structure. Builds an optimal prefix-free binary tree based on character frequencies.

**Key operations:**
- `buildTree(map<char,int> freqTable)` — O(n log n)
- `generateCodes(Node* root, string code)` — O(n)
- `encode(string text)` — O(n)
- `decode(string bits, Node* root)` — O(n)
- `getStepHistory()` — returns vector of merge steps for visualization

**Node structure:**
```
struct HuffNode {
    char     character;   // '\0' for internal nodes
    int      frequency;
    HuffNode* left;
    HuffNode* right;
    int      stepNumber;  // which merge step created this node
}
```

**Step history:** Every time two nodes are merged, the result is recorded in a `vector<MergeStep>`. This powers the step-by-step visualizer in the GUI.

---

### 7.3 SplayTree (The Unique Part)
**Purpose:** After generating Huffman codes, they need to be looked up during encoding (character → binary code). A Splay Tree is used instead of a hash map.

**Why Splay Tree:**
- Self-adjusting: frequently accessed characters (like 'e', 'a', 't' in English text) automatically move to the root
- This means the most common characters get O(1) amortized access after a few uses
- Directly maps to Unit 1 (Splay Tree) of the syllabus

**Operations:**
- `insert(char key, string code)` — inserts character with its Huffman code
- `search(char key)` → returns `string` code — splays the node to root
- `splay(Node* node)` — rotates the node up to root using zig, zig-zig, zig-zag

**Internal rotations:**
- `rotateLeft(Node* x)`
- `rotateRight(Node* x)`
- Zig case: single rotation (parent is root)
- Zig-Zig case: double rotation same direction
- Zig-Zag case: double rotation opposite direction

**Why this is better than map for this use case:**
In real text, character frequency follows Zipf's law — a few characters appear very often. The Splay Tree exploits this by keeping hot characters near the root, giving better real-world performance than a balanced BST.

---

### 7.4 Frequency Table
**Storage:** Simple array `int freq[256]` — one slot per ASCII character.  
**Building:** Single pass through the file — O(n).

---

## 8. Feature List

### Core Features (Must Complete)
- [ ] F1 — Upload any `.txt`, `.csv`, `.log`, `.cpp` file via file dialog
- [ ] F2 — Read file and build frequency table
- [ ] F3 — Build MinHeap from frequency table
- [ ] F4 — Build Huffman Tree using MinHeap
- [ ] F5 — Generate codes using Splay Tree storage
- [ ] F6 — Encode file to `.huff` binary format
- [ ] F7 — Save `.huff` compressed file to disk
- [ ] F8 — Load `.huff` file and decompress back to original
- [ ] F9 — Verify decompressed file matches original (byte comparison)
- [ ] F10 — Display original size, compressed size, compression ratio
- [ ] F11 — Draw Huffman Tree in GUI using QGraphicsScene
- [ ] F12 — Step-by-step tree builder with Next/Prev buttons

### UI Features (Must Complete)
- [ ] F13 — Live frequency table panel (shows char, frequency, code, bits)
- [ ] F14 — Progress bar during compression
- [ ] F15 — Tree node tooltip: hover a node to see its character and frequency
- [ ] F16 — Highlight the current merge step in the visualizer
- [ ] F17 — Download/save buttons for compressed and decompressed files

### Stretch Features (If Time Permits)
- [ ] F18 — RLE compression mode for comparison
- [ ] F19 — Side-by-side ratio comparison chart (QtCharts bar chart)
- [ ] F20 — Compression history log (QListWidget)
- [ ] F21 — Dark mode / Light mode toggle

---

## 9. UI Design Specification

### 9.1 Main Window Layout

```
┌─────────────────────────────────────────────────────────────────┐
│  HuffZip Pro                                    [─] [□] [✕]    │
├──────────────┬──────────────────────────────────────────────────┤
│              │                                                  │
│  FILE PANEL  │           TREE VISUALIZER PANEL                  │
│              │                                                  │
│  [Upload]    │    (QGraphicsScene — draws tree nodes here)       │
│              │                                                  │
│  File: --    │    Step: 3 of 12     [◀ Prev] [Next ▶] [Auto]   │
│  Size: --    │                                                  │
│              ├──────────────────────────────────────────────────┤
│  [Compress]  │           STATS PANEL                            │
│  [Decomp]    │  Original: 45 KB   Compressed: 26 KB   Ratio: 42%│
│              │  Bits saved: 152,000    Entropy: 4.21 bits/char  │
├──────────────┴──────────────────────────────────────────────────┤
│              FREQUENCY + CODE TABLE                             │
│  Char │ Freq │ Huffman Code │ Bits Used │ Bits Saved           │
│  'e'  │ 210  │ 00           │ 2         │ 6                    │
│  't'  │ 185  │ 010          │ 3         │ 5                    │
│  ...  │ ...  │ ...          │ ...       │ ...                  │
└─────────────────────────────────────────────────────────────────┘
```

### 9.2 Color Scheme

| Element | Color |
|---------|-------|
| Background | #1E1E2E (dark navy) |
| Panel background | #2A2A3E |
| Accent / buttons | #7C6AF7 (purple) |
| Tree leaf nodes | #4CAF50 (green) |
| Tree internal nodes | #7C6AF7 (purple) |
| Merge highlight | #FF9800 (orange — current step) |
| Text primary | #FFFFFF |
| Text secondary | #9999BB |
| Border | #3A3A55 |

### 9.3 Tree Visualizer Panel

- Uses `QGraphicsScene` + `QGraphicsView`
- Each node is a `QGraphicsEllipseItem` with a `QGraphicsTextItem` child
- Leaf nodes: green circles, show character (e.g., `'e'`) and frequency
- Internal nodes: purple circles, show combined frequency only
- Edges: `QGraphicsLineItem` connecting parent to children
- Current merge step node: orange/highlighted
- Pan and zoom: user can scroll and zoom the tree canvas
- `QPropertyAnimation` on node opacity for smooth appear animation

### 9.4 Step Controls

```
[◀ First]  [◀ Prev]  Step 3 of 12  [Next ▶]  [Last ▶]  [▶ Auto Play]
```

- Auto Play mode: automatically advances one step every 800ms using `QTimer`
- Speed slider: slow (2000ms) to fast (200ms)

### 9.5 File Panel

```
┌──────────────────────┐
│  [📂 Upload File]    │
│                      │
│  File: sample.txt    │
│  Size: 45,231 bytes  │
│  Chars: 45,231       │
│  Unique: 62          │
│                      │
│  [⚡ Compress]       │
│  [📤 Decompress]     │
│                      │
│  [💾 Save .huff]     │
│  [💾 Save output]    │
└──────────────────────┘
```

---

## 10. Module Breakdown

### Module 1: MinHeap (`MinHeap.h / MinHeap.cpp`)
Implements the min-priority queue used to select lowest-frequency nodes.

**Class:** `MinHeap`  
**Methods:**
- `void insert(HuffNode* node)`
- `HuffNode* extractMin()`
- `int size() const`
- `bool isEmpty() const`

**Private:**
- `std::vector<HuffNode*> heap`
- `void heapifyUp(int i)`
- `void heapifyDown(int i)`
- `void swap(int i, int j)`

---

### Module 2: HuffmanTree (`HuffmanTree.h / HuffmanTree.cpp`)
Builds the Huffman tree using MinHeap and records every merge step.

**Class:** `HuffmanTree`  
**Methods:**
- `void build(const int freq[256])`
- `std::string encode(const std::string& text)`
- `std::string decode(const std::string& bits)`
- `std::vector<MergeStep> getSteps() const`
- `HuffNode* getRoot() const`

**Struct: MergeStep**
```cpp
struct MergeStep {
    HuffNode* left;        // node merged from left
    HuffNode* right;       // node merged from right
    HuffNode* result;      // new parent node
    int stepNumber;
};
```

---

### Module 3: SplayTree (`SplayTree.h / SplayTree.cpp`)
Stores and retrieves Huffman codes with self-adjusting access.

**Class:** `SplayTree`  
**Methods:**
- `void insert(char key, const std::string& code)`
- `std::string search(char key)`
- `bool contains(char key) const`

**Private:**
- `void splay(Node* node)`
- `void rotateLeft(Node* node)`
- `void rotateRight(Node* node)`

---

### Module 4: FileHandler (`FileHandler.h / FileHandler.cpp`)
Handles all file I/O, frequency counting, and binary packing.

**Class:** `FileHandler`  
**Methods:**
- `std::string readTextFile(const std::string& path)`
- `void buildFreqTable(const std::string& text, int freq[256])`
- `void writeCompressed(const std::string& path, const HuffmanTree& tree, const std::string& encoded)`
- `std::pair<HuffNode*, std::string> readCompressed(const std::string& path)`
- `long getFileSize(const std::string& path)`

**Binary format of `.huff` file:**
```
[4 bytes]  magic number: 0x48554646 ("HUFF")
[4 bytes]  number of unique characters
[N x 5 bytes] char + frequency for each unique char
[4 bytes]  number of encoded bits
[variable] encoded bitstream (packed into bytes)
```

---

### Module 5: CompressionController (`CompressionController.h / .cpp`)
Connects the core engine to the GUI. Runs compression in a background thread.

**Class:** `CompressionController : public QObject`  
**Signals:**
- `void progressUpdated(int percent)`
- `void compressionDone(CompressionResult result)`
- `void stepReady(MergeStep step)`

**Slots:**
- `void startCompression(QString filePath)`
- `void startDecompression(QString filePath)`

**Uses:** `QtConcurrent::run()` to push compression to a worker thread so the GUI stays responsive.

---

### Module 6: TreeVisualizerWidget (`TreeVisualizerWidget.h / .cpp`)
Qt widget that draws the Huffman tree on a `QGraphicsScene`.

**Class:** `TreeVisualizerWidget : public QWidget`  
**Methods:**
- `void loadTree(HuffNode* root)`
- `void showStep(int stepIndex)`
- `void highlightNode(HuffNode* node)`
- `void clear()`

**Internal helpers:**
- `void drawNode(HuffNode* node, int x, int y, int level)`
- `void drawEdge(QPointF from, QPointF to)`
- `QPointF calculatePosition(HuffNode* node, int level)`

---

### Module 7: MainWindow (`MainWindow.h / MainWindow.cpp`)
Top-level Qt window that holds all panels.

**Panels owned:**
- `FilePanel* filePanel`
- `TreeVisualizerWidget* visualizerPanel`
- `StatsPanel* statsPanel`
- `CodeTableWidget* codeTablePanel`
- `StepControlPanel* stepControlPanel`

---

## 11. File Structure

```
HuffZipPro/
│
├── CMakeLists.txt
├── README.md
│
├── src/
│   ├── core/
│   │   ├── HuffNode.h
│   │   ├── MinHeap.h
│   │   ├── MinHeap.cpp
│   │   ├── HuffmanTree.h
│   │   ├── HuffmanTree.cpp
│   │   ├── SplayTree.h
│   │   ├── SplayTree.cpp
│   │   └── FileHandler.h
│   │   └── FileHandler.cpp
│   │
│   ├── controller/
│   │   ├── CompressionController.h
│   │   └── CompressionController.cpp
│   │
│   ├── gui/
│   │   ├── MainWindow.h
│   │   ├── MainWindow.cpp
│   │   ├── FilePanel.h
│   │   ├── FilePanel.cpp
│   │   ├── TreeVisualizerWidget.h
│   │   ├── TreeVisualizerWidget.cpp
│   │   ├── StatsPanel.h
│   │   ├── StatsPanel.cpp
│   │   ├── CodeTableWidget.h
│   │   ├── CodeTableWidget.cpp
│   │   └── StepControlPanel.h
│   │   └── StepControlPanel.cpp
│   │
│   └── main.cpp
│
├── tests/
│   ├── CMakeLists.txt
│   ├── test_minheap.cpp
│   ├── test_huffmantree.cpp
│   └── test_splaytree.cpp
│
├── assets/
│   └── icons/
│       ├── upload.png
│       ├── compress.png
│       └── decompress.png
│
└── sample_files/
    ├── small_test.txt
    ├── medium_test.txt
    └── large_test.txt
```

---

## 12. Algorithm Flow

### 12.1 Compression Flow

```
START
  │
  ▼
Read file → get raw text string
  │
  ▼
Build freq[256] array — count each ASCII character
  │
  ▼
Insert all non-zero freq chars into MinHeap
  │
  ▼
LOOP while heap.size() > 1:
  │   left  = heap.extractMin()
  │   right = heap.extractMin()
  │   merged = new HuffNode('\0', left.freq + right.freq)
  │   merged.left = left, merged.right = right
  │   record MergeStep → push to stepHistory vector
  │   heap.insert(merged)
  │
  ▼
root = heap.extractMin()  ← Huffman Tree complete
  │
  ▼
Traverse tree recursively → generateCodes()
  For each leaf: splayTree.insert(char, code)
  │
  ▼
Encode text:
  For each char in text:
    code = splayTree.search(char)   ← Splay Tree lookup
    append code to encodedBits string
  │
  ▼
Pack bits into bytes → write to .huff file
  (store tree structure in file header for decompression)
  │
  ▼
Update GUI: show stats, load tree into visualizer
END
```

### 12.2 Decompression Flow

```
START
  │
  ▼
Read .huff file → parse header (magic number check)
  │
  ▼
Rebuild freq table from header data
  │
  ▼
Rebuild Huffman Tree (same algorithm → same tree)
  │
  ▼
Read encoded bitstream
  │
  ▼
Traverse tree bit by bit:
  bit=0 → go left, bit=1 → go right
  reach leaf → output character, go back to root
  │
  ▼
Write decoded text to output file
  │
  ▼
Verify: compare original vs decoded byte-by-byte
END
```

---

## 13. Time and Space Complexity

### 13.1 Time Complexity

| Operation | Data Structure | Complexity | Explanation |
|-----------|---------------|------------|-------------|
| Read file | `fstream` | O(n) | n = file size in bytes |
| Build frequency table | Array `freq[256]` | O(n) | Single pass through text |
| Build MinHeap | MinHeap | O(k log k) | k = unique characters ≤ 256 |
| Build Huffman Tree | MinHeap (k-1 merges) | O(k log k) | Each merge = 2 extractions + 1 insert |
| Generate codes | Recursive DFS | O(k) | Visit each node once |
| Load codes into Splay Tree | SplayTree insert x k | O(k log k) | k insertions |
| Encode file | SplayTree search x n | O(n log k) amortized | n chars, each lookup O(log k) amortized |
| Splay hot characters | SplayTree splay | O(log k) amortized | Better in practice due to self-adjustment |
| Pack bits to bytes | Bitwise ops | O(n) | |
| Write compressed file | `fstream` | O(n) | |
| **Total Compression** | | **O(n log k)** | Dominated by encoding pass |
| Decode file | Tree traversal | O(m) | m = compressed bits |
| **Total Decompression** | | **O(m)** | |

### 13.2 Space Complexity

| Structure | Space | Explanation |
|-----------|-------|-------------|
| Frequency array | O(1) = O(256) | Fixed 256 integers |
| MinHeap | O(k) | k nodes at peak |
| Huffman Tree | O(k) | 2k-1 nodes total (k leaves + k-1 internal) |
| Splay Tree | O(k) | k nodes, one per unique character |
| Encoded string | O(n) | Worst case = n bits ≈ n/8 bytes |
| Step history | O(k) | k-1 merge steps recorded |
| **Total** | **O(n + k)** | Dominated by encoded output |

### 13.3 Splay Tree Advantage (Why It's Better Than map Here)

In English text, character frequencies follow **Zipf's Law** — the top 10 characters account for ~70% of all characters. After the first few hundred characters are encoded:

- Characters like `'e'`, `'t'`, `'a'` are splayed to near the root
- Their lookup becomes nearly O(1) in practice
- A balanced BST (`std::map`) always takes O(log k) regardless of frequency
- The Splay Tree exploits access locality — exactly the use case it was designed for

---

## 14. Week-by-Week Build Plan

### Week 1 — Core Data Structures (No GUI)
**Goal:** All C++ logic working, tested via terminal

| Day | Task |
|-----|------|
| Day 1 | Create CMakeLists.txt, project structure, HuffNode.h |
| Day 2 | Implement MinHeap — insert, extractMin, heapifyUp, heapifyDown |
| Day 3 | Write gtest unit tests for MinHeap |
| Day 4 | Implement HuffmanTree — buildTree, generateCodes |
| Day 5 | Implement SplayTree — insert, search, splay, rotateLeft, rotateRight |
| Day 6 | Write gtest tests for SplayTree |
| Day 7 | Integration test: frequency table → MinHeap → HuffmanTree → SplayTree → codes |

**Milestone:** Console prints Huffman codes for a sample string correctly.

---

### Week 2 — File I/O + Encode/Decode
**Goal:** Compress and decompress a real file from the terminal

| Day | Task |
|-----|------|
| Day 1 | Implement FileHandler — readTextFile, buildFreqTable |
| Day 2 | Implement binary file writer — pack bits into bytes, write .huff format |
| Day 3 | Implement binary file reader — parse .huff header, rebuild freq table |
| Day 4 | Implement decode — traverse tree using bit by bit from compressed stream |
| Day 5 | Verify: `original.txt → compressed.huff → decompressed.txt` → byte match |
| Day 6 | Test with multiple file sizes: 1KB, 100KB, 1MB |
| Day 7 | Edge cases: empty file, single character file, all same characters |

**Milestone:** Terminal command compresses and decompresses any text file correctly.

---

### Week 3 — Qt GUI Setup + File Panel + Stats Panel
**Goal:** Working GUI with file upload and compression stats

| Day | Task |
|-----|------|
| Day 1 | Install Qt6, create Qt project, link CMakeLists.txt |
| Day 2 | Build MainWindow skeleton — layout, panels as placeholders |
| Day 3 | Build FilePanel — upload button, QFileDialog, file info labels |
| Day 4 | Wire CompressionController — call core engine from GUI, show progress bar |
| Day 5 | Build StatsPanel — show original size, compressed size, ratio |
| Day 6 | Build CodeTableWidget — QTableWidget showing char, freq, code, bits |
| Day 7 | Run end-to-end: upload file → compress → see stats in GUI |

**Milestone:** User can upload a file, compress it, and see results in the GUI.

---

### Week 4 — Tree Visualizer + Step Animation
**Goal:** Full tree visualization with step-by-step controls

| Day | Task |
|-----|------|
| Day 1 | Set up QGraphicsScene + QGraphicsView in TreeVisualizerWidget |
| Day 2 | Implement `drawNode()` — circles with character/frequency labels |
| Day 3 | Implement `drawEdge()` — lines between parent and child nodes |
| Day 4 | Implement tree layout algorithm — compute x,y positions for each node |
| Day 5 | Implement step-by-step: load MergeStep history, highlight current step |
| Day 6 | Build StepControlPanel — Prev/Next buttons, Auto Play with QTimer |
| Day 7 | Add hover tooltip: hover a node to see full info popup |

**Milestone:** User can step through every merge in the Huffman tree construction visually.

---

### Week 5 — Polish, Testing, Report
**Goal:** Finished project ready for submission

| Day | Task |
|-----|------|
| Day 1 | Apply dark mode color scheme throughout |
| Day 2 | Add pan and zoom to tree visualizer (QGraphicsView wheelEvent) |
| Day 3 | Add compression history log (QListWidget, saves last 10 compressions) |
| Day 4 | Final integration testing — multiple file types, edge cases |
| Day 5 | Write project report — cover page, abstract, DS explanation, complexity |
| Day 6 | Prepare demo — rehearse showing step-by-step to the examiner |
| Day 7 | Final code cleanup, push to GitHub, submit |

---

## 15. Testing Plan

### Unit Tests (Google Test)

**test_minheap.cpp:**
- Insert 5 nodes → extractMin should return smallest
- Insert already sorted → heap should still extract in correct order
- Extract from empty heap → should handle gracefully
- HeapifyDown correctness after multiple extractions

**test_huffmantree.cpp:**
- Single character input → tree has one node, code is "0"
- Two characters → tree has 3 nodes, shorter code for more frequent char
- Known input "aabbbcccc" → verify codes match expected values
- Encode then decode → decoded == original
- StepHistory length == (unique chars - 1)

**test_splaytree.cpp:**
- Insert 26 characters → search all 26 → all found
- Search same character 10 times → verify it moves to root (check root.key)
- Zig rotation correctness
- Zig-Zig rotation correctness
- Zig-Zag rotation correctness
- Search non-existent key → returns empty string

### Integration Tests

| Test | Input | Expected Output |
|------|-------|----------------|
| Compress small file | 100 byte text | .huff file smaller than 100 bytes |
| Round-trip test | any .txt file | decompressed == original byte-for-byte |
| High redundancy | "aaaaaaaaa" | ~90% compression ratio |
| Low redundancy | random chars | ~0% or slight expansion |
| Large file | 1MB text | completes in < 2 seconds |

---

## 16. Project Report Outline

```
Title Page
  - Project Name: HuffZip Pro
  - Subject: Advanced Data Structures
  - Team/Individual
  - Year, Department, College

Abstract (half page)
  - What the project does
  - What data structures it uses
  - What makes it unique

Chapter 1 — Introduction
  - Problem statement
  - Motivation
  - Objectives

Chapter 2 — Data Structures Used
  2.1 Huffman Tree (Unit 1)
  2.2 Min Heap / Priority Queue (Unit 2)
  2.3 Splay Tree (Unit 1)
  - For each: definition, operations, pseudocode, diagram

Chapter 3 — System Design
  - Architecture diagram
  - Module descriptions
  - File format specification (.huff)

Chapter 4 — Algorithm
  - Compression algorithm flowchart
  - Decompression algorithm flowchart
  - Why Splay Tree is better than map here

Chapter 5 — Implementation
  - Tech stack justification
  - Key code snippets (MinHeap, SplayTree, encode/decode)
  - GUI design decisions

Chapter 6 — Time and Space Complexity Analysis
  - Full complexity table
  - Splay Tree amortized analysis
  - Comparison with standard approach

Chapter 7 — Results and Testing
  - Test cases table
  - Compression ratio on different file types
  - Screenshots of GUI

Chapter 8 — Conclusion and Future Work

References
```

---

## 17. What Makes This Unique

| Feature | HuffZip Pro | Typical Student Project |
|---------|-------------|------------------------|
| Code lookup DS | Splay Tree (Unit 1) — self-adjusting | `std::map` or array |
| Priority Queue | Custom MinHeap (Unit 2) from scratch | `std::priority_queue` |
| Tree visualization | Live step-by-step with animations | None or static image |
| GUI framework | Qt6 with QGraphicsScene | No GUI or basic tkinter |
| Threading | `QtConcurrent` — no UI freeze during compression | Single thread, UI freezes |
| File format | Custom `.huff` binary format with header | Not implemented |
| Testing | Google Test unit tests for each DS | No tests |
| Build system | CMake 3.25+ | No build system or qmake |
| Step history | Every merge step recorded and replayable | Not implemented |
| Splay advantage | Leverages Zipf's law for real-world speedup | Not considered |

---

*This PRD is the complete specification for HuffZip Pro. Every section of this document maps to a deliverable. Read each module section before starting that module. Build in the order specified in the Week-by-Week plan. Do not skip the testing section — unit tests will save hours of debugging.*

---
**End of Document**
