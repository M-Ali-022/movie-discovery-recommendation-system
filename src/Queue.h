#ifndef QUEUE_H
#define QUEUE_H

struct QueueNode {
    int data;
    QueueNode* next;     // the node behind this one in line
    QueueNode(int value) : data(value), next(nullptr) {}
};

// FIFO queue of movie IDs, built from linked nodes.
// Used for: BFS (recommendations and shortest connection path).
class Queue {
private:
    QueueNode* front;   // next to leave
    QueueNode* rear;    // most recent to join
    int count;

public:
    Queue();
    ~Queue();
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(int value);
    bool dequeue(int& value);          // false if empty
    bool peekFront(int& value) const;
    bool isEmpty() const;
    int  size() const;
    void clear();
};

#endif
