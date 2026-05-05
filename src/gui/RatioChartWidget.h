#pragma once

#include <QWidget>

#include "controller/CompressionController.h"

class QBarSeries;
class QBarSet;
class QChart;
class QChartView;
class QBarCategoryAxis;
class QValueAxis;

class RatioChartWidget : public QWidget {
    Q_OBJECT

public:
    explicit RatioChartWidget(QWidget* parent = nullptr);

    void setCompressionStats(const CompressionStats& stats);
    void setDarkMode(bool darkMode);
    void clearChart();

private:
    QChart* chart_ = nullptr;
    QChartView* chartView_ = nullptr;
    QBarSeries* series_ = nullptr;
    QBarSet* sizeSet_ = nullptr;
    QBarCategoryAxis* axisX_ = nullptr;
    QValueAxis* axisY_ = nullptr;
    bool darkMode_ = true;
};
