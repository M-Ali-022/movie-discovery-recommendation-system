#ifndef AVLTREE_H
#define AVLTREE_H

#include <string>
#include "MovieStore.h"

// AVL Tree index for movies.
// Each node stores a movie ID, not a separate copy of the Movie object.
// The key is (normalized title, year), so two movies with the same title
// but different release years can both be stored.
class AVLTree {
private:
    struct Node {
        std::string titleKey;
        int year;
        int movieId;
        int nodeHeight;
        Node* left;
        Node* right;

        Node(const std::string& key, int movieYear, int id);
    };

    Node* root;
    int nodeCount;

    static std::string makeKey(const std::string& title);
    static int getNodeHeight(const Node* node);
    static int getBalanceFactor(const Node* node);
    static void updateHeight(Node* node);

    static Node* rotateRight(Node* top);
    static Node* rotateLeft(Node* top);
    static Node* rebalance(Node* node);

    static Node* insertNode(Node* node, const std::string& titleKey,
                            int year, int movieId, bool& inserted);
    static Node* removeNode(Node* node, const std::string& titleKey,
                            int year, bool& removed);
    static Node* findMinimum(Node* node);
    static int searchNode(const Node* node, const std::string& titleKey,
                          int year);
    static void printInOrder(const Node* node, const MovieStore& store);
    static void deleteSubtree(Node* node);
    static bool checkBalanced(const Node* node, int& calculatedHeight);

public:
    AVLTree();
    ~AVLTree();

    // Copying is disabled because the tree owns its nodes.
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    // Inserts the ID of an existing movie from MovieStore.
    // Returns false for an invalid/deleted ID or a duplicate title+year.
    bool insert(int movieId, const MovieStore& store);

    // Returns the movie ID, or -1 if the title+year combination is absent.
    // Title matching is case-insensitive.
    int search(const std::string& title, int year) const;

    // Removes the title+year entry from this index, not from MovieStore.
    bool remove(const std::string& title, int year);

    int size() const;
    int height() const;
    bool isEmpty() const;
    bool isBalanced() const;

    void printInOrder(const MovieStore& store) const;
    void clear();
};

#endif
