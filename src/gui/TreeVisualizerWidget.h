#pragma once

#include <QColor>
#include <QHash>
#include <QPointF>
#include <QWidget>
#include <memory>

#include "core/HuffmanTree.h"

class QGraphicsEllipseItem;
class QGraphicsLineItem;
class QGraphicsScene;
class QGraphicsSimpleTextItem;
class QGraphicsView;
class AnimationEngine;

class TreeVisualizerWidget : public QWidget {
    Q_OBJECT

public:
    explicit TreeVisualizerWidget(QWidget* parent = nullptr);

    void loadTree(const HuffmanTree& tree);
    void showStep(int stepIndex);
    void setDarkMode(bool darkMode);
    void clearTree();
    void enableAnimations(bool enable);
    void setAnimationSpeed(double speed);

private:
    struct NodeVisual {
        QGraphicsEllipseItem* ellipse = nullptr;
        QGraphicsSimpleTextItem* text = nullptr;
    };

    struct EdgeVisual {
        int fromId = -1;
        int toId = -1;
        QGraphicsLineItem* line = nullptr;
    };

    QGraphicsScene* scene_ = nullptr;
    QGraphicsView* view_ = nullptr;
    HuffNode* root_ = nullptr;
    int currentStep_ = 0;
    QHash<int, NodeVisual> nodeItems_;
    QHash<int, QPointF> nodePositions_;
    QHash<int, HuffNode*> nodesById_;
    QList<EdgeVisual> edgeItems_;
    std::unique_ptr<AnimationEngine> animationEngine_;
    bool enableAnimations_ = true;
    double animationSpeed_ = 1.0;

    QPointF buildLayout(HuffNode* node, int depth, double& nextLeafX);
    void drawNodeRecursive(HuffNode* node);
    void updateVisibility();
    void refreshTheme();
    bool isVisibleAtStep(const HuffNode* node) const;

    QColor leafNodeColor_ = QColor("#2FB39C");
    QColor internalNodeColor_ = QColor("#3E7AC7");
    QColor highlightedNodeColor_ = QColor("#F2A541");
    QColor edgeColor_ = QColor("#94A0AF");
    QColor strokeColor_ = QColor("#3F5871");
    QColor textColor_ = QColor(Qt::white);
    QColor canvasColor_ = QColor("#0F151D");
};
