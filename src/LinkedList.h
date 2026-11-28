#ifndef LINKEDLIST_H
#define LINKEDLIST_H

// One "box" in the chain: holds a movie ID and points to the next box.
struct ListNode {
    int data;
    ListNode* next;
    ListNode(int value) : data(value), next(nullptr) {}
};

// Singly linked list of integer movie IDs.
// Used for: actor filmographies, genre lists, watchlists, favourites.
class LinkedList {
private:
    ListNode* head;   // first box (nullptr when empty)
    ListNode* tail;   // last box, so adding at the end is O(1)
    int count;

public:
    LinkedList();
    ~LinkedList();    // frees every node (no memory leaks)

    // Copying is disabled on purpose: a copy would share the same nodes,
    // and both lists would try to delete them (double free).
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    void addToFront(int value);
    void addToEnd(int value);
    bool addUnique(int value);        // false if already present (no duplicates)
    bool contains(int value) const;   // linear search
    bool remove(int value);           // false if not found
    void clear();

    int  size() const;
    bool isEmpty() const;

    // Read-only access so other classes can walk the list:
    //   for (const ListNode* n = list.getHead(); n != nullptr; n = n->next) ...
    const ListNode* getHead() const;

    void print() const;               // debugging helper: [1 -> 2 -> 3]
};

#endif
