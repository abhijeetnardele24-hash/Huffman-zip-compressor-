#include "gui/TreeVisualizerWidget.h"
#include "gui/AnimationEngine.h"

#include <QColor>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QGraphicsView>
#include <QPainter>
#include <QPen>
#include <QVBoxLayout>

namespace {

constexpr double kNodeDiameter = 54.0;
constexpr double kLevelGap = 110.0;
constexpr double kLeafGap = 88.0;

QString nodeLabel(const HuffNode* node) {
    if (node == nullptr) {
        return {};
    }

    if (node->isLeaf()) {
        const unsigned char ch = node->character;
        QString symbol;
        switch (ch) {
        case '\n':
            symbol = "\\n";
            break;
        case '\r':
            symbol = "\\r";
            break;
        case '\t':
            symbol = "\\t";
            break;
        case ' ':
            symbol = "sp";
            break;
        default:
            if (ch >= 32 && ch <= 126) {
                symbol = QString(QChar(ch));
            } else {
                symbol = QString("0x%1").arg(static_cast<int>(ch), 2, 16, QLatin1Char('0')).toUpper();
            }
            break;
        }
        return QString("%1\n%2").arg(symbol).arg(node->frequency);
    }

    return QString::number(node->frequency);
}

QString nodeToolTip(const HuffNode* node) {
    if (node == nullptr) {
        return {};
    }

    if (node->isLeaf()) {
        return QString("Leaf\nCharacter: %1\nFrequency: %2")
            .arg(nodeLabel(node).section('\n', 0, 0))
            .arg(node->frequency);
    }

    return QString("Internal node\nFrequency: %1\nCreated at step: %2")
        .arg(node->frequency)
        .arg(node->stepNumber);
}

}  // namespace

TreeVisualizerWidget::TreeVisualizerWidget(QWidget* parent) : QWidget(parent) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    scene_ = new QGraphicsScene(this);
    view_ = new QGraphicsView(scene_, this);
    view_->setObjectName("TreeCanvas");
    view_->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    view_->setDragMode(QGraphicsView::ScrollHandDrag);
    view_->setTransformationAnchor(QGraphicsView::AnchorViewCenter);
    view_->setResizeAnchor(QGraphicsView::AnchorViewCenter);
    view_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    view_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    view_->setViewportUpdateMode(QGraphicsView::BoundingRectViewportUpdate);

    layout->addWidget(view_);
    setDarkMode(true);
    
    // Initialize animation engine
    animationEngine_ = std::make_unique<AnimationEngine>(this);
}

void TreeVisualizerWidget::loadTree(const HuffmanTree& tree) {
    clearTree();
    root_ = tree.getRoot();
    if (root_ == nullptr) {
        return;
    }

    double nextLeafX = 0.0;
    buildLayout(root_, 0, nextLeafX);
    drawNodeRecursive(root_);
    showStep(0);
    const QRectF bounds = scene_->itemsBoundingRect().adjusted(-40.0, -40.0, 40.0, 40.0);
    scene_->setSceneRect(bounds);

    // Keep a fixed, readable node size. Use scrolling for large trees instead of shrinking everything.
    view_->resetTransform();
    view_->centerOn(bounds.center());
}

void TreeVisualizerWidget::showStep(int stepIndex) {
    currentStep_ = stepIndex;
    updateVisibility();
}

void TreeVisualizerWidget::setDarkMode(bool darkMode) {
    if (darkMode) {
        leafNodeColor_ = QColor("#2FB39C");
        internalNodeColor_ = QColor("#3E7AC7");
        highlightedNodeColor_ = QColor("#F2A541");
        edgeColor_ = QColor("#94A0AF");
        strokeColor_ = QColor("#3F5871");
        textColor_ = QColor("#F3F8FC");
        canvasColor_ = QColor("#0F151D");
    } else {
        leafNodeColor_ = QColor("#4FAF8D");
        internalNodeColor_ = QColor("#4D78BD");
        highlightedNodeColor_ = QColor("#DF8D29");
        edgeColor_ = QColor("#97A1AB");
        strokeColor_ = QColor("#A2B0BD");
        textColor_ = QColor("#1C2A37");
        canvasColor_ = QColor("#F7F4EE");
    }
    refreshTheme();
}

void TreeVisualizerWidget::clearTree() {
    scene_->clear();
    root_ = nullptr;
    currentStep_ = 0;
    nodeItems_.clear();
    nodePositions_.clear();
    nodesById_.clear();
    edgeItems_.clear();
}

QPointF TreeVisualizerWidget::buildLayout(HuffNode* node, int depth, double& nextLeafX) {
    if (node == nullptr) {
        return {};
    }

    if (node->isLeaf()) {
        const QPointF position(nextLeafX * kLeafGap, depth * kLevelGap);
        nextLeafX += 1.0;
        nodePositions_.insert(node->nodeId, position);
        nodesById_.insert(node->nodeId, node);
        return position;
    }

    const QPointF left = buildLayout(node->left, depth + 1, nextLeafX);
    const QPointF right = buildLayout(node->right, depth + 1, nextLeafX);
    const QPointF position((left.x() + right.x()) / 2.0, depth * kLevelGap);
    nodePositions_.insert(node->nodeId, position);
    nodesById_.insert(node->nodeId, node);
    return position;
}

void TreeVisualizerWidget::drawNodeRecursive(HuffNode* node) {
    if (node == nullptr) {
        return;
    }

    const QPointF position = nodePositions_.value(node->nodeId);
    auto* ellipse = scene_->addEllipse(
        position.x(), position.y(), kNodeDiameter, kNodeDiameter,
        QPen(strokeColor_, 2.0),
        QBrush(node->isLeaf() ? leafNodeColor_ : internalNodeColor_));

    ellipse->setToolTip(nodeToolTip(node));
    ellipse->setZValue(1.0);

    // Animate node appearance if animations are enabled
    if (enableAnimations_ && animationEngine_) {
        animationEngine_->animateNodeAppear(ellipse, 300);
    }

    auto* text = scene_->addSimpleText(nodeLabel(node));
    QRectF textRect = text->boundingRect();
    text->setPos(position.x() + (kNodeDiameter - textRect.width()) / 2.0,
                 position.y() + (kNodeDiameter - textRect.height()) / 2.0);
    text->setBrush(textColor_);
    text->setZValue(2.0);

    nodeItems_.insert(node->nodeId, NodeVisual{ellipse, text});

    auto addEdge = [this, node, position](HuffNode* child) {
        if (child == nullptr) {
            return;
        }

        const QPointF childPosition = nodePositions_.value(child->nodeId);
        auto* line = scene_->addLine(position.x() + (kNodeDiameter / 2.0),
                                     position.y() + kNodeDiameter,
                                     childPosition.x() + (kNodeDiameter / 2.0),
                                     childPosition.y(),
                                     QPen(edgeColor_, 2.0));
        edgeItems_.append(EdgeVisual{node->nodeId, child->nodeId, line});

        // Animate edge drawing if animations are enabled
        if (enableAnimations_ && animationEngine_) {
            animationEngine_->animateEdgeDraw(line, 400);
        }
    };

    if (node->left != nullptr) {
        drawNodeRecursive(node->left);
        addEdge(node->left);
    }
    if (node->right != nullptr) {
        drawNodeRecursive(node->right);
        addEdge(node->right);
    }
}

void TreeVisualizerWidget::updateVisibility() {
    for (auto it = nodeItems_.begin(); it != nodeItems_.end(); ++it) {
        const int nodeId = it.key();
        const NodeVisual& visual = it.value();
        HuffNode* target = nodesById_.value(nodeId, nullptr);

        const bool visible = isVisibleAtStep(target);
        visual.ellipse->setVisible(visible);
        visual.text->setVisible(visible);
    }

    for (const EdgeVisual& edge : edgeItems_) {
        const bool fromVisible = nodeItems_.contains(edge.fromId) && nodeItems_[edge.fromId].ellipse->isVisible();
        const bool toVisible = nodeItems_.contains(edge.toId) && nodeItems_[edge.toId].ellipse->isVisible();
        edge.line->setVisible(fromVisible && toVisible);
    }

    refreshTheme();
}

bool TreeVisualizerWidget::isVisibleAtStep(const HuffNode* node) const {
    if (node == nullptr) {
        return false;
    }
    return node->isLeaf() || node->stepNumber <= currentStep_;
}

void TreeVisualizerWidget::refreshTheme() {
    if (scene_ == nullptr) {
        return;
    }

    scene_->setBackgroundBrush(canvasColor_);

    for (auto it = nodeItems_.begin(); it != nodeItems_.end(); ++it) {
        const int nodeId = it.key();
        const NodeVisual& visual = it.value();
        HuffNode* target = nodesById_.value(nodeId, nullptr);
        if (target == nullptr) {
            continue;
        }

        const bool isHighlighted = visual.ellipse->isVisible() &&
                                   !target->isLeaf() &&
                                   target->stepNumber == currentStep_;
        const QColor fillColor = isHighlighted
                                     ? highlightedNodeColor_
                                     : (target->isLeaf() ? leafNodeColor_ : internalNodeColor_);
        visual.ellipse->setPen(QPen(strokeColor_, 2.0));
        visual.ellipse->setBrush(QBrush(fillColor));
        visual.text->setBrush(textColor_);
    }

    for (const EdgeVisual& edge : edgeItems_) {
        if (edge.line != nullptr) {
            edge.line->setPen(QPen(edgeColor_, 2.0));
        }
    }

    scene_->update();
    if (view_ != nullptr) {
        view_->viewport()->update();
    }
}

void TreeVisualizerWidget::enableAnimations(bool enable) {
    enableAnimations_ = enable;
    if (animationEngine_) {
        if (!enable) {
            animationEngine_->clearAnimations();
        }
    }
}

void TreeVisualizerWidget::setAnimationSpeed(double speed) {
    animationSpeed_ = speed > 0.1 ? speed : 0.1;
    if (animationEngine_) {
        animationEngine_->setAnimationSpeed(animationSpeed_);
    }
}
