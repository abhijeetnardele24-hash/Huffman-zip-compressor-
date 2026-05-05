#include "gui/AnimationEngine.h"

#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QTimer>

AnimationEngine::AnimationEngine(QObject* parent) : QObject(parent) {}

AnimationEngine::~AnimationEngine() {
    clearAnimations();
}

void AnimationEngine::animateNodeAppear(QGraphicsEllipseItem* node, double duration) {
    if (node == nullptr) {
        return;
    }

    node->setOpacity(0.0);
    node->setScale(0.3);

    const double startOpacity = 0.0;
    const double endOpacity = 1.0;
    const double startScale = 0.3;
    const double endScale = 1.0;

    createAnimation([node, startOpacity, endOpacity, startScale, endScale](double progress) {
        node->setOpacity(startOpacity + (endOpacity - startOpacity) * progress);
        node->setScale(startScale + (endScale - startScale) * progress);
    },
                   duration);
}

void AnimationEngine::animateNodeHighlight(QGraphicsEllipseItem* node, double duration) {
    if (node == nullptr) {
        return;
    }

    const double startOpacity = 1.0;
    const double minOpacity = 0.6;

    createAnimation(
        [node, startOpacity, minOpacity](double progress) {
            double p = progress < 0.5 ? progress * 2.0 : (1.0 - progress) * 2.0;
            node->setOpacity(startOpacity - (startOpacity - minOpacity) * p);
        },
        duration);
}

void AnimationEngine::animateEdgeDraw(QGraphicsLineItem* edge, double duration) {
    if (edge == nullptr) {
        return;
    }

    edge->setOpacity(0.0);

    createAnimation([edge](double progress) { edge->setOpacity(progress); }, duration);
}

void AnimationEngine::clearAnimations() {
    animations_.clear();
}

void AnimationEngine::setAnimationSpeed(double speed) {
    animationSpeedFactor_ = speed > 0.1 ? speed : 0.1;
}

void AnimationEngine::createAnimation(std::function<void(double)> updateFunc, double duration) {
    auto anim = std::make_unique<Animation>();
    anim->duration = duration / animationSpeedFactor_;
    anim->updateFunc = updateFunc;

    auto* animPtr = anim.get();
    animations_.push_back(std::move(anim));

    connect(&animPtr->timer, &QTimer::timeout, this, [this, animPtr]() {
        animPtr->elapsed += 16;
        if (animPtr->elapsed >= animPtr->duration) {
            animPtr->updateFunc(1.0);
            animPtr->timer.stop();
        } else {
            double progress = animPtr->elapsed / animPtr->duration;
            animPtr->updateFunc(progress);
        }
    });

    animPtr->timer.start(16);
}
