#ifndef QUEUE_H
#define QUEUE_H

#include <stdexcept>

template<typename T>
class Queue {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* frontNode;
    Node* rearNode;
    int size_;

public:
    Queue() : frontNode(nullptr), rearNode(nullptr), size_(0) {}

    ~Queue() {
        clear();
    }

    // Copy constructor
    Queue(const Queue& other) : frontNode(nullptr), rearNode(nullptr), size_(0) {
        if (other.frontNode == nullptr) return;

        Node* current = other.frontNode;
        while (current != nullptr) {
            enqueue(current->data);
            current = current->next;
        }
    }

    // Assignment operator
    Queue& operator=(const Queue& other) {
        if (this != &other) {
            clear();

            Node* current = other.frontNode;
            while (current != nullptr) {
                enqueue(current->data);
                current = current->next;
            }
        }
        return *this;
    }

    void enqueue(const T& value) {
        Node* newNode = new Node(value);

        if (isEmpty()) {
            frontNode = rearNode = newNode;
        } else {
            rearNode->next = newNode;
            rearNode = newNode;
        }
        size_++;
    }

    void dequeue() {
        if (isEmpty()) {
            throw std::runtime_error("Queue underflow");
        }

        Node* temp = frontNode;
        frontNode = frontNode->next;

        if (frontNode == nullptr) {
            rearNode = nullptr;
        }

        delete temp;
        size_--;
    }

    T& front() {
        if (isEmpty()) {
            throw std::runtime_error("Queue is empty");
        }
        return frontNode->data;
    }

    const T& front() const {
        if (isEmpty()) {
            throw std::runtime_error("Queue is empty");
        }
        return frontNode->data;
    }

    bool isEmpty() const {
        return frontNode == nullptr;
    }

    int size() const {
        return size_;
    }

    void clear() {
        while (!isEmpty()) {
            dequeue();
        }
    }
};

#endif // QUEUE_H
