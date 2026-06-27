#pragma once
#include <QWidget>
#include <QPainter>
#include <QColor>
#include "../src/RBTree.h"

class RBTreeWidget : public QWidget {
    Q_OBJECT

public:
    RBTreeWidget(QWidget* parent = nullptr) : QWidget(parent), tree(nullptr) {
        setMinimumSize(800, 400);
    }

    void setTree(RBTree* t) {
        tree = t;
        update(); // repaint
    }

    void highlightNodes(const std::vector<double>& keys) {
        highlighted = keys;
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.fillRect(rect(), QColor("#1e1e2e"));

        if (!tree || tree->getRoot() == tree->getNIL()) {
            painter.setPen(Qt::white);
            painter.drawText(rect(), Qt::AlignCenter, "Árbol vacío");
            return;
        }
        drawNode(painter, tree->getRoot(), width() / 2, 40, width() / 4);
    }

private:
    RBTree* tree;
    std::vector<double> highlighted;

    bool isHighlighted(double key) {
        for (double k : highlighted)
            if (std::abs(k - key) < 1e-9) return true;
        return false;
    }

    void drawNode(QPainter& p, Node* node, int x, int y, int offset) {
        if (node == tree->getNIL()) return;

        int radius = 22;

        // Dibujar líneas a hijos
        if (node->left != tree->getNIL()) {
            p.setPen(QPen(Qt::white, 1));
            p.drawLine(x, y, x - offset, y + 70);
            drawNode(p, node->left, x - offset, y + 70, offset / 2);
        }
        if (node->right != tree->getNIL()) {
            p.setPen(QPen(Qt::white, 1));
            p.drawLine(x, y, x + offset, y + 70);
            drawNode(p, node->right, x + offset, y + 70, offset / 2);
        }

        // Color del nodo
        QColor nodeColor = (node->color == RED) ? QColor("#e06c75") : QColor("#2d2d44");
        if (isHighlighted(node->key)) nodeColor = QColor("#e5c07b"); // amarillo = visitado

        p.setBrush(nodeColor);
        p.setPen(QPen(Qt::white, 2));
        p.drawEllipse(x - radius, y - radius, radius * 2, radius * 2);

        // Texto: key y subtreeSize
        p.setPen(Qt::white);
        p.setFont(QFont("Monospace", 7));
        p.drawText(x - radius, y - radius, radius * 2, radius * 2,
                   Qt::AlignCenter,
                   QString::number(node->key, 'f', 1) + "\n[" +
                   QString::number(node->subTreeSize) + "]");
    }
};