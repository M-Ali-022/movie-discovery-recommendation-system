#include "Queue.h"

Queue::Queue() : front(nullptr), rear(nullptr), count(0) {}

Queue::~Queue() {
    clear();
}

// Join at the back of the line.
void Queue::enqueue(int value) {
    QueueNode* node = new QueueNode(value);
    if (rear == nullptr) {          // empty queue
        front = node;
        rear = node;
    } else {
        rear->next = node;
        rear = node;
    }
    count++;
}

// Leave from the front of the line.
bool Queue::dequeue(int& value) {
    if (front == nullptr) return false;
    QueueNode* old = front;
    value = old->data;
    front = old->next;
    if (front == nullptr) rear = nullptr;   // queue became empty
    delete old;
    count--;
    return true;
}

bool Queue::peekFront(int& value) const {
    if (front == nullptr) return false;
    value = front->data;
    return true;
}

bool Queue::isEmpty() const { return count == 0; }
int Queue::size() const { return count; }

void Queue::clear() {
    int ignored;
    while (dequeue(ignored)) { }
}
