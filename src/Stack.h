#ifndef STACK_H
#define STACK_H

struct StackNode {
    int data;
    StackNode* next;     // the node underneath this one
    StackNode(int value) : data(value), next(nullptr) {}
};

// LIFO stack of movie IDs, built from linked nodes (no fixed size limit).
// Used for: recently viewed movies, iterative DFS.
class Stack {
private:
    StackNode* top;
    int count;

public:
    Stack();
    ~Stack();
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(int value);
    bool pop(int& value);          // false if empty; otherwise value = removed item
    bool peek(int& value) const;   // look at top without removing
    bool isEmpty() const;
    int  size() const;
    void clear();

    // Read-only traversal from top to bottom (for displaying history).
    const StackNode* getTop() const;
};

#endif
