#include "Stack.h"

Stack::Stack() : top(nullptr), count(0) {}

Stack::~Stack() {
    clear();
}

// New node goes on top; it points down to the old top.
void Stack::push(int value) {
    StackNode* node = new StackNode(value);
    node->next = top;
    top = node;
    count++;
}

bool Stack::pop(int& value) {
    if (top == nullptr) return false;   // underflow protection
    StackNode* old = top;
    value = old->data;
    top = old->next;
    delete old;
    count--;
    return true;
}

bool Stack::peek(int& value) const {
    if (top == nullptr) return false;
    value = top->data;
    return true;
}

bool Stack::isEmpty() const { return count == 0; }
int Stack::size() const { return count; }

void Stack::clear() {
    int ignored;
    while (pop(ignored)) { }   // keep popping until empty
}

const StackNode* Stack::getTop() const { return top; }
