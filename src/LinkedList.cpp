#include "LinkedList.h"
#include <iostream>

LinkedList::LinkedList() : head(nullptr), tail(nullptr), count(0) {}

LinkedList::~LinkedList() {
    clear();
}

// New box becomes the first one.
void LinkedList::addToFront(int value) {
    ListNode* node = new ListNode(value);
    node->next = head;
    head = node;
    if (tail == nullptr) tail = node;   // list was empty
    count++;
}

// New box goes after the current last box.
void LinkedList::addToEnd(int value) {
    ListNode* node = new ListNode(value);
    if (head == nullptr) {              // empty list
        head = node;
        tail = node;
    } else {
        tail->next = node;
        tail = node;
    }
    count++;
}

bool LinkedList::addUnique(int value) {
    if (contains(value)) return false;
    addToEnd(value);
    return true;
}

bool LinkedList::contains(int value) const {
    for (ListNode* current = head; current != nullptr; current = current->next) {
        if (current->data == value) return true;
    }
    return false;
}

// Walk the list while remembering the box BEFORE the current one (prev),
// so we can "skip over" the box we want to delete.
bool LinkedList::remove(int value) {
    ListNode* prev = nullptr;
    ListNode* current = head;

    while (current != nullptr && current->data != value) {
        prev = current;
        current = current->next;
    }
    if (current == nullptr) return false;    // not found

    if (prev == nullptr) head = current->next;     // deleting the first box
    else                 prev->next = current->next;

    if (current == tail) tail = prev;              // deleting the last box
    delete current;
    count--;
    return true;
}

void LinkedList::clear() {
    while (head != nullptr) {
        ListNode* next = head->next;   // save before deleting
        delete head;
        head = next;
    }
    tail = nullptr;
    count = 0;
}

int LinkedList::size() const { return count; }
bool LinkedList::isEmpty() const { return count == 0; }
const ListNode* LinkedList::getHead() const { return head; }

void LinkedList::print() const {
    if (head == nullptr) { std::cout << "[empty]\n"; return; }
    std::cout << "[";
    for (ListNode* n = head; n != nullptr; n = n->next) {
        std::cout << n->data;
        if (n->next != nullptr) std::cout << " -> ";
    }
    std::cout << "]\n";
}
