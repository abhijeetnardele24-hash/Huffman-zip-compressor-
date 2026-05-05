#include "gui/StatsPanel.h"

#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QFrame* createCardFrame() {
    auto* frame = new QFrame();
    frame->setProperty("card", true);
    return frame;
}

QLabel* createRoleLabel(const QString& text, const QString& role) {
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    label->setProperty("role", role);
    return label;
}

QLabel* createMetricValue() {
    auto* label = new QLabel("--");
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setProperty("role", "metricValue");
    return label;
}

}  // namespace

StatsPanel::StatsPanel(QWidget* parent) : QWidget(parent) {
    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* card = createCardFrame();
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(16, 16, 16, 16);
    cardLayout->setSpacing(14);

    cardLayout->addWidget(createRoleLabel(tr("Compression Stats"), "sectionTitle"));

    originalBytesValue_ = createMetricValue();
    compressedBytesValue_ = createMetricValue();
    staticBytesValue_ = createMetricValue();
    deltaBytesValue_ = createMetricValue();
    selectedAlgorithmValue_ = createMetricValue();
    trieCheckValue_ = createMetricValue();
    ratioValue_ = createMetricValue();
    bitsSavedValue_ = createMetricValue();
    entropyValue_ = createMetricValue();
    uniqueSymbolsValue_ = createMetricValue();
    avgBitsPerCharValue_ = createMetricValue();
    codingEfficiencyValue_ = createMetricValue();
    statusValue_ = createMetricValue();
    fileTypeValue_ = createMetricValue();
    recommendationValue_ = createMetricValue();
    recommendationValue_->setWordWrap(true);

    auto* grid = new QGridLayout();
    grid->setHorizontalSpacing(18);
    grid->setVerticalSpacing(10);
    grid->addWidget(createRoleLabel(tr("Original"), "metricTitle"), 0, 0);
    grid->addWidget(originalBytesValue_, 0, 1);
    grid->addWidget(createRoleLabel(tr("Selected Output"), "metricTitle"), 0, 2);
    grid->addWidget(compressedBytesValue_, 0, 3);
    grid->addWidget(createRoleLabel(tr("Static Huffman"), "metricTitle"), 1, 0);
    grid->addWidget(staticBytesValue_, 1, 1);
    grid->addWidget(createRoleLabel(tr("Delta Huffman"), "metricTitle"), 1, 2);
    grid->addWidget(deltaBytesValue_, 1, 3);
    grid->addWidget(createRoleLabel(tr("Selected Mode"), "metricTitle"), 2, 0);
    grid->addWidget(selectedAlgorithmValue_, 2, 1);
    grid->addWidget(createRoleLabel(tr("Trie Prefix Check"), "metricTitle"), 2, 2);
    grid->addWidget(trieCheckValue_, 2, 3);
    grid->addWidget(createRoleLabel(tr("Compression Ratio"), "metricTitle"), 3, 0);
    grid->addWidget(ratioValue_, 3, 1);
    grid->addWidget(createRoleLabel(tr("Bits Saved"), "metricTitle"), 3, 2);
    grid->addWidget(bitsSavedValue_, 3, 3);
    grid->addWidget(createRoleLabel(tr("Entropy"), "metricTitle"), 4, 0);
    grid->addWidget(entropyValue_, 4, 1);
    grid->addWidget(createRoleLabel(tr("Unique Symbols"), "metricTitle"), 4, 2);
    grid->addWidget(uniqueSymbolsValue_, 4, 3);
    grid->addWidget(createRoleLabel(tr("Avg Bits/Char"), "metricTitle"), 5, 0);
    grid->addWidget(avgBitsPerCharValue_, 5, 1);
    grid->addWidget(createRoleLabel(tr("Coding Efficiency"), "metricTitle"), 5, 2);
    grid->addWidget(codingEfficiencyValue_, 5, 3);
    grid->addWidget(createRoleLabel(tr("Status"), "metricTitle"), 6, 0);
    grid->addWidget(statusValue_, 6, 1);
    grid->addWidget(createRoleLabel(tr("File Type"), "metricTitle"), 6, 2);
    grid->addWidget(fileTypeValue_, 6, 3);
    grid->addWidget(createRoleLabel(tr("Recommendation"), "metricTitle"), 7, 0);
    grid->addWidget(recommendationValue_, 7, 1, 1, 3);
    grid->setColumnStretch(1, 1);
    grid->setColumnStretch(3, 1);

    progressBar_ = new QProgressBar();
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
    progressBar_->setTextVisible(true);
    progressBar_->setFormat("%p%");

    cardLayout->addLayout(grid);
    cardLayout->addWidget(progressBar_);

    rootLayout->addWidget(card);
    clear();
}

void StatsPanel::setCompressionStats(const CompressionStats& stats) {
    originalBytesValue_->setText(tr("%1 bytes").arg(stats.originalBytes));
    compressedBytesValue_->setText(tr("%1 bytes").arg(stats.compressedBytes));
    staticBytesValue_->setText(tr("%1 bytes").arg(stats.staticHuffmanBytes));
    deltaBytesValue_->setText(tr("%1 bytes").arg(stats.deltaHuffmanBytes));
    selectedAlgorithmValue_->setText(QString::fromStdString(compressionAlgorithmLabel(stats.selectedAlgorithm)));
    trieCheckValue_->setText(stats.codeTriePrefixValid ? tr("Pass") : tr("Fail"));
    ratioValue_->setText(tr("%1%").arg(QString::number(stats.compressionRatioPercent, 'f', 2)));
    bitsSavedValue_->setText(QString::number(stats.bitsSaved));
    entropyValue_->setText(QString::number(stats.entropyBitsPerCharacter, 'f', 3) + tr(" bits/char"));
    uniqueSymbolsValue_->setText(QString::number(stats.uniqueSymbols));
    const double avgBitsPerChar = stats.characterCount > 0
                                      ? static_cast<double>(stats.encodedBits) / static_cast<double>(stats.characterCount)
                                      : 0.0;
    avgBitsPerCharValue_->setText(QString::number(avgBitsPerChar, 'f', 3));
    const double codingEfficiency = stats.entropyBitsPerCharacter > 0.0
                                        ? (stats.entropyBitsPerCharacter / std::max(0.0001, avgBitsPerChar)) * 100.0
                                        : 0.0;
    codingEfficiencyValue_->setText(tr("%1%").arg(QString::number(codingEfficiency, 'f', 1)));
    const bool noGain = stats.originalBytes > 0 && stats.compressedBytes >= stats.originalBytes;
    statusValue_->setText(noGain ? tr("Compression complete (no gain)") : tr("Compression complete"));
    progressBar_->setRange(0, 100);
    progressBar_->setValue(100);
}

void StatsPanel::setDecompressionStats(const DecompressionResult& result) {
    originalBytesValue_->setText("--");
    compressedBytesValue_->setText(tr("%1 bytes").arg(result.outputBytes));
    staticBytesValue_->setText("--");
    deltaBytesValue_->setText("--");
    selectedAlgorithmValue_->setText("--");
    trieCheckValue_->setText("--");
    ratioValue_->setText("--");
    bitsSavedValue_->setText("--");
    entropyValue_->setText("--");
    uniqueSymbolsValue_->setText("--");
    avgBitsPerCharValue_->setText("--");
    codingEfficiencyValue_->setText("--");
    QString statusText = result.roundTripVerified ? tr("Decompression complete, verified") : tr("Decompression complete");
    if (result.integrityChecked) {
        statusText += result.integrityVerified ? tr(" (CRC pass)") : tr(" (CRC fail)");
    }
    statusValue_->setText(statusText);
    progressBar_->setRange(0, 100);
    progressBar_->setValue(100);
}

void StatsPanel::setFileInsight(const QString& fileType, const QString& recommendation) {
    fileTypeValue_->setText(fileType.isEmpty() ? tr("--") : fileType);
    recommendationValue_->setText(recommendation.isEmpty() ? tr("--") : recommendation);
}

void StatsPanel::setBusy(bool busy, const QString& label) {
    if (busy) {
        statusValue_->setText(label);
        progressBar_->setRange(0, 0);
    } else {
        progressBar_->setRange(0, 100);
    }
}

void StatsPanel::setProgress(int percent, const QString& label) {
    progressBar_->setRange(0, 100);
    progressBar_->setValue(percent);
    statusValue_->setText(label);
}

void StatsPanel::clear() {
    originalBytesValue_->setText("--");
    compressedBytesValue_->setText("--");
    staticBytesValue_->setText("--");
    deltaBytesValue_->setText("--");
    selectedAlgorithmValue_->setText("--");
    trieCheckValue_->setText("--");
    ratioValue_->setText("--");
    bitsSavedValue_->setText("--");
    entropyValue_->setText("--");
    uniqueSymbolsValue_->setText("--");
    avgBitsPerCharValue_->setText("--");
    codingEfficiencyValue_->setText("--");
    statusValue_->setText(tr("Idle"));
    fileTypeValue_->setText("--");
    recommendationValue_->setText(tr("Select a file to get compression guidance."));
    progressBar_->setRange(0, 100);
    progressBar_->setValue(0);
}
