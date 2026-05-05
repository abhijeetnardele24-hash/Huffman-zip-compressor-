#pragma once

#include <QObject>
#include <QTimer>
#include <memory>
#include <vector>
#include <functional>

class QGraphicsEllipseItem;
class QGraphicsLineItem;

/**
 * SimplifiedAnimationEngine manages visual animations for the tree visualization.
 * Uses timer-based animations since Graphics Items aren't QObjects.
 */
class AnimationEngine : public QObject {
    Q_OBJECT

public:
    explicit AnimationEngine(QObject* parent = nullptr);
    ~AnimationEngine() override;

    // Animate a node appearing (fade in + scale)
    void animateNodeAppear(QGraphicsEllipseItem* node, double duration = 300);

    // Animate a node highlighting/pulse effect
    void animateNodeHighlight(QGraphicsEllipseItem* node, double duration = 500);

    // Animate an edge being drawn
    void animateEdgeDraw(QGraphicsLineItem* edge, double duration = 400);

    // Clear all running animations
    void clearAnimations();

    // Set global animation speed (0.5 = half speed, 2.0 = double speed)
    void setAnimationSpeed(double speed);

signals:
    void animationStarted();
    void animationFinished();

private:
    struct Animation {
        QTimer timer;
        std::function<void(double)> updateFunc;
        double duration = 0;
        double elapsed = 0;
        double speed = 1.0;
    };

    std::vector<std::unique_ptr<Animation>> animations_;
    double animationSpeedFactor_ = 1.0;

    void createAnimation(std::function<void(double)> updateFunc, double duration);
};
