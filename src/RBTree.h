#pragma once
#include <vector>
#include <stdexcept>
#include "HashSet.h"

enum Color { RED, BLACK };

struct Node {
    double key;
    HashSet<int> rowIds;
    Color color;
    Node* left;
    Node* right;
    Node* parent;
    int subTreeSize;

    Node(double k, int id)
        : key(k), color(RED), left(nullptr),
          right(nullptr), parent(nullptr), subTreeSize(1) {
        rowIds.insert(id);
    }

    Node()
        : key(0), color(BLACK), left(nullptr),
          right(nullptr), parent(nullptr), subTreeSize(0) {}
};

class RBTree {
private:
    Node* root;
    Node* NIL;

    void rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left != NIL) y->left->parent = x;
        y->parent = x->parent;
        if (x->parent == NIL) root = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
        updateSize(x);
        updateSize(y);
    }

    void rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        if (x->right != NIL) x->right->parent = y;
        x->parent = y->parent;
        if (y->parent == NIL) root = x;
        else if (y == y->parent->left) y->parent->left = x;
        else y->parent->right = x;
        x->right = y;
        y->parent = x;
        updateSize(y);
        updateSize(x);
    }

    void updateSize(Node* x) {
        if (x == NIL) return;
        x->subTreeSize = x->left->subTreeSize
                       + (int)x->rowIds.size()
                       + x->right->subTreeSize;
    }

    void fixInsert(Node* z) {
        while (z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                Node* y = z->parent->parent->right;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        rotateLeft(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotateRight(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rotateRight(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotateLeft(z->parent->parent);
                }
            }
        }
        root->color = BLACK;
    }

    void transplant(Node* u, Node* v) {
        if (u->parent == NIL) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        v->parent = u->parent;
    }

    Node* minimum(Node* x) {
        while (x->left != NIL) x = x->left;
        return x;
    }

    void fixDelete(Node* x) {
        while (x != root && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotateLeft(x->parent);
                    w = x->parent->right;
                }
                if (w->left->color == BLACK && w->right->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->right->color == BLACK) {
                        w->left->color = BLACK;
                        w->color = RED;
                        rotateRight(w);
                        w = x->parent->right;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->right->color = BLACK;
                    rotateLeft(x->parent);
                    x = root;
                }
            } else {
                Node* w = x->parent->left;
                if (w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotateRight(x->parent);
                    w = x->parent->left;
                }
                if (w->right->color == BLACK && w->left->color == BLACK) {
                    w->color = RED;
                    x = x->parent;
                } else {
                    if (w->left->color == BLACK) {
                        w->right->color = BLACK;
                        w->color = RED;
                        rotateLeft(w);
                        w = x->parent->left;
                    }
                    w->color = x->parent->color;
                    x->parent->color = BLACK;
                    w->left->color = BLACK;
                    rotateRight(x->parent);
                    x = root;
                }
            }
        }
        x->color = BLACK;
    }

    void destroyTree(Node* x) {
        if (x == NIL) return;
        destroyTree(x->left);
        destroyTree(x->right);
        delete x;
    }

    // rangeQuery helper
    void rangeHelper(Node* x, double l, double r, std::vector<int>& result) {
        if (x == NIL) return;
        if (x->key > l) rangeHelper(x->left, l, r, result);
        if (x->key >= l && x->key <= r) {
            std::vector<int> ids = x->rowIds.toVector();
            for (int id : ids) result.push_back(id);
        }
        if (x->key < r) rangeHelper(x->right, l, r, result);
    }

    // countRange helper
    int countHelper(Node* x, double l, double r) {
        if (x == NIL) return 0;
        if (x->key < l) return countHelper(x->right, l, r);
        if (x->key > r) return countHelper(x->left, l, r);
        return countHelper(x->left, l, r)
             + (int)x->rowIds.size()
             + countHelper(x->right, l, r);
    }

public:
    RBTree() {
        NIL = new Node();
        NIL->left  = NIL;
        NIL->right = NIL;
        NIL->parent = NIL;
        root = NIL;
    }

    ~RBTree() {
        destroyTree(root);
        delete NIL;
    }

    // ── INSERT ──────────────────────────────────────────
    void insert(double key, int rowId) {
        // Si ya existe el key, solo agrega el id al HashSet
        Node* curr = root;
        while (curr != NIL) {
            if (key == curr->key) {
                curr->rowIds.insert(rowId);
                // actualizar subTreeSize hacia arriba
                Node* tmp = curr;
                while (tmp != NIL) {
                    updateSize(tmp);
                    tmp = tmp->parent;
                }
                return;
            }
            curr = (key < curr->key) ? curr->left : curr->right;
        }

        // Nuevo nodo
        Node* z = new Node(key, rowId);
        z->left  = NIL;
        z->right = NIL;

        Node* y = NIL;
        Node* x = root;
        while (x != NIL) {
            y = x;
            x = (z->key < x->key) ? x->left : x->right;
        }
        z->parent = y;
        if (y == NIL) root = z;
        else if (z->key < y->key) y->left = z;
        else y->right = z;

        // Actualizar subTreeSize hacia arriba
        Node* tmp = z->parent;
        while (tmp != NIL) {
            updateSize(tmp);
            tmp = tmp->parent;
        }

        fixInsert(z);
    }

    // ── REMOVE ──────────────────────────────────────────
    void remove(double key, int rowId) {
        // Buscar nodo con ese key
        Node* z = root;
        while (z != NIL && z->key != key) {
            z = (key < z->key) ? z->left : z->right;
        }
        if (z == NIL) return;

        // Eliminar el rowId del HashSet
        z->rowIds.remove(rowId);

        // Si aún quedan ids en ese nodo, solo actualiza sizes
        if (!z->rowIds.empty()) {
            Node* tmp = z;
            while (tmp != NIL) {
                updateSize(tmp);
                tmp = tmp->parent;
            }
            return;
        }

        // Si el HashSet quedó vacío, eliminar el nodo del árbol
        Node* y = z;
        Node* x;
        Color yOriginalColor = y->color;

        if (z->left == NIL) {
            x = z->right;
            transplant(z, z->right);
        } else if (z->right == NIL) {
            x = z->left;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            yOriginalColor = y->color;
            x = y->right;
            if (y->parent == z) {
                x->parent = y;
            } else {
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
            y->rowIds = z->rowIds;
        }

        // Actualizar sizes
        Node* tmp = x->parent;
        while (tmp != NIL) {
            updateSize(tmp);
            tmp = tmp->parent;
        }

        delete z;
        if (yOriginalColor == BLACK) fixDelete(x);
    }

    // ── SEARCH ──────────────────────────────────────────
    std::vector<int> search(double key) {
        Node* curr = root;
        while (curr != NIL) {
            if (key == curr->key) return curr->rowIds.toVector();
            curr = (key < curr->key) ? curr->left : curr->right;
        }
        return {};
    }

    // ── RANGE QUERY ─────────────────────────────────────
    std::vector<int> rangeQuery(double l, double r) {
        std::vector<int> result;
        rangeHelper(root, l, r, result);
        return result;
    }

    // ── COUNT RANGE ─────────────────────────────────────
    int countRange(double l, double r) {
        return countHelper(root, l, r);
    }

    // ── RANK ────────────────────────────────────────────
    // cuántos registros tienen key estrictamente menor que 'key'
    int rank(double key) {
        int count = 0;
        Node* curr = root;
        while (curr != NIL) {
            if (key > curr->key) {
                count += curr->left->subTreeSize + (int)curr->rowIds.size();
                curr = curr->right;
            } else {
                curr = curr->left;
            }
        }
        return count;
    }

    // ── SELECT ──────────────────────────────────────────
    // retorna el k-ésimo rowId (1-indexed)
    int select(int k) {
        Node* curr = root;
        while (curr != NIL) {
            int leftSize = curr->left->subTreeSize;
            if (k <= leftSize) {
                curr = curr->left;
            } else if (k <= leftSize + (int)curr->rowIds.size()) {
                return curr->rowIds.toVector()[0];
            } else {
                k -= leftSize + (int)curr->rowIds.size();
                curr = curr->right;
            }
        }
        throw std::runtime_error("k out of range");
    }

    // ── TOP K ───────────────────────────────────────────
    std::vector<int> topK(int k) {
        std::vector<int> result;
        // recorre en orden inverso (mayor a menor)
        std::function<void(Node*)> reverseInorder = [&](Node* x) {
            if (x == NIL || (int)result.size() >= k) return;
            reverseInorder(x->right);
            if ((int)result.size() >= k) return;
            std::vector<int> ids = x->rowIds.toVector();
            for (int id : ids) {
                if ((int)result.size() >= k) break;
                result.push_back(id);
            }
            reverseInorder(x->left);
        };
        reverseInorder(root);
        return result;
    }

    // ── MEDIAN ──────────────────────────────────────────
    double median() {
        int total = root->subTreeSize;
        if (total == 0) throw std::runtime_error("Empty tree");
        int mid = (total + 1) / 2;
        // encontrar el nodo con rank = mid
        Node* curr = root;
        while (curr != NIL) {
            int leftSize = curr->left->subTreeSize;
            if (mid <= leftSize) {
                curr = curr->left;
            } else if (mid <= leftSize + (int)curr->rowIds.size()) {
                return curr->key;
            } else {
                mid -= leftSize + (int)curr->rowIds.size();
                curr = curr->right;
            }
        }
        throw std::runtime_error("Median not found");
    }

    // ── PERCENTILE ──────────────────────────────────────
    double percentile(double p) {
        if (p < 0 || p > 100) throw std::runtime_error("p must be 0-100");
        int total = root->subTreeSize;
        if (total == 0) throw std::runtime_error("Empty tree");
        int target = (int)((p / 100.0) * total);
        if (target < 1) target = 1;
        if (target > total) target = total;
        Node* curr = root;
        while (curr != NIL) {
            int leftSize = curr->left->subTreeSize;
            if (target <= leftSize) {
                curr = curr->left;
            } else if (target <= leftSize + (int)curr->rowIds.size()) {
                return curr->key;
            } else {
                target -= leftSize + (int)curr->rowIds.size();
                curr = curr->right;
            }
        }
        throw std::runtime_error("Percentile not found");
    }

    Node* getRoot() const { return root; }
    Node* getNIL()  const { return NIL; }
};