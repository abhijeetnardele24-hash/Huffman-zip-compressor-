#pragma once

#include <QWidget>

class QListWidget;

class HistoryPanel : public QWidget {
    Q_OBJECT

public:
    explicit HistoryPanel(QWidget* parent = nullptr);

    void addEntry(const QString& entryText);
    void clearHistory();

private:
    QListWidget* listWidget_ = nullptr;
};

