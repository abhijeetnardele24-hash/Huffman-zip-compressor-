#include "gui/FilePanel.h"

#include <QFileInfo>
#include <QDragEnterEvent>
#include <QComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QLabel>
#include <QMimeData>
#include <QPushButton>
#include <QDropEvent>
#include <QScrollArea>
#include <QUrl>
#include <QVBoxLayout>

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

QLabel* createValueLabel() {
    auto* label = new QLabel("--");
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);
    label->setProperty("role", "detailValue");
    return label;
}

}  // namespace

FilePanel::FilePanel(QWidget* parent) : QWidget(parent) {
    setAcceptDrops(true);

    auto* rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    auto* card = createCardFrame();
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(18, 18, 18, 18);
    cardLayout->setSpacing(16);

    cardLayout->addWidget(createRoleLabel(tr("Workflow"), "sectionTitle"));
    cardLayout->addWidget(createRoleLabel(tr("Compress any file type, decompress .huff archives, and export results from one panel."), "sectionHint"));

    uploadButton_ = new QPushButton(tr("Choose Any File"));
    compressionModeCombo_ = new QComboBox(card);
    compressionModeCombo_->addItem(tr("Auto (Best Strategy)"), static_cast<int>(CompressionController::CompressionMode::Auto));
    compressionModeCombo_->addItem(tr("Static Huffman + Splay"), static_cast<int>(CompressionController::CompressionMode::StaticHuffman));
    compressionModeCombo_->addItem(tr("Delta + Huffman (Media-friendly)"), static_cast<int>(CompressionController::CompressionMode::DeltaHuffman));
    compressButton_ = new QPushButton(tr("Compress"));
    decompressButton_ = new QPushButton(tr("Open .huff"));
    batchCompressButton_ = new QPushButton(tr("Batch Compress"));
    batchDecompressButton_ = new QPushButton(tr("Batch Decompress"));
    rerunButton_ = new QPushButton(tr("Re-run Last"));
    cancelButton_ = new QPushButton(tr("Cancel Active Job"));
    saveCompressedButton_ = new QPushButton(tr("Save Compressed"));
    saveOutputButton_ = new QPushButton(tr("Save Output"));

    compressButton_->setProperty("variant", "primary");
    cancelButton_->setProperty("variant", "danger");

    auto* buttonLayout = new QVBoxLayout();
    buttonLayout->setSpacing(10);
    buttonLayout->addWidget(uploadButton_);
    buttonLayout->addWidget(createRoleLabel(tr("Compression Mode"), "detailTitle"));
    buttonLayout->addWidget(compressionModeCombo_);
    buttonLayout->addWidget(compressButton_);
    buttonLayout->addWidget(decompressButton_);
    buttonLayout->addWidget(batchCompressButton_);
    buttonLayout->addWidget(batchDecompressButton_);
    buttonLayout->addWidget(rerunButton_);
    buttonLayout->addWidget(cancelButton_);
    buttonLayout->addWidget(saveCompressedButton_);
    buttonLayout->addWidget(saveOutputButton_);
    cardLayout->addLayout(buttonLayout);

    auto* separator = new QFrame(card);
    separator->setFrameShape(QFrame::HLine);
    separator->setObjectName("SidebarDivider");
    cardLayout->addWidget(separator);

    auto* infoGrid = new QGridLayout();
    infoGrid->setHorizontalSpacing(12);
    infoGrid->setVerticalSpacing(10);

    fileNameValue_ = createValueLabel();
    fileSizeValue_ = createValueLabel();
    charCountValue_ = createValueLabel();
    uniqueValue_ = createValueLabel();
    compressedPathValue_ = createValueLabel();
    outputPathValue_ = createValueLabel();

    infoGrid->addWidget(createRoleLabel(tr("File"), "detailTitle"), 0, 0);
    infoGrid->addWidget(fileNameValue_, 0, 1);
    infoGrid->addWidget(createRoleLabel(tr("Size"), "detailTitle"), 1, 0);
    infoGrid->addWidget(fileSizeValue_, 1, 1);
    infoGrid->addWidget(createRoleLabel(tr("Characters"), "detailTitle"), 2, 0);
    infoGrid->addWidget(charCountValue_, 2, 1);
    infoGrid->addWidget(createRoleLabel(tr("Unique"), "detailTitle"), 3, 0);
    infoGrid->addWidget(uniqueValue_, 3, 1);
    infoGrid->addWidget(createRoleLabel(tr("Compressed"), "detailTitle"), 4, 0);
    infoGrid->addWidget(compressedPathValue_, 4, 1);
    infoGrid->addWidget(createRoleLabel(tr("Output"), "detailTitle"), 5, 0);
    infoGrid->addWidget(outputPathValue_, 5, 1);
    infoGrid->setColumnStretch(1, 1);

    cardLayout->addWidget(createRoleLabel(tr("File Details"), "sectionTitle"));
    cardLayout->addLayout(infoGrid);
    cardLayout->addStretch(1);

    // Wrap the card in a QScrollArea to prevent layout squashing
    auto* scrollArea = new QScrollArea(this);
    scrollArea->setWidget(card);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->setStyleSheet("QScrollArea { background: transparent; }");

    rootLayout->addWidget(scrollArea);

    connect(uploadButton_, &QPushButton::clicked, this, &FilePanel::uploadRequested);
    connect(compressButton_, &QPushButton::clicked, this, &FilePanel::compressRequested);
    connect(decompressButton_, &QPushButton::clicked, this, &FilePanel::decompressRequested);
    connect(batchCompressButton_, &QPushButton::clicked, this, &FilePanel::batchCompressRequested);
    connect(batchDecompressButton_, &QPushButton::clicked, this, &FilePanel::batchDecompressRequested);
    connect(saveCompressedButton_, &QPushButton::clicked, this, &FilePanel::saveCompressedRequested);
    connect(saveOutputButton_, &QPushButton::clicked, this, &FilePanel::saveOutputRequested);
    connect(cancelButton_, &QPushButton::clicked, this, &FilePanel::cancelRequested);
    connect(rerunButton_, &QPushButton::clicked, this, &FilePanel::rerunRequested);

    saveCompressedButton_->setEnabled(false);
    saveOutputButton_->setEnabled(false);
    rerunButton_->setEnabled(false);
    cancelButton_->setEnabled(false);
}

void FilePanel::setFileInfo(const QString& filePath, quint64 sizeBytes, quint64 charCount, int uniqueSymbols) {
    const QFileInfo info(filePath);
    fileNameValue_->setText(info.fileName().isEmpty() ? filePath : info.fileName());
    fileSizeValue_->setText(tr("%1 bytes").arg(sizeBytes));
    charCountValue_->setText(QString::number(charCount));
    uniqueValue_->setText(QString::number(uniqueSymbols));
}

void FilePanel::setCompressedFilePath(const QString& path) {
    compressedPathValue_->setText(path.isEmpty() ? tr("--") : path);
    saveCompressedButton_->setEnabled(!path.isEmpty());
}

void FilePanel::setDecompressedFilePath(const QString& path) {
    outputPathValue_->setText(path.isEmpty() ? tr("--") : path);
    saveOutputButton_->setEnabled(!path.isEmpty());
}

void FilePanel::setBusy(bool busy) {
    uploadButton_->setEnabled(!busy);
    compressionModeCombo_->setEnabled(!busy);
    compressButton_->setEnabled(!busy);
    decompressButton_->setEnabled(!busy);
    batchCompressButton_->setEnabled(!busy);
    batchDecompressButton_->setEnabled(!busy);
    rerunButton_->setEnabled(!busy && rerunButton_->property("canRerun").toBool());
    cancelButton_->setEnabled(busy);
    saveCompressedButton_->setEnabled(!busy && compressedPathValue_->text() != tr("--"));
    saveOutputButton_->setEnabled(!busy && outputPathValue_->text() != tr("--"));
}

void FilePanel::setRerunAvailable(bool available) {
    rerunButton_->setProperty("canRerun", available);
    rerunButton_->setEnabled(!cancelButton_->isEnabled() && available);
}

void FilePanel::clearResults() {
    setCompressedFilePath(QString());
    setDecompressedFilePath(QString());
}

CompressionController::CompressionMode FilePanel::selectedCompressionMode() const {
    return static_cast<CompressionController::CompressionMode>(compressionModeCombo_->currentData().toInt());
}

void FilePanel::dragEnterEvent(QDragEnterEvent* event) {
    if (event == nullptr || event->mimeData() == nullptr) {
        return;
    }

    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FilePanel::dropEvent(QDropEvent* event) {
    if (event == nullptr || event->mimeData() == nullptr) {
        return;
    }

    QStringList localFiles;
    const QList<QUrl> urls = event->mimeData()->urls();
    for (const QUrl& url : urls) {
        if (url.isLocalFile()) {
            localFiles.push_back(url.toLocalFile());
        }
    }

    if (!localFiles.isEmpty()) {
        emit filesDropped(localFiles);
        event->acceptProposedAction();
    }
}
