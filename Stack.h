#ifndef STACK_H
#define STACK_H

#include <stdexcept>

template<typename T>
class Stack {
private:
    struct Node {
        T data;
        Node* next;
        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* topNode;
    int size_;

public:
    Stack() : topNode(nullptr), size_(0) {}

    ~Stack() {
        clear();
    }

    // Copy constructor
    Stack(const Stack& other) : topNode(nullptr), size_(0) {
        if (other.topNode == nullptr) return;

        // Copy nodes
        Node* current = other.topNode;
        Node** target = &topNode;

        while (current != nullptr) {
            *target = new Node(current->data);
            target = &((*target)->next);
            current = current->next;
            size_++;
        }
    }

    // Assignment operator
    Stack& operator=(const Stack& other) {
        if (this != &other) {
            clear();

            if (other.topNode != nullptr) {
                Node* current = other.topNode;
                Node** target = &topNode;

                while (current != nullptr) {
                    *target = new Node(current->data);
                    target = &((*target)->next);
                    current = current->next;
                    size_++;
                }
            }
        }
        return *this;
    }

    void push(const T& value) {
        Node* newNode = new Node(value);
        newNode->next = topNode;
        topNode = newNode;
        size_++;
    }

    void pop() {
        if (isEmpty()) {
            throw std::runtime_error("Stack underflow");
        }
        Node* temp = topNode;
        topNode = topNode->next;
        delete temp;
        size_--;
    }

    T& top() {
        if (isEmpty()) {
            throw std::runtime_error("Stack is empty");
        }
        return topNode->data;
    }

    const T& top() const {
        if (isEmpty()) {
            throw std::runtime_error("Stack is empty");
        }
        return topNode->data;
    }

    bool isEmpty() const {
        return topNode == nullptr;
    }

    int size() const {
        return size_;
    }

    void clear() {
        while (!isEmpty()) {
            pop();
        }
    }
};

#endif // STACK_H
