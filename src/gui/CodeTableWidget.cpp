#include "gui/CodeTableWidget.h"

#include <QHeaderView>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QVBoxLayout>

#include <algorithm>

namespace {

QString displayCharacter(unsigned char character) {
    switch (character) {
    case '\n':
        return "\\n";
    case '\r':
        return "\\r";
    case '\t':
        return "\\t";
    case ' ':
        return "' '";
    default:
        if (character >= 32 && character <= 126) {
            return QString(QChar(character));
        }
        return QString("0x%1").arg(static_cast<int>(character), 2, 16, QLatin1Char('0')).toUpper();
    }
}

}  // namespace

CodeTableWidget::CodeTableWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(0);

    table_ = new QTableWidget(0, 5, this);
    table_->setHorizontalHeaderLabels({tr("Char"), tr("Freq"), tr("Huffman Code"), tr("Bits Used"), tr("Bits Saved")});
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->verticalHeader()->setVisible(false);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setAlternatingRowColors(true);
    table_->setShowGrid(false);
    table_->setFocusPolicy(Qt::NoFocus);
    layout->addWidget(table_);
}

void CodeTableWidget::setEntries(const std::vector<CodeTableEntry>& entries) {
    table_->setRowCount(static_cast<int>(entries.size()));

    for (int row = 0; row < static_cast<int>(entries.size()); ++row) {
        const CodeTableEntry& entry = entries[static_cast<std::size_t>(row)];
        table_->setItem(row, 0, new QTableWidgetItem(displayCharacter(entry.character)));
        table_->setItem(row, 1, new QTableWidgetItem(QString::number(entry.frequency)));
        table_->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(entry.code)));
        table_->setItem(row, 3, new QTableWidgetItem(QString::number(entry.bitsPerSymbol)));
        table_->setItem(row, 4, new QTableWidgetItem(QString::number(entry.bitsSavedPerSymbol)));
    }
}

void CodeTableWidget::setFrequencySnapshot(const std::array<int, 256>& frequencies) {
    std::vector<std::pair<unsigned char, int>> entries;
    entries.reserve(frequencies.size());

    for (int index = 0; index < static_cast<int>(frequencies.size()); ++index) {
        if (frequencies[static_cast<std::size_t>(index)] > 0) {
            entries.emplace_back(static_cast<unsigned char>(index), frequencies[static_cast<std::size_t>(index)]);
        }
    }

    std::sort(entries.begin(), entries.end(), [](const auto& left, const auto& right) {
        if (left.second != right.second) {
            return left.second > right.second;
        }
        return left.first < right.first;
    });

    table_->setRowCount(static_cast<int>(entries.size()));
    for (int row = 0; row < static_cast<int>(entries.size()); ++row) {
        table_->setItem(row, 0, new QTableWidgetItem(displayCharacter(entries[static_cast<std::size_t>(row)].first)));
        table_->setItem(row, 1, new QTableWidgetItem(QString::number(entries[static_cast<std::size_t>(row)].second)));
        table_->setItem(row, 2, new QTableWidgetItem(tr("building...")));
        table_->setItem(row, 3, new QTableWidgetItem("--"));
        table_->setItem(row, 4, new QTableWidgetItem("--"));
    }
}

void CodeTableWidget::clearTable() {
    table_->setRowCount(0);
}
