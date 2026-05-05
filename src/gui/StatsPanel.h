#pragma once

#include <QString>
#include <QWidget>

#include "controller/CompressionController.h"

class QLabel;
class QProgressBar;

class StatsPanel : public QWidget {
    Q_OBJECT

public:
    explicit StatsPanel(QWidget* parent = nullptr);

    void setCompressionStats(const CompressionStats& stats);
    void setDecompressionStats(const DecompressionResult& result);
    void setFileInsight(const QString& fileType, const QString& recommendation);
    void setBusy(bool busy, const QString& label);
    void setProgress(int percent, const QString& label);
    void clear();

private:
    QLabel* originalBytesValue_ = nullptr;
    QLabel* compressedBytesValue_ = nullptr;
    QLabel* staticBytesValue_ = nullptr;
    QLabel* deltaBytesValue_ = nullptr;
    QLabel* selectedAlgorithmValue_ = nullptr;
    QLabel* trieCheckValue_ = nullptr;
    QLabel* ratioValue_ = nullptr;
    QLabel* bitsSavedValue_ = nullptr;
    QLabel* entropyValue_ = nullptr;
    QLabel* uniqueSymbolsValue_ = nullptr;
    QLabel* avgBitsPerCharValue_ = nullptr;
    QLabel* codingEfficiencyValue_ = nullptr;
    QLabel* statusValue_ = nullptr;
    QLabel* fileTypeValue_ = nullptr;
    QLabel* recommendationValue_ = nullptr;
    QProgressBar* progressBar_ = nullptr;
};
