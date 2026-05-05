#include "gui/HistoryPanel.h"

#include <QListWidget>
#include <QVBoxLayout>

HistoryPanel::HistoryPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(0);

    listWidget_ = new QListWidget(this);
    listWidget_->setAlternatingRowColors(true);
    layout->addWidget(listWidget_);
}

void HistoryPanel::addEntry(const QString& entryText) {
    listWidget_->insertItem(0, entryText);
    while (listWidget_->count() > 10) {
        delete listWidget_->takeItem(listWidget_->count() - 1);
    }
}

void HistoryPanel::clearHistory() {
    listWidget_->clear();
}
