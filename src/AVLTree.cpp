#include "AVLTree.h"
#include "StringUtils.h"
#include <iostream>

AVLTree::Node::Node(const std::string& key, int movieYear, int id)
    : titleKey(key), year(movieYear), movieId(id), nodeHeight(1),
      left(nullptr), right(nullptr) {}

AVLTree::AVLTree() : root(nullptr), nodeCount(0) {}

AVLTree::~AVLTree() {
    clear();
}

std::string AVLTree::makeKey(const std::string& title) {
    return toLowerCopy(trim(title));
}

int AVLTree::getNodeHeight(const Node* node) {
    return node == nullptr ? 0 : node->nodeHeight;
}

int AVLTree::getBalanceFactor(const Node* node) {
    if (node == nullptr) return 0;
    return getNodeHeight(node->left) - getNodeHeight(node->right);
}

void AVLTree::updateHeight(Node* node) {
    if (node == nullptr) return;

    int leftHeight = getNodeHeight(node->left);
    int rightHeight = getNodeHeight(node->right);
    node->nodeHeight = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

// Right rotation fixes a left-heavy subtree.
AVLTree::Node* AVLTree::rotateRight(Node* top) {
    Node* newTop = top->left;
    Node* movedSubtree = newTop->right;

    newTop->right = top;
    top->left = movedSubtree;

    updateHeight(top);
    updateHeight(newTop);
    return newTop;
}

// Left rotation fixes a right-heavy subtree.
AVLTree::Node* AVLTree::rotateLeft(Node* top) {
    Node* newTop = top->right;
    Node* movedSubtree = newTop->left;

    newTop->left = top;
    top->right = movedSubtree;

    updateHeight(top);
    updateHeight(newTop);
    return newTop;
}

AVLTree::Node* AVLTree::rebalance(Node* node) {
    if (node == nullptr) return nullptr;

    updateHeight(node);
    int balance = getBalanceFactor(node);

    // Left-heavy: LL or LR case.
    if (balance > 1) {
        if (getBalanceFactor(node->left) < 0) {
            node->left = rotateLeft(node->left); // LR: first rotate child left
        }
        return rotateRight(node);                 // LL or completed LR
    }

    // Right-heavy: RR or RL case.
    if (balance < -1) {
        if (getBalanceFactor(node->right) > 0) {
            node->right = rotateRight(node->right); // RL: first rotate child right
        }
        return rotateLeft(node);                    // RR or completed RL
    }

    return node;
}

AVLTree::Node* AVLTree::insertNode(Node* node, const std::string& titleKey,
                                  int year, int movieId, bool& inserted) {
    if (node == nullptr) {
        inserted = true;
        return new Node(titleKey, year, movieId);
    }

    // The key uses title first and year second.
    if (titleKey < node->titleKey) {
        node->left = insertNode(node->left, titleKey, year, movieId, inserted);
    } else if (titleKey > node->titleKey) {
        node->right = insertNode(node->right, titleKey, year, movieId, inserted);
    } else if (year < node->year) {
        node->left = insertNode(node->left, titleKey, year, movieId, inserted);
    } else if (year > node->year) {
        node->right = insertNode(node->right, titleKey, year, movieId, inserted);
    } else {
        // Same normalized title and same year already exists.
        return node;
    }

    return rebalance(node);
}

AVLTree::Node* AVLTree::findMinimum(Node* node) {
    while (node != nullptr && node->left != nullptr) {
        node = node->left;
    }
    return node;
}

AVLTree::Node* AVLTree::removeNode(Node* node, const std::string& titleKey,
                                  int year, bool& removed) {
    if (node == nullptr) return nullptr;

    if (titleKey < node->titleKey) {
        node->left = removeNode(node->left, titleKey, year, removed);
    } else if (titleKey > node->titleKey) {
        node->right = removeNode(node->right, titleKey, year, removed);
    } else if (year < node->year) {
        node->left = removeNode(node->left, titleKey, year, removed);
    } else if (year > node->year) {
        node->right = removeNode(node->right, titleKey, year, removed);
    } else {
        removed = true;

        // Case 1 and 2: no child or only one child.
        if (node->left == nullptr || node->right == nullptr) {
            Node* child = (node->left != nullptr) ? node->left : node->right;
            delete node;
            return child;
        }

        // Case 3: two children. Copy the next sorted entry (successor),
        // then remove the successor from the right subtree.
        Node* successor = findMinimum(node->right);
        std::string successorTitle = successor->titleKey;
        int successorYear = successor->year;
        node->titleKey = successorTitle;
        node->year = successorYear;
        node->movieId = successor->movieId;

        bool successorRemoved = false;
        node->right = removeNode(node->right, successorTitle,
                                 successorYear, successorRemoved);
    }

    return rebalance(node);
}

int AVLTree::searchNode(const Node* node, const std::string& titleKey, int year) {
    while (node != nullptr) {
        if (titleKey < node->titleKey) {
            node = node->left;
        } else if (titleKey > node->titleKey) {
            node = node->right;
        } else if (year < node->year) {
            node = node->left;
        } else if (year > node->year) {
            node = node->right;
        } else {
            return node->movieId;
        }
    }
    return -1;
}

void AVLTree::printInOrder(const Node* node, const MovieStore& store) {
    if (node == nullptr) return;

    printInOrder(node->left, store);

    Movie* movie = store.get(node->movieId);
    if (movie != nullptr) {
        movie->displaySummary();
    }

    printInOrder(node->right, store);
}

void AVLTree::deleteSubtree(Node* node) {
    if (node == nullptr) return;
    deleteSubtree(node->left);
    deleteSubtree(node->right);
    delete node;
}

bool AVLTree::checkBalanced(const Node* node, int& calculatedHeight) {
    if (node == nullptr) {
        calculatedHeight = 0;
        return true;
    }

    int leftHeight = 0;
    int rightHeight = 0;
    bool leftBalanced = checkBalanced(node->left, leftHeight);
    bool rightBalanced = checkBalanced(node->right, rightHeight);

    calculatedHeight = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    int difference = leftHeight - rightHeight;
    if (difference < 0) difference = -difference;

    return leftBalanced && rightBalanced && difference <= 1 &&
           node->nodeHeight == calculatedHeight;
}

bool AVLTree::insert(int movieId, const MovieStore& store) {
    Movie* movie = store.get(movieId);
    if (movie == nullptr) return false;

    bool inserted = false;
    root = insertNode(root, makeKey(movie->title), movie->year,
                      movieId, inserted);
    if (inserted) nodeCount++;
    return inserted;
}

int AVLTree::search(const std::string& title, int year) const {
    return searchNode(root, makeKey(title), year);
}

bool AVLTree::remove(const std::string& title, int year) {
    bool removed = false;
    root = removeNode(root, makeKey(title), year, removed);
    if (removed) nodeCount--;
    return removed;
}

int AVLTree::size() const {
    return nodeCount;
}

int AVLTree::height() const {
    return getNodeHeight(root);
}

bool AVLTree::isEmpty() const {
    return root == nullptr;
}

bool AVLTree::isBalanced() const {
    int calculatedHeight = 0;
    return checkBalanced(root, calculatedHeight);
}

void AVLTree::printInOrder(const MovieStore& store) const {
    printInOrder(root, store);
}

void AVLTree::clear() {
    deleteSubtree(root);
    root = nullptr;
    nodeCount = 0;
}
