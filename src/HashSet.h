#pragma once
#include <vector>
#include <functional>

template <typename T>
class HashSet
{
private:
    struct Node
    {
        T value;
        Node *next;
        Node(T val) : value(val), next(nullptr) {}
    };

    std::vector<Node *> buckets;
    int _size;
    int capacity;

    int hashIndex(const T &val) const
    {
        return std::hash<T>{}(val) % capacity;
    }

public:                             
    HashSet(int cap = 16);
    ~HashSet();
    void insert(const T &val);
    bool contains(const T &val) const;
    void remove(const T &val);
    int size() const;
    bool empty() const;
    std::vector<T> toVector() const;
};

template<typename T>
HashSet<T>::HashSet(int cap) : capacity(cap), _size(0) {
    buckets.resize(capacity, nullptr);
}

template <typename T>
HashSet<T>::~HashSet() {
    for (int i = 0 ; i < capacity; i++) {
        Node* curr = buckets[i];
        while(curr != nullptr) {
            Node* next = curr->next;
            delete curr;
            curr = next;
        }
    }
}

template <typename T>
void HashSet<T>::insert(const T& val) {
    if (contains(val)) return;        // es un SET, no duplicados
    int idx = hashIndex(val);
    Node* newNode = new Node(val);
    newNode->next = buckets[idx];     // apunta al que estaba antes
    buckets[idx] = newNode;           // el nuevo es el primero del bucket
    _size++;
}

template <typename T>
bool HashSet<T>::contains(const T& val) const {
    int idx = hashIndex(val);
    Node* curr = buckets[idx];
    while (curr != nullptr) {
        if (curr->value == val) return true;
        curr = curr->next;
    }
    return false;
}

template <typename T>
void HashSet<T>::remove(const T& val) {
    int idx = hashIndex(val);
    Node* curr = buckets[idx];
    Node* prev = nullptr;

    while (curr != nullptr) {
        if (curr->value == val) {
            if (prev == nullptr)
                buckets[idx] = curr->next; // era el primero del bucket
            else
                prev->next = curr->next;   // reencadena saltando curr
            delete curr;
            _size--;
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

template <typename T>
int HashSet<T>::size() const { return _size; }

template <typename T>
bool HashSet<T>::empty() const { return _size == 0; }

template <typename T>
std::vector<T> HashSet<T>::toVector() const {
    std::vector<T> result;
    for (int i = 0; i < capacity; i++) {
        Node* curr = buckets[i];
        while (curr != nullptr) {
            result.push_back(curr->value);
            curr = curr->next;
        }
    }
    return result;
}

