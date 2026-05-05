#pragma once

#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;
class QTimer;
class QComboBox;

class StepControlPanel : public QWidget {
    Q_OBJECT

public:
    explicit StepControlPanel(QWidget* parent = nullptr);

    void setTotalSteps(int totalSteps);
    void setCurrentStep(int step);
    void reset();

signals:
    void stepSelected(int step);
    void playbackSpeedChanged(double speedFactor);

private:
    void updateLabel() const;
    void toggleAutoPlay();

    int totalSteps_ = 0;
    int currentStep_ = 0;

    QLabel* stepLabel_ = nullptr;
    QPushButton* firstButton_ = nullptr;
    QPushButton* prevButton_ = nullptr;
    QPushButton* nextButton_ = nullptr;
    QPushButton* lastButton_ = nullptr;
    QPushButton* autoPlayButton_ = nullptr;
    QSlider* speedSlider_ = nullptr;
    QSlider* timelineSlider_ = nullptr;
    QComboBox* speedCombo_ = nullptr;
    QTimer* autoPlayTimer_ = nullptr;
    double speedFactor_ = 1.0;
};

