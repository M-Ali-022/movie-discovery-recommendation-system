// Phase 1 tests: Movie, LinkedList, Stack, Queue.
#include <iostream>
#include "Movie.h"
#include "LinkedList.h"
#include "Stack.h"
#include "Queue.h"

static int passed = 0, failed = 0;

static void check(bool condition, const char* name) {
    if (condition) { passed++; std::cout << "  PASS: " << name << "\n"; }
    else           { failed++; std::cout << "  FAIL: " << name << "\n"; }
}

void testLinkedList() {
    std::cout << "LinkedList tests\n";
    LinkedList list;
    check(list.isEmpty(), "new list is empty");

    list.addToEnd(10); list.addToEnd(20); list.addToEnd(30);
    list.addToFront(5);
    check(list.size() == 4, "size is 4 after 4 adds");
    check(list.getHead()->data == 5, "addToFront puts 5 first");

    check(list.contains(20), "contains finds 20");
    check(!list.contains(99), "contains rejects 99");

    check(!list.addUnique(20), "addUnique rejects duplicate");
    check(list.addUnique(40), "addUnique accepts new value");

    check(list.remove(5), "remove first node");
    check(list.getHead()->data == 10, "head moved to 10");
    check(list.remove(40), "remove last node");
    check(list.remove(20), "remove middle node");
    check(!list.remove(99), "remove missing value returns false");
    check(list.size() == 2, "size is 2 now");

    list.addToEnd(50);   // tail must still be valid after removing the old tail
    check(list.contains(50) && list.size() == 3, "add after removing tail works");
    list.print();
}

void testStack() {
    std::cout << "Stack tests\n";
    Stack s;
    int v;
    check(s.isEmpty(), "new stack is empty");
    check(!s.pop(v), "pop on empty returns false");

    s.push(1); s.push(2); s.push(3);
    check(s.size() == 3, "size is 3");
    check(s.peek(v) && v == 3, "peek shows 3");
    check(s.pop(v) && v == 3, "pop returns 3 (LIFO)");
    check(s.pop(v) && v == 2, "pop returns 2");
    check(s.pop(v) && v == 1, "pop returns 1");
    check(s.isEmpty(), "stack empty again");
}

void testQueue() {
    std::cout << "Queue tests\n";
    Queue q;
    int v;
    check(q.isEmpty(), "new queue is empty");
    check(!q.dequeue(v), "dequeue on empty returns false");

    q.enqueue(1); q.enqueue(2); q.enqueue(3);
    check(q.size() == 3, "size is 3");
    check(q.peekFront(v) && v == 1, "front is 1");
    check(q.dequeue(v) && v == 1, "dequeue returns 1 (FIFO)");
    check(q.dequeue(v) && v == 2, "dequeue returns 2");
    q.enqueue(4);
    check(q.dequeue(v) && v == 3, "dequeue returns 3");
    check(q.dequeue(v) && v == 4, "dequeue returns 4");
    check(q.isEmpty(), "queue empty again");
    q.enqueue(7);   // rear must be reset correctly after emptying
    check(q.dequeue(v) && v == 7, "queue reusable after becoming empty");
}

void testMovie() {
    std::cout << "Movie tests\n";
    Movie m;
    m.id = 0;
    m.title = "Avatar";
    m.year = 2009;
    m.rating = 7.9;
    m.director = "James Cameron";

    check(m.addActor("CCH Pounder"), "addActor works");
    check(!m.addActor("cch pounder"), "duplicate actor (different case) rejected");
    check(!m.addActor(""), "empty actor rejected");
    m.addActor("Joel David Moore");
    m.addActor("Wes Studi");
    check(!m.addActor("Extra Person"), "4th actor rejected (limit 3)");

    check(m.addGenre("Action"), "addGenre works");
    m.addGenre("Sci-Fi");
    check(m.hasGenre("sci-fi"), "hasGenre is case-insensitive");
    check(!m.hasGenre("Comedy"), "hasGenre rejects missing genre");
    check(m.hasActor("WES STUDI"), "hasActor is case-insensitive");

    m.displaySummary();
    m.displayDetails();

    Movie blank;   // all fields missing
    blank.title = "Mystery Film";
    blank.displaySummary();
}

int main() {
    testLinkedList();
    testStack();
    testQueue();
    testMovie();
    std::cout << "\nResult: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
