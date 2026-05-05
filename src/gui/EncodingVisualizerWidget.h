#pragma once

#include <QWidget>
#include <QString>
#include <QMap>
#include <string>
#include <vector>

class QLabel;
class QProgressBar;
class QGraphicsScene;
class QGraphicsView;
class QPushButton;
class QSlider;
class QComboBox;
struct CodeTableEntry;

/**
 * EncodingVisualizerWidget displays the step-by-step encoding process.
 * Shows:
 * - Current character being encoded
 * - Its binary code
 * - Visual path through Huffman tree
 * - Progress through the file
 * - Compression statistics
 */
class EncodingVisualizerWidget : public QWidget {
    Q_OBJECT

public:
    explicit EncodingVisualizerWidget(QWidget* parent = nullptr);

    // Start visualization with given text and Huffman codes
    void startEncoding(const std::string& originalText, const QMap<unsigned char, QString>& huffmanCodes);

    // Start visualization with code table entries
    void startEncodingFromCodeTable(const std::vector<CodeTableEntry>& codeTable);

    // Show specific encoding step
    void showEncodingStep(int stepIndex);

    // Reset visualization
    void reset();

    // Set animation speed (0.5 = half speed, 2.0 = double speed)
    void setAnimationSpeed(double speed);

signals:
    void encodingStepChanged(int step, int totalSteps);
    void encodingFinished();

private slots:
    void onPlayPauseClicked();
    void onAutoPlayTimeout();
    void onSpeedChanged(int value);

private:
    struct EncodingStep {
        unsigned char character;
        QString code;
        QString display;
        int originalBits;
        int compressedBits;
    };

    void setupUI();
    void createEncodingSteps(const std::string& originalText, const QMap<unsigned char, QString>& codes);
    void updateStep();
    void drawCharacterPath(unsigned char character);
    void updateCompressionStats();
    void updateKpiCards(const EncodingStep& step, int cumulativeCompressedBits);
    int cumulativeCompressedBitsAtCurrentStep() const;

    std::vector<EncodingStep> steps_;
    int currentStep_ = 0;
    bool isPlaying_ = false;

    // UI Components
    QLabel* characterLabel_ = nullptr;
    QLabel* codeLabel_ = nullptr;
    QLabel* bitsLabel_ = nullptr;
    QLabel* progressLabel_ = nullptr;
    QLabel* phaseLabel_ = nullptr;
    QLabel* originalBitsValueLabel_ = nullptr;
    QLabel* encodedBitsValueLabel_ = nullptr;
    QLabel* savingsValueLabel_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
    QGraphicsScene* scene_ = nullptr;
    QGraphicsView* view_ = nullptr;
    QPushButton* firstButton_ = nullptr;
    QPushButton* prevButton_ = nullptr;
    QPushButton* playPauseButton_ = nullptr;
    QPushButton* nextButton_ = nullptr;
    QPushButton* lastButton_ = nullptr;
    QPushButton* resetButton_ = nullptr;
    QSlider* timelineSlider_ = nullptr;
    QComboBox* speedCombo_ = nullptr;
    QLabel* compressionStatsLabel_ = nullptr;

    QTimer* autoPlayTimer_ = nullptr;
    double animationSpeed_ = 1.0;
    int totalOriginalBits_ = 0;
    int totalCompressedBits_ = 0;
};
