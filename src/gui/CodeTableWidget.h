#pragma once

#include <QWidget>

#include "controller/CompressionController.h"

class QTableWidget;

class CodeTableWidget : public QWidget {
    Q_OBJECT

public:
    explicit CodeTableWidget(QWidget* parent = nullptr);

    void setEntries(const std::vector<CodeTableEntry>& entries);
    void setFrequencySnapshot(const std::array<int, 256>& frequencies);
    void clearTable();

private:
    QTableWidget* table_ = nullptr;
};
