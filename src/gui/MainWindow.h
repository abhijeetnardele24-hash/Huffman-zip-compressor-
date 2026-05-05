#pragma once

#include <atomic>
#include <memory>
#include <vector>

#include <QFutureWatcher>
#include <QMainWindow>
#include <QStringList>

#include "controller/CompressionController.h"

class CodeTableWidget;
class FilePanel;
class HistoryPanel;
class QLabel;
class QPushButton;
class RatioChartWidget;
class StatsPanel;
class StepControlPanel;
class TreeVisualizerWidget;
class EncodingVisualizerWidget;
class QAction;
class QMenu;
class QTableWidget;
class QTabWidget;
class QWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override;

private:
    using CompressionResultPtr = std::shared_ptr<CompressionResult>;
    using DecompressionResultPtr = std::shared_ptr<DecompressionResult>;
    struct FileTypeInsight {
        QString label;
        QString recommendation;
        bool likelyPreCompressed = false;
    };
    struct BenchmarkRow {
        QString fileName;
        QString fileType;
        QString mode;
        std::uint64_t staticBytes = 0;
        std::uint64_t deltaHuffmanBytes = 0;
        std::int64_t deltaBytes = 0;
        double selectedRatioPercent = 0.0;
    };
    struct BatchOperationResult {
        int total = 0;
        int succeeded = 0;
        int failed = 0;
        bool cancelled = false;
        std::vector<CompressionResultPtr> compressionResults;
        std::vector<DecompressionResultPtr> decompressionResults;
    };
    using BatchOperationResultPtr = std::shared_ptr<BatchOperationResult>;

    void buildUi();
    void applyTheme(bool darkMode);
    void connectSignals();

    void chooseInputFile();
    void startCompression();
    void startDecompression();
    void startBatchCompression();
    void startBatchDecompression();
    void saveCompressedAs();
    void saveOutputAs();
    void cancelActiveJob();
    void rerunLastCompression();
    void showHelpSection();
    void exportBenchmarksCsv();
    void onCompressionFinished();
    void onDecompressionFinished();
    void onBatchFinished();
    void updateStep(int step);
    void setBusy(bool busy, const QString& statusText);
    QString defaultHuffPath() const;
    QString defaultOutputPath(const QString& sourcePath, const QString& preferredExtension = QString()) const;
    QString uniqueOutputPath(const QString& directoryPath,
                             const QString& baseName,
                             const QString& extensionWithoutDot) const;
    static QString outputFilterForExtension(const QString& extension);
    static bool isHuffArchivePath(const QString& path);
    void loadInputFile(const QString& filePath);
    void handleDroppedFiles(const QStringList& filePaths);
    void startCompressionJob(const QString& inputPath,
                             const QString& outputPath,
                             CompressionController::CompressionMode mode);
    void startDecompressionJob(const QString& inputPath,
                               const QString& outputPath,
                               const QString& originalPathForVerification);
    void startBatchCompressionJob(const QStringList& inputPaths,
                                  const QString& outputDirectory,
                                  CompressionController::CompressionMode mode);
    void startBatchDecompressionJob(const QStringList& inputPaths,
                                    const QString& outputDirectory);
    void refreshModeComparison(const CompressionStats& stats);
    void refreshBenchmarkSummary();
    void addRecentFile(const QString& filePath);
    void refreshRecentFilesMenu();
    void openRecentFile(const QString& filePath);
    void loadCompressionResult(const CompressionResultPtr& result);
    void updateFileInfoFromResult(const CompressionResultPtr& result);
    void addHistoryEntry(const CompressionResultPtr& result, const FileTypeInsight& insight);
    void updateFileInsight(const QString& filePath);
    static FileTypeInsight detectFileTypeInsight(const QString& filePath);
    static int countUniqueSymbols(const std::array<int, 256>& frequencies);

    QString currentInputPath_;
    QString currentCompressedPath_;
    QString currentOutputPath_;
    QString selectedCompressedOriginalExtension_;
    FileTypeInsight currentInputInsight_;
    std::vector<BenchmarkRow> benchmarkRows_;
    bool darkMode_ = true;
    std::shared_ptr<std::atomic_bool> cancelToken_ = std::make_shared<std::atomic_bool>(false);
    QString lastCompressionInputPath_;
    CompressionController::CompressionMode lastCompressionMode_ = CompressionController::CompressionMode::Auto;
    QStringList recentFiles_;

    CompressionController controller_;
    CompressionResultPtr compressionResult_;
    DecompressionResultPtr decompressionResult_;
    BatchOperationResultPtr batchResult_;
    QFutureWatcher<CompressionResultPtr> compressionWatcher_;
    QFutureWatcher<DecompressionResultPtr> decompressionWatcher_;
    QFutureWatcher<BatchOperationResultPtr> batchWatcher_;

    FilePanel* filePanel_ = nullptr;
    TreeVisualizerWidget* treeVisualizer_ = nullptr;
    EncodingVisualizerWidget* encodingVisualizer_ = nullptr;
    StatsPanel* statsPanel_ = nullptr;
    CodeTableWidget* codeTableWidget_ = nullptr;
    RatioChartWidget* ratioChartWidget_ = nullptr;
    HistoryPanel* historyPanel_ = nullptr;
    StepControlPanel* stepControlPanel_ = nullptr;
    QLabel* statusBanner_ = nullptr;
    QPushButton* themeToggleButton_ = nullptr;
    QAction* toggleThemeAction_ = nullptr;
    QAction* rerunLastAction_ = nullptr;
    QAction* openHelpAction_ = nullptr;
    QMenu* recentFilesMenu_ = nullptr;
    QTabWidget* mainTabs_ = nullptr;
    QWidget* helpTab_ = nullptr;
    QTableWidget* modeComparisonTable_ = nullptr;
    QTableWidget* benchmarkSummaryTable_ = nullptr;
};
