#pragma once

#include <QStringList>
#include <QWidget>

#include "controller/CompressionController.h"

class QLabel;
class QPushButton;
class QComboBox;
class QDragEnterEvent;
class QDropEvent;

class FilePanel : public QWidget {
    Q_OBJECT

public:
    explicit FilePanel(QWidget* parent = nullptr);

    void setFileInfo(const QString& filePath, quint64 sizeBytes, quint64 charCount, int uniqueSymbols);
    void setCompressedFilePath(const QString& path);
    void setDecompressedFilePath(const QString& path);
    void setBusy(bool busy);
    void setRerunAvailable(bool available);
    void clearResults();
    CompressionController::CompressionMode selectedCompressionMode() const;

signals:
    void uploadRequested();
    void compressRequested();
    void decompressRequested();
    void batchCompressRequested();
    void batchDecompressRequested();
    void saveCompressedRequested();
    void saveOutputRequested();
    void cancelRequested();
    void rerunRequested();
    void filesDropped(const QStringList& filePaths);

protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dropEvent(QDropEvent* event) override;

private:
    QLabel* fileNameValue_ = nullptr;
    QLabel* fileSizeValue_ = nullptr;
    QLabel* charCountValue_ = nullptr;
    QLabel* uniqueValue_ = nullptr;
    QLabel* compressedPathValue_ = nullptr;
    QLabel* outputPathValue_ = nullptr;
    QComboBox* compressionModeCombo_ = nullptr;

    QPushButton* uploadButton_ = nullptr;
    QPushButton* compressButton_ = nullptr;
    QPushButton* decompressButton_ = nullptr;
    QPushButton* batchCompressButton_ = nullptr;
    QPushButton* batchDecompressButton_ = nullptr;
    QPushButton* rerunButton_ = nullptr;
    QPushButton* cancelButton_ = nullptr;
    QPushButton* saveCompressedButton_ = nullptr;
    QPushButton* saveOutputButton_ = nullptr;
};
