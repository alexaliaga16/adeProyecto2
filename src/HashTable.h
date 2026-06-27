#pragma once
#include <stdexcept>
#include <vector>

template <typename K, typename V>
class HashTable {
private:
    struct Node {
        K key;
        V value;
        Node* next;
        Node(K k, V v) : key(k), value(v), next(nullptr) {}
    };
    std::vector<Node*> buckets; 
    int _size;
    int capacity;

    int hashIndex(const K& key) const {
        return std::hash<K>{}(key) % capacity;
    }
public:
    HashTable(int cap = 20011);
    ~HashTable();
    void insert(const K& key, const V& value);
    bool contains(const K& key) const;
    V get(const K& key) const; //retorna el value
    void remove(const K& key);
    void update(const K& key, const V& value);
    int size() const;
    bool empty() const;
};

template <typename K, typename V>
HashTable<K, V>::HashTable(int cap) : capacity(cap) , _size(0) {
    buckets.resize(capacity, nullptr);
}
template <typename K, typename V>
HashTable<K, V>::~HashTable() {
    for (int i = 0; i < capacity; i++) {
        Node* curr = buckets[i];
        while(curr != nullptr) {
            Node* next = curr->next;
            delete curr;
            curr =next;
        }
    }
}
template <typename K, typename V>
void HashTable<K, V>::insert(const K& key, const V& value) {
    if (contains(key)) return;
    int idx = hashIndex(key);
    Node* newNode = new Node(key, value);
    newNode->next = buckets[idx];
    buckets[idx] = newNode;
    _size++;
}
template <typename K, typename V>
bool HashTable<K, V>::contains(const K& key) const {
    int idx = hashIndex(key);
    Node* curr = buckets[idx];
    while(curr != nullptr) {
        if (curr->key == key) return true;
        curr = curr->next;
    }
    return false;
}
template <typename K, typename V>
V HashTable<K, V>::get(const K& key) const{
    int idx = hashIndex(key);
    Node* curr = buckets[idx];
    while (curr != nullptr) {
        if(curr->key == key) return curr->value;
        curr = curr->next;
    }
    throw std::runtime_error("Key not found");
}
template <typename K, typename V>
void HashTable<K, V>::remove(const K& key) {
    int idx = hashIndex(key);
    Node* curr = buckets[idx];
    Node* prev = nullptr;

    while (curr != nullptr) {
        if (curr->key == key) {
            if (prev == nullptr) {
                buckets[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            _size--;
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}
template <typename K, typename V>
void HashTable<K, V>::update(const K& key, const V& value) {
    int idx = hashIndex(key);
    Node* curr = buckets[idx];
    while (curr != nullptr) {
        if (curr->key == key) {
            curr->value = value;
            return;
        }
        curr = curr->next;
    }
}
template <typename K, typename V>
int HashTable<K,V>::size() const { return _size; }
template <typename K, typename V> 
bool HashTable<K,V>::empty() const {
    return _size == 0;
}