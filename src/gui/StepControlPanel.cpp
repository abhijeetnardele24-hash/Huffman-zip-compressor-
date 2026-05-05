#include "gui/StepControlPanel.h"

#include <QtGlobal>

#include <QHBoxLayout>
#include <QComboBox>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QTimer>

namespace {

QLabel* createRoleLabel(const QString& text, const QString& role) {
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    label->setProperty("role", role);
    return label;
}

}  // namespace

StepControlPanel::StepControlPanel(QWidget* parent) : QWidget(parent) {
    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    firstButton_ = new QPushButton(tr("|<"));
    prevButton_ = new QPushButton(tr("<"));
    stepLabel_ = new QLabel(tr("Frame 0 / 0"));
    stepLabel_->setProperty("role", "stepLabel");
    nextButton_ = new QPushButton(tr(">"));
    lastButton_ = new QPushButton(tr(">|"));
    autoPlayButton_ = new QPushButton(tr("Play"));
    autoPlayButton_->setProperty("variant", "primary");

    firstButton_->setFixedWidth(44);
    prevButton_->setFixedWidth(44);
    autoPlayButton_->setFixedWidth(74);
    nextButton_->setFixedWidth(44);
    lastButton_->setFixedWidth(44);

    timelineSlider_ = new QSlider(Qt::Horizontal);
    timelineSlider_->setRange(0, 0);
    timelineSlider_->setValue(0);
    timelineSlider_->setFixedWidth(280);

    speedSlider_ = new QSlider(Qt::Horizontal);
    speedSlider_->setRange(10, 400);
    speedSlider_->setValue(100);
    speedSlider_->setSingleStep(10);
    speedSlider_->setFixedWidth(1);
    speedSlider_->hide();

    speedCombo_ = new QComboBox(this);
    speedCombo_->setMinimumWidth(88);
    speedCombo_->addItem(tr("0.25x"), 0.25);
    speedCombo_->addItem(tr("0.5x"), 0.50);
    speedCombo_->addItem(tr("1x"), 1.00);
    speedCombo_->addItem(tr("1.5x"), 1.50);
    speedCombo_->addItem(tr("2x"), 2.00);
    speedCombo_->addItem(tr("3x"), 3.00);
    speedCombo_->addItem(tr("4x"), 4.00);
    speedCombo_->setCurrentIndex(2);
    speedFactor_ = 1.0;

    auto* speedLabel = createRoleLabel(tr("Speed"), "metricTitle");
    auto* speedValueLabel = createRoleLabel(tr("1x"), "detailValue");
    speedValueLabel->setAlignment(Qt::AlignCenter);
    speedValueLabel->setMinimumWidth(44);

    layout->addWidget(firstButton_);
    layout->addWidget(prevButton_);
    layout->addWidget(autoPlayButton_);
    layout->addWidget(nextButton_);
    layout->addWidget(lastButton_);
    layout->addSpacing(6);
    layout->addWidget(stepLabel_);
    layout->addWidget(timelineSlider_);
    layout->addStretch(1);
    layout->addWidget(speedLabel);
    layout->addWidget(speedCombo_);
    layout->addWidget(speedValueLabel);

    autoPlayTimer_ = new QTimer(this);
    autoPlayTimer_->setInterval(900);

    connect(firstButton_, &QPushButton::clicked, this, [this]() {
        emit stepSelected(0);
    });
    connect(prevButton_, &QPushButton::clicked, this, [this]() {
        emit stepSelected(currentStep_ > 0 ? currentStep_ - 1 : 0);
    });
    connect(nextButton_, &QPushButton::clicked, this, [this]() {
        emit stepSelected(currentStep_ < totalSteps_ ? currentStep_ + 1 : totalSteps_);
    });
    connect(lastButton_, &QPushButton::clicked, this, [this]() {
        emit stepSelected(totalSteps_);
    });
    connect(autoPlayButton_, &QPushButton::clicked, this, [this]() {
        toggleAutoPlay();
    });
    connect(timelineSlider_, &QSlider::sliderMoved, this, [this](int value) {
        emit stepSelected(value);
    });
    connect(speedCombo_, &QComboBox::currentIndexChanged, this, [this, speedValueLabel](int index) {
        const double factor = speedCombo_->itemData(index).toDouble();
        speedFactor_ = factor > 0.1 ? factor : 1.0;
        const int intervalMs = static_cast<int>(900.0 / speedFactor_);
        autoPlayTimer_->setInterval(intervalMs);
        speedValueLabel->setText(tr("%1x").arg(QString::number(speedFactor_, 'f', speedFactor_ < 1.0 ? 2 : 1)));
        emit playbackSpeedChanged(speedFactor_);
    });
    connect(autoPlayTimer_, &QTimer::timeout, this, [this]() {
        if (currentStep_ >= totalSteps_) {
            toggleAutoPlay();
            return;
        }
        emit stepSelected(currentStep_ + 1);
    });

    reset();
}

void StepControlPanel::setTotalSteps(int totalSteps) {
    totalSteps_ = totalSteps;
    if (currentStep_ > totalSteps_) {
        currentStep_ = totalSteps_;
    }
    timelineSlider_->setRange(0, totalSteps_);
    updateLabel();
}

void StepControlPanel::setCurrentStep(int step) {
    currentStep_ = qBound(0, step, totalSteps_);
    updateLabel();
}

void StepControlPanel::reset() {
    if (autoPlayTimer_->isActive()) {
        autoPlayTimer_->stop();
    }
    autoPlayButton_->setText(tr("Play"));
    totalSteps_ = 0;
    currentStep_ = 0;
    timelineSlider_->setRange(0, 0);
    timelineSlider_->setValue(0);
    updateLabel();
}

void StepControlPanel::updateLabel() const {
    stepLabel_->setText(tr("Frame %1 / %2").arg(currentStep_).arg(totalSteps_));
    timelineSlider_->blockSignals(true);
    timelineSlider_->setValue(currentStep_);
    timelineSlider_->blockSignals(false);
    firstButton_->setEnabled(totalSteps_ > 0 && currentStep_ > 0);
    prevButton_->setEnabled(totalSteps_ > 0 && currentStep_ > 0);
    nextButton_->setEnabled(totalSteps_ > 0 && currentStep_ < totalSteps_);
    lastButton_->setEnabled(totalSteps_ > 0 && currentStep_ < totalSteps_);
    autoPlayButton_->setEnabled(totalSteps_ > 0);
}

void StepControlPanel::toggleAutoPlay() {
    if (autoPlayTimer_->isActive()) {
        autoPlayTimer_->stop();
        autoPlayButton_->setText(tr("Play"));
    } else {
        autoPlayTimer_->start();
        autoPlayButton_->setText(tr("Pause"));
    }
}
