#include "gui/RatioChartWidget.h"

#include <algorithm>

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QValueAxis>

#include <QBrush>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>

RatioChartWidget::RatioChartWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(0);

    sizeSet_ = new QBarSet(tr("Bytes"));
    sizeSet_->setColor(QColor("#5AB5A0"));
    series_ = new QBarSeries(this);
    series_->append(sizeSet_);

    chart_ = new QChart();
    chart_->addSeries(series_);
    chart_->setBackgroundVisible(false);
    chart_->setPlotAreaBackgroundVisible(false);
    chart_->setMargins(QMargins(8, 8, 8, 8));
    chart_->legend()->setVisible(false);
    chart_->setAnimationOptions(QChart::SeriesAnimations);

    axisX_ = new QBarCategoryAxis(this);
    axisX_->append({tr("Original"), tr("Selected"), tr("Delta Huffman")});
    chart_->addAxis(axisX_, Qt::AlignBottom);
    series_->attachAxis(axisX_);

    axisY_ = new QValueAxis(this);
    axisY_->setLabelFormat("%d");
    axisY_->setTitleText(tr("Bytes"));
    axisY_->setRange(0.0, 1.0);
    chart_->addAxis(axisY_, Qt::AlignLeft);
    series_->attachAxis(axisY_);

    chartView_ = new QChartView(chart_, this);
    chartView_->setRenderHint(QPainter::Antialiasing);
    layout->addWidget(chartView_);

    clearChart();
    setDarkMode(true);
}

void RatioChartWidget::setCompressionStats(const CompressionStats& stats) {
    sizeSet_->remove(0, sizeSet_->count());
    *sizeSet_ << static_cast<qreal>(stats.originalBytes)
              << static_cast<qreal>(stats.compressedBytes)
              << static_cast<qreal>(stats.deltaHuffmanBytes);

    const qreal maxValue = std::max({static_cast<qreal>(stats.originalBytes),
                                     static_cast<qreal>(stats.compressedBytes),
                                     static_cast<qreal>(stats.deltaHuffmanBytes),
                                     1.0});
    axisY_->setRange(0.0, maxValue * 1.15);
}

void RatioChartWidget::clearChart() {
    sizeSet_->remove(0, sizeSet_->count());
    *sizeSet_ << 0.0 << 0.0 << 0.0;
    axisY_->setRange(0.0, 1.0);
}

void RatioChartWidget::setDarkMode(bool darkMode) {
    darkMode_ = darkMode;
    const QColor barColor = darkMode_ ? QColor("#66D0B8") : QColor("#2C8B76");
    const QColor textColor = darkMode_ ? QColor("#D7E1EA") : QColor("#31424F");
    const QColor gridColor = darkMode_ ? QColor("#25313D") : QColor("#DDD6CC");
    const QColor lineColor = darkMode_ ? QColor("#3A4A58") : QColor("#CFC8BD");
    const QColor plotColor = darkMode_ ? QColor("#121A22") : QColor("#F8F5EF");

    sizeSet_->setColor(barColor);
    chart_->setBackgroundVisible(false);
    chart_->setPlotAreaBackgroundVisible(true);
    chart_->setPlotAreaBackgroundBrush(plotColor);
    chart_->setAnimationDuration(450);

    axisX_->setLabelsColor(textColor);
    axisX_->setLinePen(QPen(lineColor));
    axisX_->setGridLineVisible(false);

    axisY_->setLabelsColor(textColor);
    axisY_->setTitleBrush(QBrush(textColor));
    axisY_->setLinePen(QPen(lineColor));
    axisY_->setGridLineColor(gridColor);

    chartView_->setBackgroundBrush(Qt::transparent);
    chartView_->setStyleSheet("background: transparent;");
}
