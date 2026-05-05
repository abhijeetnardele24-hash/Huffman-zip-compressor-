#include "gui/MainWindow.h"

#include <algorithm>
#include <array>
#include <exception>
#include <stdexcept>
#include <utility>

#include <QAbstractItemView>
#include <QAction>
#include <QBrush>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFrame>
#include <QFuture>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QMap>
#include <QMetaObject>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QTextBrowser>
#include <QTextStream>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>

#include "gui/CodeTableWidget.h"
#include "gui/EncodingVisualizerWidget.h"
#include "gui/FilePanel.h"
#include "gui/HistoryPanel.h"
#include "gui/RatioChartWidget.h"
#include "gui/StatsPanel.h"
#include "gui/StepControlPanel.h"
#include "gui/TreeVisualizerWidget.h"

namespace {

QFrame* createCardFrame(const QString& objectName = QString()) {
    auto* frame = new QFrame();
    frame->setProperty("card", true);
    if (!objectName.isEmpty()) {
        frame->setObjectName(objectName);
    }
    return frame;
}

QLabel* createRoleLabel(const QString& text, const QString& role) {
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    label->setProperty("role", role);
    return label;
}

QString loadStylesheetFromResource(const QString& resourcePath) {
    QFile styleFile(resourcePath);
    if (!styleFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(styleFile.readAll());
}

QString algorithmLabel(CompressionAlgorithm algorithm) {
    return QString::fromStdString(compressionAlgorithmLabel(algorithm));
}

QTableWidgetItem* makeCell(const QString& text, Qt::Alignment alignment = Qt::AlignLeft | Qt::AlignVCenter) {
    auto* item = new QTableWidgetItem(text);
    item->setTextAlignment(alignment);
    return item;
}

bool isCancellationError(const QString& message) {
    return message.contains("canceled", Qt::CaseInsensitive) ||
           message.contains("cancelled", Qt::CaseInsensitive);
}

QScrollArea* createScrollableTab(QWidget* content) {
    auto* scroll = new QScrollArea();
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setWidget(content);
    return scroll;
}

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    buildUi();
    connectSignals();
    applyTheme(true);
    refreshRecentFilesMenu();
    refreshBenchmarkSummary();
    refreshModeComparison(CompressionStats{});
    filePanel_->setRerunAvailable(false);
    resize(1340, 900);
    setWindowTitle(tr("HuffZip Pro"));
    statusBar()->showMessage(tr("Ready"));
}

MainWindow::~MainWindow() {
    if (compressionWatcher_.isRunning()) {
        compressionWatcher_.waitForFinished();
    }
    if (decompressionWatcher_.isRunning()) {
        decompressionWatcher_.waitForFinished();
    }
    if (batchWatcher_.isRunning()) {
        batchWatcher_.waitForFinished();
    }
}

void MainWindow::buildUi() {
    auto* central = new QWidget(this);
    central->setObjectName("AppShell");
    auto* outerLayout = new QVBoxLayout(central);
    outerLayout->setContentsMargins(10, 8, 10, 10);
    outerLayout->setSpacing(8);

    auto* headerCard = createCardFrame("HeaderCard");
    auto* headerLayout = new QHBoxLayout(headerCard);
    headerLayout->setContentsMargins(14, 10, 14, 10);
    headerLayout->setSpacing(12);

    auto* titleLayout = new QVBoxLayout();
    titleLayout->setSpacing(3);
    titleLayout->addWidget(createRoleLabel(tr("HuffZip Studio"), "heroTitle"));
    titleLayout->addWidget(createRoleLabel(tr("Native Huffman compression dashboard"), "heroSubtitle"));
    statusBanner_ = createRoleLabel(
        tr("Choose, drag-drop, or batch-process files for compression/decompression."),
        "statusBanner");
    statusBanner_->setObjectName("StatusBanner");
    statusBanner_->setMinimumHeight(30);
    statusBanner_->setMaximumHeight(42);
    titleLayout->addWidget(statusBanner_);

    headerLayout->addLayout(titleLayout, 1);

    themeToggleButton_ = new QPushButton(tr("Light Mode"), headerCard);
    themeToggleButton_->setObjectName("ThemeToggleButton");
    themeToggleButton_->setProperty("variant", "ghost");
    themeToggleButton_->setCursor(Qt::PointingHandCursor);
    themeToggleButton_->setMinimumHeight(30);
    headerLayout->addWidget(themeToggleButton_, 0, Qt::AlignTop | Qt::AlignRight);

    auto* horizontalSplitter = new QSplitter(Qt::Horizontal, this);
    horizontalSplitter->setChildrenCollapsible(false);

    auto* rightPane = new QWidget(horizontalSplitter);
    auto* rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(14);

    mainTabs_ = new QTabWidget(rightPane);
    mainTabs_->setDocumentMode(true);
    mainTabs_->tabBar()->setExpanding(false);

    filePanel_ = new FilePanel(horizontalSplitter);
    treeVisualizer_ = new TreeVisualizerWidget(rightPane);
    encodingVisualizer_ = new EncodingVisualizerWidget(rightPane);
    statsPanel_ = new StatsPanel(rightPane);
    codeTableWidget_ = new CodeTableWidget(rightPane);
    ratioChartWidget_ = new RatioChartWidget(rightPane);
    historyPanel_ = new HistoryPanel(rightPane);
    stepControlPanel_ = new StepControlPanel(rightPane);

    auto* statsTab = new QWidget();
    auto* statsTabLayout = new QVBoxLayout(statsTab);
    statsTabLayout->setContentsMargins(16, 16, 16, 16);
    statsTabLayout->addWidget(statsPanel_);
    mainTabs_->addTab(createScrollableTab(statsTab), tr("Dashboard Overview"));

    auto* visualTab = new QWidget();
    auto* visualTabLayout = new QVBoxLayout(visualTab);
    visualTabLayout->setContentsMargins(16, 16, 16, 16);
    visualTabLayout->addWidget(treeVisualizer_, 1);
    visualTabLayout->addWidget(stepControlPanel_);
    mainTabs_->addTab(createScrollableTab(visualTab), tr("Tree Visualizer"));

    auto* encodingTab = new QWidget();
    auto* encodingTabLayout = new QVBoxLayout(encodingTab);
    encodingTabLayout->setContentsMargins(0, 0, 0, 0);
    encodingTabLayout->addWidget(encodingVisualizer_);
    mainTabs_->addTab(createScrollableTab(encodingTab), tr("Encoding Animation"));

    auto* modeTab = new QWidget();
    auto* modeTabLayout = new QVBoxLayout(modeTab);
    modeTabLayout->setContentsMargins(16, 16, 16, 16);
    modeComparisonTable_ = new QTableWidget(0, 5, modeTab);
    modeComparisonTable_->setHorizontalHeaderLabels(
        {tr("Mode"), tr("Output Bytes"), tr("Ratio %"), tr("Delta Bytes"), tr("Selected")});
    modeComparisonTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    modeComparisonTable_->verticalHeader()->setVisible(false);
    modeComparisonTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    modeComparisonTable_->setSelectionMode(QAbstractItemView::NoSelection);
    modeComparisonTable_->setAlternatingRowColors(true);
    modeComparisonTable_->setShowGrid(false);
    modeTabLayout->addWidget(modeComparisonTable_);
    mainTabs_->addTab(createScrollableTab(modeTab), tr("Mode Comparison"));

    auto* benchmarkSummaryTab = new QWidget();
    auto* benchmarkSummaryLayout = new QVBoxLayout(benchmarkSummaryTab);
    benchmarkSummaryLayout->setContentsMargins(16, 16, 16, 16);
    benchmarkSummaryTable_ = new QTableWidget(0, 5, benchmarkSummaryTab);
    benchmarkSummaryTable_->setHorizontalHeaderLabels(
        {tr("File Type"), tr("Samples"), tr("Avg Ratio %"), tr("Avg Delta Bytes"), tr("Most Selected Mode")});
    benchmarkSummaryTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    benchmarkSummaryTable_->verticalHeader()->setVisible(false);
    benchmarkSummaryTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    benchmarkSummaryTable_->setSelectionMode(QAbstractItemView::NoSelection);
    benchmarkSummaryTable_->setAlternatingRowColors(true);
    benchmarkSummaryTable_->setShowGrid(false);
    benchmarkSummaryLayout->addWidget(benchmarkSummaryTable_);
    mainTabs_->addTab(createScrollableTab(benchmarkSummaryTab), tr("Benchmark Summary"));

    mainTabs_->addTab(codeTableWidget_, tr("Code Table"));
    mainTabs_->addTab(ratioChartWidget_, tr("Chart"));
    mainTabs_->addTab(historyPanel_, tr("Benchmarks"));

    helpTab_ = new QWidget();
    auto* helpTabLayout = new QVBoxLayout(helpTab_);
    helpTabLayout->setContentsMargins(16, 16, 16, 16);
    auto* helpBrowser = new QTextBrowser(helpTab_);
    helpBrowser->setOpenExternalLinks(false);
    helpBrowser->setReadOnly(true);
    helpBrowser->setHtml(
        "<h2>HuffZip Studio Help</h2>"
        "<p><b>What this project does:</b> Lossless file compression using DSA concepts (Huffman + Splay, Delta+Huffman).</p>"
        "<p>Use <b>Choose Any File</b> or drag-and-drop files. Compress creates a <code>.huff</code> archive. "
        "Decompress restores the original bytes exactly.</p>"
        "<h3>Compression modes</h3>"
        "<ul>"
        "<li><b>Auto:</b> Picks the stronger result between Static Huffman + Splay and Delta + Huffman.</li>"
        "<li><b>Static Huffman + Splay:</b> Classic static Huffman coding with lookup acceleration.</li>"
        "<li><b>Delta + Huffman (Media-friendly):</b> Delta transforms correlated bytes, then Huffman encodes.</li>"
        "</ul>"
        "<h3>How to use quickly</h3>"
        "<ol>"
        "<li>Choose or drop a file.</li>"
        "<li>Select mode (or keep Auto).</li>"
        "<li>Click <b>Compress</b> and choose output path.</li>"
        "<li>Review <b>Mode Comparison</b>, <b>Chart</b>, and <b>Benchmark Summary</b>.</li>"
        "<li>Use <b>Open .huff</b> to decompress and restore the file.</li>"
        "</ol>"
        "<h3>Panels and actions</h3>"
        "<ul>"
        "<li><b>Tree Visualizer:</b> Huffman tree build steps.</li>"
        "<li><b>Code Table:</b> Symbol frequencies and bit codes.</li>"
        "<li><b>Chart:</b> Byte-size comparison view.</li>"
        "<li><b>Benchmarks:</b> Recent run history.</li>"
        "<li><b>Batch Compress / Batch Decompress:</b> Process multiple files.</li>"
        "<li><b>Cancel Active Job:</b> Stop current async operation.</li>"
        "<li><b>Re-run Last:</b> Repeat previous compression setup.</li>"
        "<li><b>Recent Files:</b> Reopen from File menu.</li>"
        "<li><b>Export Benchmarks CSV:</b> Save benchmark data.</li>"
        "</ul>"
        "<p><b>Important:</b> Already-compressed media (mp4/mp3/jpg/zip) may show low gain or expansion. "
        "Use Delta mode for correlated binary sources (e.g., PCM-like/raw streams) for better impact.</p>");
    helpTabLayout->addWidget(helpBrowser);
    mainTabs_->addTab(createScrollableTab(helpTab_), tr("Help"));

    rightLayout->addWidget(mainTabs_, 1);

    horizontalSplitter->addWidget(filePanel_);
    horizontalSplitter->addWidget(rightPane);
    horizontalSplitter->setStretchFactor(1, 1);
    horizontalSplitter->setSizes({430, 1120});

    outerLayout->addWidget(headerCard);
    outerLayout->addWidget(horizontalSplitter, 1);
    setCentralWidget(central);

    auto* fileMenu = menuBar()->addMenu(tr("&File"));
    QAction* exportBenchmarksAction = fileMenu->addAction(tr("Export Benchmarks CSV"));
    connect(exportBenchmarksAction, &QAction::triggered, this, &MainWindow::exportBenchmarksCsv);

    rerunLastAction_ = fileMenu->addAction(tr("Re-run Last Compression"));
    rerunLastAction_->setEnabled(false);
    connect(rerunLastAction_, &QAction::triggered, this, &MainWindow::rerunLastCompression);

    recentFilesMenu_ = fileMenu->addMenu(tr("Recent Files"));

    auto* viewMenu = menuBar()->addMenu(tr("&View"));
    toggleThemeAction_ = viewMenu->addAction(tr("Switch to Light Theme"));
    toggleThemeAction_->setShortcut(QKeySequence(tr("Ctrl+T")));
    const auto toggleTheme = [this]() {
        darkMode_ = !darkMode_;
        applyTheme(darkMode_);
    };
    connect(toggleThemeAction_, &QAction::triggered, this, toggleTheme);
    connect(themeToggleButton_, &QPushButton::clicked, this, toggleTheme);

    auto* helpMenu = menuBar()->addMenu(tr("&Help"));
    openHelpAction_ = helpMenu->addAction(tr("How to Use"));
    openHelpAction_->setShortcut(QKeySequence(tr("F1")));
    connect(openHelpAction_, &QAction::triggered, this, &MainWindow::showHelpSection);
}

void MainWindow::applyTheme(bool darkMode) {
    const QString themeResource = darkMode ? QStringLiteral(":/styles/dark.qss")
                                           : QStringLiteral(":/styles/light.qss");
    setStyleSheet(loadStylesheetFromResource(themeResource));

    if (themeToggleButton_ != nullptr) {
        themeToggleButton_->setText(darkMode ? tr("Light Mode") : tr("Dark Mode"));
    }
    if (toggleThemeAction_ != nullptr) {
        toggleThemeAction_->setText(darkMode ? tr("Switch to Light Theme")
                                             : tr("Switch to Dark Theme"));
    }

    ratioChartWidget_->setDarkMode(darkMode);
    treeVisualizer_->setDarkMode(darkMode);
}

void MainWindow::connectSignals() {
    connect(filePanel_, &FilePanel::uploadRequested, this, &MainWindow::chooseInputFile);
    connect(filePanel_, &FilePanel::compressRequested, this, &MainWindow::startCompression);
    connect(filePanel_, &FilePanel::decompressRequested, this, &MainWindow::startDecompression);
    connect(filePanel_, &FilePanel::batchCompressRequested, this, &MainWindow::startBatchCompression);
    connect(filePanel_, &FilePanel::batchDecompressRequested, this, &MainWindow::startBatchDecompression);
    connect(filePanel_, &FilePanel::saveCompressedRequested, this, &MainWindow::saveCompressedAs);
    connect(filePanel_, &FilePanel::saveOutputRequested, this, &MainWindow::saveOutputAs);
    connect(filePanel_, &FilePanel::cancelRequested, this, &MainWindow::cancelActiveJob);
    connect(filePanel_, &FilePanel::rerunRequested, this, &MainWindow::rerunLastCompression);
    connect(filePanel_, &FilePanel::filesDropped, this, &MainWindow::handleDroppedFiles);

    connect(stepControlPanel_, &StepControlPanel::stepSelected, this, &MainWindow::updateStep);
    connect(stepControlPanel_, &StepControlPanel::playbackSpeedChanged, this, [this](double speedFactor) {
        treeVisualizer_->setAnimationSpeed(speedFactor);
        encodingVisualizer_->setAnimationSpeed(speedFactor);
    });
    connect(&compressionWatcher_, &QFutureWatcher<CompressionResultPtr>::finished, this, &MainWindow::onCompressionFinished);
    connect(&decompressionWatcher_, &QFutureWatcher<DecompressionResultPtr>::finished, this, &MainWindow::onDecompressionFinished);
    connect(&batchWatcher_, &QFutureWatcher<BatchOperationResultPtr>::finished, this, &MainWindow::onBatchFinished);
}

void MainWindow::chooseInputFile() {
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Select Input File"),
        QString(),
        tr("All Files (*.*);;Text Files (*.txt *.csv *.log *.md *.json *.xml);;Source Files (*.cpp *.h *.hpp *.c *.py *.java *.js *.ts);;Media and Archives (*.mp4 *.mkv *.avi *.mov *.zip *.7z *.rar *.pdf *.jpg *.jpeg *.png)"));

    if (filePath.isEmpty()) {
        return;
    }

    loadInputFile(filePath);
    addRecentFile(filePath);
}

void MainWindow::loadInputFile(const QString& filePath) {
    currentInputPath_ = filePath;
    currentCompressedPath_.clear();
    currentOutputPath_.clear();
    selectedCompressedOriginalExtension_.clear();
    compressionResult_.reset();
    decompressionResult_.reset();

    const QFileInfo fileInfo(filePath);
    filePanel_->setFileInfo(filePath, fileInfo.size(), fileInfo.size(), 0);
    updateFileInsight(filePath);
    filePanel_->clearResults();
    statsPanel_->clear();
    statsPanel_->setFileInsight(currentInputInsight_.label, currentInputInsight_.recommendation);
    codeTableWidget_->clearTable();
    ratioChartWidget_->clearChart();
    treeVisualizer_->clearTree();
    stepControlPanel_->reset();
    refreshModeComparison(CompressionStats{});
    statusBanner_->setText(
        tr("Selected %1 (%2). Drag-drop and batch mode are enabled.")
            .arg(fileInfo.fileName(), currentInputInsight_.label));
}

void MainWindow::startCompression() {
    if (currentInputPath_.isEmpty()) {
        chooseInputFile();
        if (currentInputPath_.isEmpty()) {
            return;
        }
    }

    const QString outputPath = QFileDialog::getSaveFileName(
        this,
        tr("Save Compressed File"),
        defaultHuffPath(),
        tr("HuffZip Files (*.huff)"));

    if (outputPath.isEmpty()) {
        return;
    }

    startCompressionJob(currentInputPath_, outputPath, filePanel_->selectedCompressionMode());
}

void MainWindow::startCompressionJob(const QString& inputPath,
                                     const QString& outputPath,
                                     CompressionController::CompressionMode mode) {
    setBusy(true, tr("Compressing file..."));
    compressionResult_.reset();
    codeTableWidget_->clearTable();
    ratioChartWidget_->clearChart();
    refreshModeComparison(CompressionStats{});

    cancelToken_ = std::make_shared<std::atomic_bool>(false);
    const std::shared_ptr<std::atomic_bool> token = cancelToken_;

    compressionWatcher_.setFuture(QtConcurrent::run([this,
                                                     token,
                                                     displayInput = inputPath,
                                                     input = inputPath.toStdString(),
                                                     output = outputPath.toStdString(),
                                                     mode]() {
        return std::make_shared<CompressionResult>(controller_.compressFile(
            input,
            output,
            mode,
            [this, token, displayInput](int percent, const std::string& stage, const std::array<int, 256>& frequencies) {
                if (token->load()) {
                    throw std::runtime_error("Operation canceled by user");
                }
                const QString stageText = QString::fromStdString(stage);
                QMetaObject::invokeMethod(this, [this, percent, stageText, frequencies, displayInput]() {
                    statsPanel_->setProgress(percent, stageText);
                    codeTableWidget_->setFrequencySnapshot(frequencies);
                    const QFileInfo info(displayInput);
                    filePanel_->setFileInfo(displayInput,
                                            info.size(),
                                            info.size(),
                                            countUniqueSymbols(frequencies));
                }, Qt::QueuedConnection);
            }));
    }));
}

void MainWindow::startDecompression() {
    const QString inputPath = QFileDialog::getOpenFileName(
        this,
        tr("Open .huff File"),
        currentCompressedPath_.isEmpty() ? QString() : currentCompressedPath_,
        tr("HuffZip Files (*.huff)"));

    if (inputPath.isEmpty()) {
        return;
    }

    QString preferredExtension;
    try {
        preferredExtension = QString::fromStdString(controller_.inferOriginalExtension(inputPath.toStdString()));
    } catch (const std::exception&) {
        preferredExtension.clear();
    }
    selectedCompressedOriginalExtension_ = preferredExtension;
    addRecentFile(inputPath);

    const QString outputFilter = outputFilterForExtension(preferredExtension);
    const QString outputPath = QFileDialog::getSaveFileName(
        this,
        tr("Save Decompressed Output"),
        defaultOutputPath(inputPath, preferredExtension),
        outputFilter);

    if (outputPath.isEmpty()) {
        return;
    }

    const QString originalPathForVerification =
        (!currentInputPath_.isEmpty() && QFileInfo(inputPath) == QFileInfo(currentCompressedPath_))
            ? currentInputPath_
            : QString();

    startDecompressionJob(inputPath, outputPath, originalPathForVerification);
}

void MainWindow::startDecompressionJob(const QString& inputPath,
                                       const QString& outputPath,
                                       const QString& originalPathForVerification) {
    setBusy(true, tr("Decompressing file..."));
    decompressionResult_.reset();

    cancelToken_ = std::make_shared<std::atomic_bool>(false);
    const std::shared_ptr<std::atomic_bool> token = cancelToken_;

    decompressionWatcher_.setFuture(QtConcurrent::run([this,
                                                       token,
                                                       input = inputPath.toStdString(),
                                                       output = outputPath.toStdString(),
                                                       original = originalPathForVerification.toStdString()]() {
        return std::make_shared<DecompressionResult>(controller_.decompressFile(
            input,
            output,
            original,
            [this, token](int percent, const std::string& stage) {
                if (token->load()) {
                    throw std::runtime_error("Operation canceled by user");
                }
                const QString stageText = QString::fromStdString(stage);
                QMetaObject::invokeMethod(this, [this, percent, stageText]() {
                    statsPanel_->setProgress(percent, stageText);
                }, Qt::QueuedConnection);
            }));
    }));
}

void MainWindow::startBatchCompression() {
    const QStringList inputPaths = QFileDialog::getOpenFileNames(
        this,
        tr("Select Files to Batch Compress"),
        QString(),
        tr("All Files (*.*)"));
    if (inputPaths.isEmpty()) {
        return;
    }

    const QString outputDirectory = QFileDialog::getExistingDirectory(
        this,
        tr("Choose Batch Output Folder"),
        QFileInfo(inputPaths.front()).absolutePath());
    if (outputDirectory.isEmpty()) {
        return;
    }

    startBatchCompressionJob(inputPaths, outputDirectory, filePanel_->selectedCompressionMode());
}

void MainWindow::startBatchCompressionJob(const QStringList& inputPaths,
                                          const QString& outputDirectory,
                                          CompressionController::CompressionMode mode) {
    setBusy(true, tr("Batch compressing..."));
    batchResult_.reset();
    cancelToken_ = std::make_shared<std::atomic_bool>(false);
    const std::shared_ptr<std::atomic_bool> token = cancelToken_;

    batchWatcher_.setFuture(QtConcurrent::run([this,
                                               token,
                                               inputPaths,
                                               outputDirectory,
                                               mode]() {
        auto result = std::make_shared<BatchOperationResult>();
        result->total = inputPaths.size();

        for (int index = 0; index < inputPaths.size(); ++index) {
            if (token->load()) {
                result->cancelled = true;
                break;
            }

            const QString inputPath = inputPaths[index];
            const QFileInfo info(inputPath);
            const QString outputPath = uniqueOutputPath(outputDirectory, info.completeBaseName(), QStringLiteral("huff"));

            try {
                CompressionResult compressed = controller_.compressFile(
                    inputPath.toStdString(),
                    outputPath.toStdString(),
                    mode,
                    [this, token, index, totalCount = static_cast<int>(inputPaths.size()), fileName = info.fileName()](int percent,
                                                                                                                          const std::string& stage,
                                                                                                                          const std::array<int, 256>&) {
                        if (token->load()) {
                            throw std::runtime_error("Operation canceled by user");
                        }
                        const int overall = std::max(0, std::min(100, ((index * 100) + percent) / std::max(1, totalCount)));
                        const QString text = tr("Batch compressing %1 (%2/%3): %4")
                                                 .arg(fileName)
                                                 .arg(index + 1)
                                                 .arg(totalCount)
                                                 .arg(QString::fromStdString(stage));
                        QMetaObject::invokeMethod(this, [this, overall, text]() {
                            statsPanel_->setProgress(overall, text);
                        }, Qt::QueuedConnection);
                    });

                result->compressionResults.push_back(std::make_shared<CompressionResult>(std::move(compressed)));
                ++result->succeeded;
            } catch (const std::exception& ex) {
                const QString message = QString::fromUtf8(ex.what());
                if (isCancellationError(message)) {
                    result->cancelled = true;
                    break;
                }
                ++result->failed;
            }
        }

        return result;
    }));
}

void MainWindow::startBatchDecompression() {
    const QStringList inputPaths = QFileDialog::getOpenFileNames(
        this,
        tr("Select .huff Files to Batch Decompress"),
        QString(),
        tr("HuffZip Files (*.huff)"));
    if (inputPaths.isEmpty()) {
        return;
    }

    const QString outputDirectory = QFileDialog::getExistingDirectory(
        this,
        tr("Choose Batch Output Folder"),
        QFileInfo(inputPaths.front()).absolutePath());
    if (outputDirectory.isEmpty()) {
        return;
    }

    startBatchDecompressionJob(inputPaths, outputDirectory);
}

void MainWindow::startBatchDecompressionJob(const QStringList& inputPaths,
                                            const QString& outputDirectory) {
    setBusy(true, tr("Batch decompressing..."));
    batchResult_.reset();
    cancelToken_ = std::make_shared<std::atomic_bool>(false);
    const std::shared_ptr<std::atomic_bool> token = cancelToken_;

    batchWatcher_.setFuture(QtConcurrent::run([this,
                                               token,
                                               inputPaths,
                                               outputDirectory]() {
        auto result = std::make_shared<BatchOperationResult>();
        result->total = inputPaths.size();

        for (int index = 0; index < inputPaths.size(); ++index) {
            if (token->load()) {
                result->cancelled = true;
                break;
            }

            const QString inputPath = inputPaths[index];
            QString preferredExtension;
            try {
                preferredExtension = QString::fromStdString(controller_.inferOriginalExtension(inputPath.toStdString()));
            } catch (const std::exception&) {
                preferredExtension = QStringLiteral("out");
            }
            if (preferredExtension.isEmpty()) {
                preferredExtension = QStringLiteral("out");
            }

            const QFileInfo info(inputPath);
            const QString outputPath = uniqueOutputPath(
                outputDirectory,
                info.completeBaseName() + QStringLiteral("_decoded"),
                preferredExtension);

            try {
                DecompressionResult decompressed = controller_.decompressFile(
                    inputPath.toStdString(),
                    outputPath.toStdString(),
                    "",
                    [this, token, index, totalCount = static_cast<int>(inputPaths.size()), fileName = info.fileName()](int percent,
                                                                                                                          const std::string& stage) {
                        if (token->load()) {
                            throw std::runtime_error("Operation canceled by user");
                        }
                        const int overall = std::max(0, std::min(100, ((index * 100) + percent) / std::max(1, totalCount)));
                        const QString text = tr("Batch decompressing %1 (%2/%3): %4")
                                                 .arg(fileName)
                                                 .arg(index + 1)
                                                 .arg(totalCount)
                                                 .arg(QString::fromStdString(stage));
                        QMetaObject::invokeMethod(this, [this, overall, text]() {
                            statsPanel_->setProgress(overall, text);
                        }, Qt::QueuedConnection);
                    });

                result->decompressionResults.push_back(std::make_shared<DecompressionResult>(std::move(decompressed)));
                ++result->succeeded;
            } catch (const std::exception& ex) {
                const QString message = QString::fromUtf8(ex.what());
                if (isCancellationError(message)) {
                    result->cancelled = true;
                    break;
                }
                ++result->failed;
            }
        }

        return result;
    }));
}

void MainWindow::handleDroppedFiles(const QStringList& filePaths) {
    if (filePaths.isEmpty()) {
        return;
    }

    if (filePaths.size() == 1) {
        const QString path = filePaths.front();
        if (isHuffArchivePath(path)) {
            addRecentFile(path);
            QString preferredExtension;
            try {
                preferredExtension = QString::fromStdString(controller_.inferOriginalExtension(path.toStdString()));
            } catch (const std::exception&) {
                preferredExtension.clear();
            }
            const QString outputPath = QFileDialog::getSaveFileName(
                this,
                tr("Save Decompressed Output"),
                defaultOutputPath(path, preferredExtension),
                outputFilterForExtension(preferredExtension));
            if (outputPath.isEmpty()) {
                return;
            }
            startDecompressionJob(path, outputPath, QString());
            statusBanner_->setText(tr("Dropped archive %1 for decompression.").arg(QFileInfo(path).fileName()));
            return;
        }

        loadInputFile(path);
        addRecentFile(path);
        return;
    }

    bool allHuff = true;
    for (const QString& path : filePaths) {
        if (!isHuffArchivePath(path)) {
            allHuff = false;
            break;
        }
    }

    const QString outputDirectory = QFileDialog::getExistingDirectory(
        this,
        tr("Choose Output Folder for Dropped Files"),
        QFileInfo(filePaths.front()).absolutePath());
    if (outputDirectory.isEmpty()) {
        return;
    }

    if (allHuff) {
        startBatchDecompressionJob(filePaths, outputDirectory);
        statusBanner_->setText(tr("Dropped %1 archives. Running batch decompression.")
                                   .arg(filePaths.size()));
    } else {
        startBatchCompressionJob(filePaths, outputDirectory, filePanel_->selectedCompressionMode());
        statusBanner_->setText(tr("Dropped %1 files. Running batch compression.")
                                   .arg(filePaths.size()));
    }
}

void MainWindow::saveCompressedAs() {
    if (currentCompressedPath_.isEmpty()) {
        return;
    }

    const QString destination = QFileDialog::getSaveFileName(this, tr("Copy .huff File"), currentCompressedPath_, tr("HuffZip Files (*.huff)"));
    if (destination.isEmpty()) {
        return;
    }
    if (QFileInfo(destination) == QFileInfo(currentCompressedPath_)) {
        statusBar()->showMessage(tr("Compressed file already saved at that location."), 3000);
        return;
    }

    QFile::remove(destination);
    if (!QFile::copy(currentCompressedPath_, destination)) {
        QMessageBox::warning(this, tr("Save Failed"), tr("Could not copy the compressed file."));
        return;
    }
    statusBar()->showMessage(tr("Saved compressed file to %1").arg(destination), 4000);
}

void MainWindow::saveOutputAs() {
    if (currentOutputPath_.isEmpty()) {
        return;
    }

    const QString destination = QFileDialog::getSaveFileName(this, tr("Copy Output File"), currentOutputPath_, tr("All Files (*.*)"));
    if (destination.isEmpty()) {
        return;
    }
    if (QFileInfo(destination) == QFileInfo(currentOutputPath_)) {
        statusBar()->showMessage(tr("Output file already saved at that location."), 3000);
        return;
    }

    QFile::remove(destination);
    if (!QFile::copy(currentOutputPath_, destination)) {
        QMessageBox::warning(this, tr("Save Failed"), tr("Could not copy the decompressed output."));
        return;
    }
    statusBar()->showMessage(tr("Saved output file to %1").arg(destination), 4000);
}

void MainWindow::cancelActiveJob() {
    if (cancelToken_) {
        cancelToken_->store(true);
    }
    statusBanner_->setText(tr("Cancellation requested..."));
    statusBar()->showMessage(tr("Cancellation requested"), 3000);
}

void MainWindow::rerunLastCompression() {
    if (lastCompressionInputPath_.isEmpty()) {
        QMessageBox::information(this, tr("No Previous Compression"), tr("Run one compression first, then use re-run."));
        return;
    }

    const QFileInfo inputInfo(lastCompressionInputPath_);
    const QString rerunName = inputInfo.completeBaseName() + QStringLiteral("_rerun_") +
                              QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    const QString outputPath = uniqueOutputPath(inputInfo.absolutePath(), rerunName, QStringLiteral("huff"));
    loadInputFile(lastCompressionInputPath_);
    startCompressionJob(lastCompressionInputPath_, outputPath, lastCompressionMode_);
}

void MainWindow::showHelpSection() {
    if (mainTabs_ == nullptr || helpTab_ == nullptr) {
        return;
    }

    mainTabs_->setCurrentWidget(helpTab_);
    statusBar()->showMessage(tr("Opened Help section"), 3000);
}

void MainWindow::exportBenchmarksCsv() {
    if (benchmarkRows_.empty()) {
        QMessageBox::information(this, tr("No Benchmarks"), tr("Run at least one compression to export benchmark data."));
        return;
    }

    const QString destination = QFileDialog::getSaveFileName(
        this,
        tr("Export Benchmarks CSV"),
        QStringLiteral("huffzip_benchmarks.csv"),
        tr("CSV Files (*.csv)"));
    if (destination.isEmpty()) {
        return;
    }

    QFile file(destination);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
        QMessageBox::warning(this, tr("Export Failed"), tr("Could not write benchmark CSV file."));
        return;
    }

    QTextStream stream(&file);
    stream << "file_name,file_type,selected_mode,static_bytes,delta_huffman_bytes,selected_ratio_percent,delta_bytes\n";
    for (const BenchmarkRow& row : benchmarkRows_) {
        QString escapedName = row.fileName;
        QString escapedType = row.fileType;
        QString escapedMode = row.mode;
        escapedName.replace('"', "\"\"");
        escapedType.replace('"', "\"\"");
        escapedMode.replace('"', "\"\"");

        stream << '"' << escapedName << '"' << ','
               << '"' << escapedType << '"' << ','
               << '"' << escapedMode << '"' << ','
               << row.staticBytes << ','
               << row.deltaHuffmanBytes << ','
               << QString::number(row.selectedRatioPercent, 'f', 2) << ','
               << row.deltaBytes << '\n';
    }
    file.close();

    statusBar()->showMessage(tr("Exported benchmarks to %1").arg(destination), 4000);
}

void MainWindow::onCompressionFinished() {
    setBusy(false, tr("Compression complete"));

    try {
        compressionResult_ = compressionWatcher_.result();
        if (!compressionResult_) {
            throw std::runtime_error("Compression returned no result");
        }

        loadCompressionResult(compressionResult_);
        currentCompressedPath_ = QString::fromStdString(compressionResult_->outputPath);
        filePanel_->setCompressedFilePath(currentCompressedPath_);
        addHistoryEntry(compressionResult_, currentInputInsight_);
        addRecentFile(QString::fromStdString(compressionResult_->inputPath));

        lastCompressionInputPath_ = QString::fromStdString(compressionResult_->inputPath);
        lastCompressionMode_ = filePanel_->selectedCompressionMode();
        filePanel_->setRerunAvailable(true);
        if (rerunLastAction_ != nullptr) {
            rerunLastAction_->setEnabled(true);
        }

        const bool noGain =
            compressionResult_->stats.originalBytes > 0 &&
            compressionResult_->stats.compressedBytes >= compressionResult_->stats.originalBytes;
        if (noGain) {
            statusBanner_->setText(
                currentInputInsight_.likelyPreCompressed
                    ? tr("Compression completed for %1, but no gain (file likely already compressed).")
                          .arg(QFileInfo(currentInputPath_).fileName())
                    : tr("Compression completed for %1, but no gain on this sample.")
                          .arg(QFileInfo(currentInputPath_).fileName()));
        } else {
            statusBanner_->setText(
                tr("Compression completed for %1 with %2.")
                    .arg(QFileInfo(currentInputPath_).fileName(),
                         algorithmLabel(compressionResult_->stats.selectedAlgorithm)));
        }
        statusBar()->showMessage(tr("Compression complete"), 4000);
    } catch (const std::exception& ex) {
        const QString message = QString::fromUtf8(ex.what());
        if (isCancellationError(message)) {
            statusBanner_->setText(tr("Compression canceled."));
            statusBar()->showMessage(tr("Compression canceled"), 3000);
            return;
        }
        QMessageBox::critical(this, tr("Compression Error"), message);
        statusBanner_->setText(tr("Compression failed."));
    }
}

void MainWindow::onDecompressionFinished() {
    setBusy(false, tr("Decompression complete"));

    try {
        decompressionResult_ = decompressionWatcher_.result();
        if (!decompressionResult_) {
            throw std::runtime_error("Decompression returned no result");
        }

        currentOutputPath_ = QString::fromStdString(decompressionResult_->outputPath);
        filePanel_->setDecompressedFilePath(currentOutputPath_);
        statsPanel_->setDecompressionStats(*decompressionResult_);
        const QString outputName = QFileInfo(currentOutputPath_).fileName();
        if (!decompressionResult_->originalExtension.empty()) {
            statusBanner_->setText(
                tr("Decompression completed for %1 (restored .%2 type).")
                    .arg(outputName, QString::fromStdString(decompressionResult_->originalExtension)));
        } else {
            statusBanner_->setText(tr("Decompression completed for %1").arg(outputName));
        }
        statusBar()->showMessage(tr("Decompression complete"), 4000);
    } catch (const std::exception& ex) {
        const QString message = QString::fromUtf8(ex.what());
        if (isCancellationError(message)) {
            statusBanner_->setText(tr("Decompression canceled."));
            statusBar()->showMessage(tr("Decompression canceled"), 3000);
            return;
        }
        QMessageBox::critical(this, tr("Decompression Error"), message);
        statusBanner_->setText(tr("Decompression failed."));
    }
}

void MainWindow::onBatchFinished() {
    setBusy(false, tr("Batch operation complete"));

    try {
        batchResult_ = batchWatcher_.result();
        if (!batchResult_) {
            throw std::runtime_error("Batch operation returned no result");
        }

        if (!batchResult_->compressionResults.empty()) {
            for (const CompressionResultPtr& resultPtr : batchResult_->compressionResults) {
                const FileTypeInsight insight = detectFileTypeInsight(QString::fromStdString(resultPtr->inputPath));
                addHistoryEntry(resultPtr, insight);
                addRecentFile(QString::fromStdString(resultPtr->inputPath));
            }

            compressionResult_ = batchResult_->compressionResults.back();
            currentInputPath_ = QString::fromStdString(compressionResult_->inputPath);
            currentCompressedPath_ = QString::fromStdString(compressionResult_->outputPath);
            currentInputInsight_ = detectFileTypeInsight(currentInputPath_);
            filePanel_->setCompressedFilePath(currentCompressedPath_);
            loadCompressionResult(compressionResult_);
            lastCompressionInputPath_ = currentInputPath_;
            lastCompressionMode_ = filePanel_->selectedCompressionMode();
            filePanel_->setRerunAvailable(true);
            if (rerunLastAction_ != nullptr) {
                rerunLastAction_->setEnabled(true);
            }
        }

        if (!batchResult_->decompressionResults.empty()) {
            decompressionResult_ = batchResult_->decompressionResults.back();
            currentOutputPath_ = QString::fromStdString(decompressionResult_->outputPath);
            filePanel_->setDecompressedFilePath(currentOutputPath_);
            statsPanel_->setDecompressionStats(*decompressionResult_);
        }

        QString summary = tr("Batch complete: %1 succeeded, %2 failed.")
                              .arg(batchResult_->succeeded)
                              .arg(batchResult_->failed);
        if (batchResult_->cancelled) {
            summary += tr(" Canceled before processing all files.");
        }
        statusBanner_->setText(summary);
        statusBar()->showMessage(summary, 5000);
    } catch (const std::exception& ex) {
        const QString message = QString::fromUtf8(ex.what());
        QMessageBox::critical(this, tr("Batch Operation Error"), message);
        statusBanner_->setText(tr("Batch operation failed."));
    }
}

void MainWindow::updateStep(int step) {
    if (!compressionResult_) {
        return;
    }

    stepControlPanel_->setCurrentStep(step);
    treeVisualizer_->showStep(step);
}

void MainWindow::setBusy(bool busy, const QString& statusText) {
    filePanel_->setBusy(busy);
    statsPanel_->setBusy(busy, statusText);
    if (rerunLastAction_ != nullptr) {
        rerunLastAction_->setEnabled(!busy && !lastCompressionInputPath_.isEmpty());
    }
    if (busy) {
        statusBar()->showMessage(statusText);
    }
}

QString MainWindow::defaultHuffPath() const {
    if (currentInputPath_.isEmpty()) {
        return QString();
    }

    QFileInfo info(currentInputPath_);
    return info.absolutePath() + "/" + info.completeBaseName() + ".huff";
}

QString MainWindow::defaultOutputPath(const QString& sourcePath, const QString& preferredExtension) const {
    QFileInfo info(sourcePath);
    QString extension = preferredExtension.trimmed();
    if (extension.isEmpty()) {
        extension = QStringLiteral("out");
    } else if (extension.startsWith('.')) {
        extension.remove(0, 1);
    }

    return info.absolutePath() + "/" + info.completeBaseName() + "_decoded." + extension;
}

QString MainWindow::uniqueOutputPath(const QString& directoryPath,
                                     const QString& baseName,
                                     const QString& extensionWithoutDot) const {
    QString normalizedExtension = extensionWithoutDot.trimmed();
    if (normalizedExtension.startsWith('.')) {
        normalizedExtension.remove(0, 1);
    }

    const QString suffix = normalizedExtension.isEmpty() ? QString() : QStringLiteral(".") + normalizedExtension;
    QString candidate = directoryPath + "/" + baseName + suffix;
    int serial = 1;
    while (QFileInfo::exists(candidate)) {
        candidate = directoryPath + "/" + baseName + "_" + QString::number(serial++) + suffix;
    }
    return candidate;
}

QString MainWindow::outputFilterForExtension(const QString& extension) {
    QString normalized = extension.trimmed();
    if (normalized.startsWith('.')) {
        normalized.remove(0, 1);
    }

    if (normalized.isEmpty()) {
        return tr("All Files (*.*)");
    }

    return tr("Original Type (*.%1);;All Files (*.*)").arg(normalized.toLower());
}

bool MainWindow::isHuffArchivePath(const QString& path) {
    return QFileInfo(path).suffix().compare(QStringLiteral("huff"), Qt::CaseInsensitive) == 0;
}

void MainWindow::loadCompressionResult(const CompressionResultPtr& result) {
    if (!result) {
        return;
    }

    updateFileInfoFromResult(result);
    statsPanel_->setCompressionStats(result->stats);
    refreshModeComparison(result->stats);
    const bool noGain = result->stats.originalBytes > 0 && result->stats.compressedBytes >= result->stats.originalBytes;
    QString recommendation = currentInputInsight_.recommendation;
    if (noGain) {
        recommendation = currentInputInsight_.likelyPreCompressed
                             ? tr("No gain detected. This format is often already compressed - keep original unless .huff is required.")
                             : tr("No gain detected for this file. Keep original unless you need a .huff archive.");
    } else if (result->stats.compressionRatioPercent > 0.0) {
        recommendation = tr("Good compression gain detected. This file type suits Huffman well.");
    }
    if (!result->stats.codeTriePrefixValid) {
        recommendation += tr(" Warning: trie prefix check failed.");
    }
    statsPanel_->setFileInsight(currentInputInsight_.label, recommendation);
    codeTableWidget_->setEntries(result->codeTable);
    ratioChartWidget_->setCompressionStats(result->stats);
    treeVisualizer_->loadTree(result->tree);
    encodingVisualizer_->startEncodingFromCodeTable(result->codeTable);
    stepControlPanel_->setTotalSteps(static_cast<int>(result->tree.getSteps().size()));
    stepControlPanel_->setCurrentStep(0);
    treeVisualizer_->showStep(0);
}

void MainWindow::refreshModeComparison(const CompressionStats& stats) {
    if (modeComparisonTable_ == nullptr) {
        return;
    }

    modeComparisonTable_->setRowCount(3);
    struct RowData {
        const char* modeName;
        std::uint64_t bytes;
        bool isSelected;
    };
    const std::array<RowData, 3> rows{{
        {"Selected Output", stats.compressedBytes, true},
        {"Static Huffman", stats.staticHuffmanBytes, stats.selectedAlgorithm == CompressionAlgorithm::StaticHuffman},
        {"Delta Huffman", stats.deltaHuffmanBytes, stats.selectedAlgorithm == CompressionAlgorithm::DeltaHuffman}
    }};

    for (int row = 0; row < static_cast<int>(rows.size()); ++row) {
        const RowData& rowData = rows[static_cast<std::size_t>(row)];
        const double ratio = stats.originalBytes > 0
                                 ? (1.0 - (static_cast<double>(rowData.bytes) /
                                           static_cast<double>(stats.originalBytes))) * 100.0
                                 : 0.0;
        const qint64 delta = static_cast<qint64>(rowData.bytes) - static_cast<qint64>(stats.originalBytes);
        const bool isSelected = rowData.isSelected && stats.originalBytes > 0;

        modeComparisonTable_->setItem(row, 0, makeCell(tr(rowData.modeName)));
        modeComparisonTable_->setItem(row, 1, makeCell(QString::number(rowData.bytes), Qt::AlignRight | Qt::AlignVCenter));
        modeComparisonTable_->setItem(row, 2, makeCell(QString::number(ratio, 'f', 2), Qt::AlignRight | Qt::AlignVCenter));
        modeComparisonTable_->setItem(row, 3, makeCell(QString::number(delta), Qt::AlignRight | Qt::AlignVCenter));
        modeComparisonTable_->setItem(row, 4, makeCell(isSelected ? tr("Yes") : tr(""), Qt::AlignCenter));

        if (isSelected) {
            for (int col = 0; col < modeComparisonTable_->columnCount(); ++col) {
                if (auto* item = modeComparisonTable_->item(row, col)) {
                    item->setBackground(QBrush(QColor("#2D704C")));
                }
            }
        }
    }
}

void MainWindow::addHistoryEntry(const CompressionResultPtr& result, const FileTypeInsight& insight) {
    if (!result) {
        return;
    }

    const qint64 byteDelta = static_cast<qint64>(result->stats.compressedBytes) -
                             static_cast<qint64>(result->stats.originalBytes);
    const QString outcome = byteDelta < 0
                                ? tr("Saved %1 bytes").arg(-byteDelta)
                                : tr("No gain (+%1 bytes)").arg(byteDelta);

    const QString entry = tr("%1 [%2] | Mode %3 | Static %4 | Delta %5 | %6")
        .arg(QFileInfo(QString::fromStdString(result->inputPath)).fileName())
        .arg(insight.label)
        .arg(algorithmLabel(result->stats.selectedAlgorithm))
        .arg(result->stats.staticHuffmanBytes)
        .arg(result->stats.deltaHuffmanBytes)
        .arg(outcome);
    historyPanel_->addEntry(entry);

    benchmarkRows_.insert(benchmarkRows_.begin(), BenchmarkRow{
        QFileInfo(QString::fromStdString(result->inputPath)).fileName(),
        insight.label,
        algorithmLabel(result->stats.selectedAlgorithm),
        result->stats.staticHuffmanBytes,
        result->stats.deltaHuffmanBytes,
        byteDelta,
        result->stats.compressionRatioPercent
    });
    if (benchmarkRows_.size() > 20) {
        benchmarkRows_.resize(20);
    }
    refreshBenchmarkSummary();
}

void MainWindow::refreshBenchmarkSummary() {
    if (benchmarkSummaryTable_ == nullptr) {
        return;
    }

    struct Aggregate {
        int samples = 0;
        double ratioSum = 0.0;
        qint64 deltaSum = 0;
        QMap<QString, int> modeFrequency;
    };

    QMap<QString, Aggregate> aggregateByType;
    for (const BenchmarkRow& row : benchmarkRows_) {
        Aggregate& aggregate = aggregateByType[row.fileType];
        ++aggregate.samples;
        aggregate.ratioSum += row.selectedRatioPercent;
        aggregate.deltaSum += row.deltaBytes;
        aggregate.modeFrequency[row.mode] += 1;
    }

    benchmarkSummaryTable_->setRowCount(aggregateByType.size());
    int rowIndex = 0;
    for (auto it = aggregateByType.constBegin(); it != aggregateByType.constEnd(); ++it, ++rowIndex) {
        const Aggregate& aggregate = it.value();
        QString topMode = tr("N/A");
        int topCount = -1;
        for (auto modeIt = aggregate.modeFrequency.constBegin(); modeIt != aggregate.modeFrequency.constEnd(); ++modeIt) {
            if (modeIt.value() > topCount) {
                topCount = modeIt.value();
                topMode = modeIt.key();
            }
        }

        const double avgRatio = aggregate.samples > 0 ? (aggregate.ratioSum / static_cast<double>(aggregate.samples)) : 0.0;
        const double avgDelta = aggregate.samples > 0 ? static_cast<double>(aggregate.deltaSum) / static_cast<double>(aggregate.samples) : 0.0;

        benchmarkSummaryTable_->setItem(rowIndex, 0, makeCell(it.key()));
        benchmarkSummaryTable_->setItem(rowIndex, 1, makeCell(QString::number(aggregate.samples), Qt::AlignCenter));
        benchmarkSummaryTable_->setItem(rowIndex, 2, makeCell(QString::number(avgRatio, 'f', 2), Qt::AlignRight | Qt::AlignVCenter));
        benchmarkSummaryTable_->setItem(rowIndex, 3, makeCell(QString::number(avgDelta, 'f', 1), Qt::AlignRight | Qt::AlignVCenter));
        benchmarkSummaryTable_->setItem(rowIndex, 4, makeCell(topMode));
    }
}

void MainWindow::updateFileInfoFromResult(const CompressionResultPtr& result) {
    filePanel_->setFileInfo(QString::fromStdString(result->inputPath),
                            result->stats.originalBytes,
                            result->stats.characterCount,
                            countUniqueSymbols(result->frequencies));
}

int MainWindow::countUniqueSymbols(const std::array<int, 256>& frequencies) {
    int count = 0;
    for (int frequency : frequencies) {
        if (frequency > 0) {
            ++count;
        }
    }
    return count;
}

void MainWindow::updateFileInsight(const QString& filePath) {
    currentInputInsight_ = detectFileTypeInsight(filePath);
}

MainWindow::FileTypeInsight MainWindow::detectFileTypeInsight(const QString& filePath) {
    const QString extension = QFileInfo(filePath).suffix().toLower();

    const QStringList textAndSourceExtensions = {
        "txt", "csv", "log", "md", "json", "xml", "yaml", "yml", "ini",
        "c",   "cpp", "h",   "hpp", "py", "java", "js", "ts", "css", "html"
    };
    const QStringList mediaAndArchiveExtensions = {
        "zip", "rar", "7z",  "gz",  "bz2", "xz",  "zst", "jpg", "jpeg", "png",
        "gif", "webp", "mp3", "aac", "ogg", "wma", "mp4", "mkv", "avi", "mov",
        "webm", "pdf", "docx", "xlsx", "pptx", "apk", "jar", "iso", "huff"
    };

    FileTypeInsight insight;
    if (extension.isEmpty()) {
        insight.label = QObject::tr("Unknown/No extension");
        insight.recommendation = QObject::tr("Try compression and compare ratio. Text-like data usually compresses better.");
        insight.likelyPreCompressed = false;
        return insight;
    }

    if (textAndSourceExtensions.contains(extension)) {
        insight.label = QObject::tr("Text/Source (%1)").arg(extension.toUpper());
        insight.recommendation = QObject::tr("Good candidate for Huffman compression.");
        insight.likelyPreCompressed = false;
        return insight;
    }

    if (mediaAndArchiveExtensions.contains(extension)) {
        insight.label = QObject::tr("Compressed media/archive (%1)").arg(extension.toUpper());
        insight.recommendation = QObject::tr("Likely low gain: this format is already compressed.");
        insight.likelyPreCompressed = true;
        return insight;
    }

    insight.label = QObject::tr("General binary (%1)").arg(extension.toUpper());
    insight.recommendation = QObject::tr("Compression may vary. Check ratio and keep original when there is no gain.");
    insight.likelyPreCompressed = false;
    return insight;
}

void MainWindow::addRecentFile(const QString& filePath) {
    if (filePath.isEmpty()) {
        return;
    }

    QString normalized = QFileInfo(filePath).absoluteFilePath();
    recentFiles_.removeAll(normalized);
    recentFiles_.prepend(normalized);
    while (recentFiles_.size() > 10) {
        recentFiles_.removeLast();
    }
    refreshRecentFilesMenu();
}

void MainWindow::refreshRecentFilesMenu() {
    if (recentFilesMenu_ == nullptr) {
        return;
    }

    recentFilesMenu_->clear();
    if (recentFiles_.isEmpty()) {
        auto* emptyAction = recentFilesMenu_->addAction(tr("No recent files"));
        emptyAction->setEnabled(false);
        return;
    }

    for (const QString& path : recentFiles_) {
        const QFileInfo info(path);
        QAction* action = recentFilesMenu_->addAction(tr("%1").arg(info.fileName().isEmpty() ? path : info.fileName()));
        action->setToolTip(path);
        action->setStatusTip(path);
        connect(action, &QAction::triggered, this, [this, path]() {
            openRecentFile(path);
        });
    }
}

void MainWindow::openRecentFile(const QString& filePath) {
    if (filePath.isEmpty() || !QFileInfo::exists(filePath)) {
        QMessageBox::warning(this, tr("Missing File"), tr("The selected recent file no longer exists."));
        recentFiles_.removeAll(filePath);
        refreshRecentFilesMenu();
        return;
    }

    addRecentFile(filePath);
    if (!isHuffArchivePath(filePath)) {
        loadInputFile(filePath);
        return;
    }

    QString preferredExtension;
    try {
        preferredExtension = QString::fromStdString(controller_.inferOriginalExtension(filePath.toStdString()));
    } catch (const std::exception&) {
        preferredExtension.clear();
    }

    const QString outputPath = QFileDialog::getSaveFileName(
        this,
        tr("Save Decompressed Output"),
        defaultOutputPath(filePath, preferredExtension),
        outputFilterForExtension(preferredExtension));

    if (outputPath.isEmpty()) {
        return;
    }

    startDecompressionJob(filePath, outputPath, QString());
}
