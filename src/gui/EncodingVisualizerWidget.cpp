#include "gui/EncodingVisualizerWidget.h"

#include <QComboBox>
#include <QFont>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsRectItem>
#include <QGraphicsTextItem>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QFrame>
#include <QSizePolicy>
#include <QSlider>
#include <QTimer>
#include <QVBoxLayout>
#include <QtGlobal>

#include <algorithm>
#include <cstddef>
#include <cmath>
#include <map>

#include "controller/CompressionController.h"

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
    label->setProperty("role", "metricValue");
    return label;
}

}  // namespace

EncodingVisualizerWidget::EncodingVisualizerWidget(QWidget* parent) : QWidget(parent) {
    setupUI();
}

void EncodingVisualizerWidget::setupUI() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(10, 10, 10, 10);

    auto* titleLabel = createRoleLabel(tr("Encoding Playback Studio"), "sectionTitle");
    mainLayout->addWidget(titleLabel);

    auto* kpiLayout = new QHBoxLayout();
    kpiLayout->setSpacing(10);
    auto createKpiCard = [](const QString& title, QLabel** valueLabel) {
        auto* card = createCardFrame();
        card->setMinimumHeight(72);
        card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        auto* cardLayout = new QVBoxLayout(card);
        cardLayout->setContentsMargins(10, 8, 10, 8);
        cardLayout->setSpacing(4);

        auto* titleLabel = createRoleLabel(title, "metricTitle");
        auto* value = createMetricValue();

        cardLayout->addWidget(titleLabel);
        cardLayout->addWidget(value);
        *valueLabel = value;
        return card;
    };

    kpiLayout->addWidget(createKpiCard("ORIGINAL (ASCII)", &originalBitsValueLabel_));
    kpiLayout->addWidget(createKpiCard("HUFFMAN ENCODED", &encodedBitsValueLabel_));
    kpiLayout->addWidget(createKpiCard("SAVINGS SO FAR", &savingsValueLabel_));
    mainLayout->addLayout(kpiLayout);

    auto* controlsLayout = new QHBoxLayout();
    firstButton_ = new QPushButton("|<");
    prevButton_ = new QPushButton("<");
    playPauseButton_ = new QPushButton("Play");
    nextButton_ = new QPushButton(">");
    lastButton_ = new QPushButton(">|");
    resetButton_ = new QPushButton("Reset");

    firstButton_->setFixedWidth(44);
    prevButton_->setFixedWidth(44);
    playPauseButton_->setFixedWidth(72);
    playPauseButton_->setProperty("variant", "primary");
    nextButton_->setFixedWidth(44);
    lastButton_->setFixedWidth(44);
    resetButton_->setFixedWidth(72);

    controlsLayout->addWidget(firstButton_);
    controlsLayout->addWidget(prevButton_);
    controlsLayout->addWidget(playPauseButton_);
    controlsLayout->addWidget(nextButton_);
    controlsLayout->addWidget(lastButton_);
    controlsLayout->addWidget(resetButton_);
    controlsLayout->addSpacing(10);

    auto* speedLabel = createRoleLabel(tr("Speed"), "metricTitle");
    speedCombo_ = new QComboBox(this);
    speedCombo_->setMinimumWidth(92);
    speedCombo_->addItem("0.5x", 0.5);
    speedCombo_->addItem("1x", 1.0);
    speedCombo_->addItem("1.5x", 1.5);
    speedCombo_->addItem("2x", 2.0);
    speedCombo_->addItem("3x", 3.0);
    speedCombo_->addItem("4x", 4.0);
    speedCombo_->setCurrentIndex(1);

    controlsLayout->addWidget(speedLabel);
    controlsLayout->addWidget(speedCombo_);
    controlsLayout->addStretch();
    mainLayout->addLayout(controlsLayout);

    timelineSlider_ = new QSlider(Qt::Horizontal);
    timelineSlider_->setRange(0, 0);
    timelineSlider_->setValue(0);
    timelineSlider_->setFixedHeight(22);
    mainLayout->addWidget(timelineSlider_);

    scene_ = new QGraphicsScene(this);
    view_ = new QGraphicsView(scene_, this);
    view_->setMinimumHeight(300);
    view_->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    mainLayout->addWidget(view_);

    auto* charCodeLayout = new QHBoxLayout();
    auto* charLabel = createRoleLabel(tr("Current Symbol:"), "metricTitle");
    characterLabel_ = createMetricValue();

    charCodeLayout->addWidget(charLabel);
    charCodeLayout->addWidget(characterLabel_);
    charCodeLayout->addSpacing(20);

    auto* codeDisplayLabel = createRoleLabel(tr("Code:"), "metricTitle");
    codeLabel_ = createMetricValue();
    QFont codeFont = codeLabel_->font();
    codeFont.setPointSize(11);
    codeFont.setFamily("Courier New");
    codeLabel_->setFont(codeFont);

    charCodeLayout->addWidget(codeDisplayLabel);
    charCodeLayout->addWidget(codeLabel_);
    mainLayout->addLayout(charCodeLayout);

    auto* bitsLayout = new QHBoxLayout();
    auto* bitsLabelWidget = createRoleLabel(tr("Original: 8 bits -> Compressed:"), "detailTitle");
    bitsLabel_ = createMetricValue();
    bitsLayout->addWidget(bitsLabelWidget);
    bitsLayout->addWidget(bitsLabel_);
    bitsLayout->addStretch();
    mainLayout->addLayout(bitsLayout);

    auto* progressTopLayout = new QHBoxLayout();
    progressLabel_ = createRoleLabel(tr("Step: 0/0"), "detailValue");
    phaseLabel_ = createRoleLabel(tr("Phase: idle"), "detailValue");
    phaseLabel_->setWordWrap(true);
    progressTopLayout->addWidget(progressLabel_);
    progressTopLayout->addStretch();
    progressTopLayout->addWidget(phaseLabel_);
    mainLayout->addLayout(progressTopLayout);

    progressBar_ = new QProgressBar();
    progressBar_->setMinimumHeight(18);
    mainLayout->addWidget(progressBar_);

    compressionStatsLabel_ = createRoleLabel(tr("Compression detail: waiting for code table..."), "detailValue");
    compressionStatsLabel_->setWordWrap(true);
    compressionStatsLabel_->setMinimumHeight(44);
    mainLayout->addWidget(compressionStatsLabel_);

    autoPlayTimer_ = new QTimer(this);

    connect(autoPlayTimer_, &QTimer::timeout, this, &EncodingVisualizerWidget::onAutoPlayTimeout);
    connect(playPauseButton_, &QPushButton::clicked, this, &EncodingVisualizerWidget::onPlayPauseClicked);
    connect(resetButton_, &QPushButton::clicked, this, &EncodingVisualizerWidget::reset);
    connect(firstButton_, &QPushButton::clicked, this, [this]() { showEncodingStep(0); });
    connect(prevButton_, &QPushButton::clicked, this, [this]() { showEncodingStep(currentStep_ - 1); });
    connect(nextButton_, &QPushButton::clicked, this, [this]() { showEncodingStep(currentStep_ + 1); });
    connect(lastButton_, &QPushButton::clicked, this, [this]() { showEncodingStep(static_cast<int>(steps_.size()) - 1); });
    connect(timelineSlider_, &QSlider::sliderMoved, this, [this](int value) { showEncodingStep(value); });
    connect(speedCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &EncodingVisualizerWidget::onSpeedChanged);

    mainLayout->setStretch(4, 1);
}

void EncodingVisualizerWidget::startEncoding(const std::string& originalText,
                                             const QMap<unsigned char, QString>& huffmanCodes) {
    createEncodingSteps(originalText, huffmanCodes);
    currentStep_ = 0;
    progressBar_->setMaximum(static_cast<int>(steps_.size()));
    timelineSlider_->setRange(0, std::max(0, static_cast<int>(steps_.size()) - 1));
    timelineSlider_->setValue(0);
    updateCompressionStats();
    updateStep();
}

void EncodingVisualizerWidget::startEncodingFromCodeTable(const std::vector<CodeTableEntry>& codeTable) {
    steps_.clear();
    totalOriginalBits_ = 0;
    totalCompressedBits_ = 0;

    for (const CodeTableEntry& entry : codeTable) {
        EncodingStep step;
        step.character = entry.character;
        step.code = QString::fromStdString(entry.code);
        step.display = entry.character >= 32 && entry.character <= 126
                           ? QString(QChar(entry.character))
                           : QString("0x%1").arg(entry.character, 2, 16, QChar('0'));
        step.originalBits = 8 * entry.frequency;
        step.compressedBits = static_cast<int>(entry.code.length()) * entry.frequency;

        steps_.push_back(step);
        totalOriginalBits_ += step.originalBits;
        totalCompressedBits_ += step.compressedBits;
    }

    currentStep_ = 0;
    progressBar_->setMaximum(static_cast<int>(steps_.size()));
    timelineSlider_->setRange(0, std::max(0, static_cast<int>(steps_.size()) - 1));
    timelineSlider_->setValue(0);
    updateCompressionStats();
    updateStep();
}

void EncodingVisualizerWidget::createEncodingSteps(const std::string& originalText,
                                                   const QMap<unsigned char, QString>& codes) {
    steps_.clear();
    totalOriginalBits_ = 0;
    totalCompressedBits_ = 0;

    std::map<unsigned char, int> charFrequency;
    for (unsigned char ch : originalText) {
        charFrequency[ch]++;
    }

    for (const auto& [ch, _] : charFrequency) {
        QString code = codes.value(ch, "");
        int compressedBits = static_cast<int>(code.length()) * charFrequency[ch];
        int originalBits = 8 * charFrequency[ch];

        EncodingStep step;
        step.character = ch;
        step.code = code;
        step.display = ch >= 32 && ch <= 126 ? QString(QChar(ch)) : QString("0x%1").arg(ch, 2, 16, QChar('0'));
        step.originalBits = originalBits;
        step.compressedBits = compressedBits;

        steps_.push_back(step);
        totalOriginalBits_ += originalBits;
        totalCompressedBits_ += compressedBits;
    }
}

void EncodingVisualizerWidget::showEncodingStep(int stepIndex) {
    if (steps_.empty()) {
        return;
    }

    stepIndex = qBound(0, stepIndex, static_cast<int>(steps_.size()) - 1);
    currentStep_ = stepIndex;
    updateStep();
}

void EncodingVisualizerWidget::updateStep() {
    if (steps_.empty()) {
        characterLabel_->setText("-");
        codeLabel_->setText("-");
        bitsLabel_->setText("- bits");
        progressLabel_->setText("Step: 0/0");
        phaseLabel_->setText("Phase: idle");
        progressBar_->setValue(0);
        timelineSlider_->setValue(0);
        originalBitsValueLabel_->setText("--");
        encodedBitsValueLabel_->setText("--");
        savingsValueLabel_->setText("--");
        scene_->clear();
        return;
    }

    const EncodingStep& step = steps_[static_cast<std::size_t>(currentStep_)];
    const int cumulativeCompressedBits = cumulativeCompressedBitsAtCurrentStep();
    const int cumulativeOriginalBits = (currentStep_ + 1) * 8;

    characterLabel_->setText(step.display);
    codeLabel_->setText(step.code.isEmpty() ? "(no code)" : step.code);

    const double ratio = step.originalBits > 0 ? (100.0 * step.compressedBits) / step.originalBits : 0.0;
    bitsLabel_->setText(QString("%1 bits (%2% of 8-bit baseline)").arg(step.compressedBits).arg(ratio, 0, 'f', 1));

    progressLabel_->setText(QString("Character %1 of %2").arg(currentStep_ + 1).arg(steps_.size()));
    phaseLabel_->setText(QString("Phase 5 - Encoding | '%1' -> %2").arg(step.display).arg(step.code.isEmpty() ? QString("(no code)") : step.code));
    progressBar_->setValue(currentStep_ + 1);

    timelineSlider_->blockSignals(true);
    timelineSlider_->setValue(currentStep_);
    timelineSlider_->blockSignals(false);

    updateKpiCards(step, cumulativeCompressedBits);

    const double overallRatio = totalOriginalBits_ > 0 ? (100.0 * totalCompressedBits_) / totalOriginalBits_ : 0.0;
    compressionStatsLabel_->setText(
        QString("Current stream: %1 bits -> %2 bits | Full result: %3 bits -> %4 bits (%5%)")
            .arg(cumulativeOriginalBits)
            .arg(cumulativeCompressedBits)
            .arg(totalOriginalBits_)
            .arg(totalCompressedBits_)
            .arg(overallRatio, 0, 'f', 1));

    drawCharacterPath(step.character);

    firstButton_->setEnabled(currentStep_ > 0);
    prevButton_->setEnabled(currentStep_ > 0);
    nextButton_->setEnabled(currentStep_ + 1 < static_cast<int>(steps_.size()));
    lastButton_->setEnabled(currentStep_ + 1 < static_cast<int>(steps_.size()));
    playPauseButton_->setEnabled(!steps_.empty());

    emit encodingStepChanged(currentStep_, static_cast<int>(steps_.size()));
}

void EncodingVisualizerWidget::drawCharacterPath(unsigned char character) {
    scene_->clear();

    if (steps_.empty()) {
        return;
    }

    const EncodingStep& step = steps_[static_cast<std::size_t>(currentStep_)];

    auto* charBox = scene_->addRect(20, 20, 100, 80);
    charBox->setBrush(QBrush(QColor("#2FB39C")));
    charBox->setPen(QPen(QColor("#F3F8FC"), 2));

    auto* charText = scene_->addText(step.display);
    charText->setFont(QFont("Arial", 24, QFont::Bold));
    charText->setDefaultTextColor(QColor("#0F151D"));
    charText->setPos(45, 35);

    scene_->addLine(140, 60, 200, 60, QPen(QColor("#F2A541"), 3));
    scene_->addLine(200, 60, 190, 50, QPen(QColor("#F2A541"), 3));
    scene_->addLine(200, 60, 190, 70, QPen(QColor("#F2A541"), 3));

    auto* codeBox = scene_->addRect(220, 20, 220, 80);
    codeBox->setBrush(QBrush(QColor("#3E7AC7")));
    codeBox->setPen(QPen(QColor("#F3F8FC"), 2));

    auto* codeText = scene_->addText(step.code.isEmpty() ? "(no code)" : step.code);
    codeText->setFont(QFont("Courier New", 16, QFont::Bold));
    codeText->setDefaultTextColor(QColor("#F3F8FC"));
    codeText->setPos(235, 40);

    auto* infoBox = scene_->addRect(20, 130, 420, 64);
    infoBox->setBrush(QBrush(QColor("#1C2A37")));
    infoBox->setPen(QPen(QColor("#3F5871"), 2));

    const int savedBits = std::max(0, 8 - static_cast<int>(step.code.length()));
    QString infoText = QString("Original: 8 bits | Compressed: %1 bit(s) | Saved: %2 bit(s)").arg(step.code.length()).arg(savedBits);

    auto* info = scene_->addText(infoText);
    info->setFont(QFont("Arial", 11));
    info->setDefaultTextColor(QColor("#94A0AF"));
    info->setPos(30, 148);

    Q_UNUSED(character);
    scene_->setSceneRect(0, 0, 470, 220);
}

void EncodingVisualizerWidget::onPlayPauseClicked() {
    if (steps_.empty()) {
        return;
    }

    isPlaying_ = !isPlaying_;
    playPauseButton_->setText(isPlaying_ ? "Pause" : "Play");

    if (isPlaying_) {
        const int interval = static_cast<int>(750.0 / animationSpeed_);
        autoPlayTimer_->start(interval);
    } else {
        autoPlayTimer_->stop();
    }
}

void EncodingVisualizerWidget::onAutoPlayTimeout() {
    if (currentStep_ < static_cast<int>(steps_.size()) - 1) {
        showEncodingStep(currentStep_ + 1);
    } else {
        onPlayPauseClicked();
        emit encodingFinished();
    }
}

void EncodingVisualizerWidget::onSpeedChanged(int value) {
    animationSpeed_ = speedCombo_->itemData(value).toDouble();
    if (animationSpeed_ < 0.1) {
        animationSpeed_ = 1.0;
    }

    if (isPlaying_) {
        autoPlayTimer_->setInterval(static_cast<int>(750.0 / animationSpeed_));
    }
}

void EncodingVisualizerWidget::reset() {
    currentStep_ = 0;
    isPlaying_ = false;
    playPauseButton_->setText("Play");
    autoPlayTimer_->stop();

    if (steps_.empty()) {
        progressBar_->setValue(0);
        progressLabel_->setText("Step: 0/0");
        phaseLabel_->setText("Phase: idle");
        timelineSlider_->setValue(0);
        return;
    }

    showEncodingStep(0);
}

void EncodingVisualizerWidget::setAnimationSpeed(double speed) {
    animationSpeed_ = speed > 0.1 ? speed : 0.1;

    int indexToSet = 1;
    double minDistance = 999.0;
    for (int i = 0; i < speedCombo_->count(); ++i) {
        const double candidate = speedCombo_->itemData(i).toDouble();
        const double distance = std::abs(candidate - animationSpeed_);
        if (distance < minDistance) {
            minDistance = distance;
            indexToSet = i;
        }
    }

    speedCombo_->blockSignals(true);
    speedCombo_->setCurrentIndex(indexToSet);
    speedCombo_->blockSignals(false);

    if (isPlaying_) {
        autoPlayTimer_->setInterval(static_cast<int>(750.0 / animationSpeed_));
    }
}

int EncodingVisualizerWidget::cumulativeCompressedBitsAtCurrentStep() const {
    int total = 0;
    for (int i = 0; i <= currentStep_ && i < static_cast<int>(steps_.size()); ++i) {
        total += steps_[static_cast<std::size_t>(i)].compressedBits;
    }
    return total;
}

void EncodingVisualizerWidget::updateKpiCards(const EncodingVisualizerWidget::EncodingStep& step, int cumulativeCompressedBits) {
    const int cumulativeOriginalBits = (currentStep_ + 1) * 8;
    const int savedBits = std::max(0, cumulativeOriginalBits - cumulativeCompressedBits);
    const double savingsPercent = cumulativeOriginalBits > 0
                                      ? (100.0 * static_cast<double>(savedBits) / static_cast<double>(cumulativeOriginalBits))
                                      : 0.0;

    originalBitsValueLabel_->setText(QString("%1 bits").arg(cumulativeOriginalBits));
    encodedBitsValueLabel_->setText(QString("%1 bits").arg(cumulativeCompressedBits));
    savingsValueLabel_->setText(QString("%1%").arg(QString::number(savingsPercent, 'f', 1)));

    characterLabel_->setToolTip(QString("Symbol frequency: %1").arg(step.originalBits / 8));
}

void EncodingVisualizerWidget::updateCompressionStats() {
    const double overallRatio = totalOriginalBits_ > 0 ? (100.0 * totalCompressedBits_) / totalOriginalBits_ : 0.0;
    compressionStatsLabel_->setText(
        QString("Overall encoding result: %1 bits -> %2 bits (%3%)")
            .arg(totalOriginalBits_)
            .arg(totalCompressedBits_)
            .arg(overallRatio, 0, 'f', 1));
}
