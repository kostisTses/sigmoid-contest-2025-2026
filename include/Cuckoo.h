#include <iostream>
#include <vector>
#include <functional>
#include <utility>
#include <cmath>

template <typename K, typename V>
class Cuckoo {
public:
    Cuckoo(size_t initial_size = 32) : capacity(next_pow2(initial_size)), size0(0), size1(0) ,T0(next_pow2(initial_size)), T1(next_pow2(initial_size)) , MAX_SWITCHES(100 * std::log2(next_pow2(initial_size))) {}

    void insert(const K& key,const V& value, int on_table = 0, size_t depth = 0) { //recursive

        // if key already exists
        if (auto* existing = find(key); existing != nullptr) { *existing = value; return;}
            
        if (static_cast<double> (size0) / (capacity) > max_load || static_cast<double> (size1) / (capacity) > max_load ) {
            rehash();
            insert(key, value , 0 , 0); // resume on the larger tables
            return;
        }

        if (depth > MAX_SWITCHES){
            rehash();
            insert(key, value , 0 , 0); // resume
            return;
        }

        Entry current_entry{key, value, false};

        if (on_table == 0){
            size_t index = h0(key);
            if (T0[index].empty){
                T0[index] = current_entry;
                T0[index].empty = false;
                size0++;
                return;
            } else {
                std::swap(current_entry, T0[index]);
                insert(current_entry.key, current_entry.value, 1, depth + 1);
            }
        } else {
            size_t index = h1(key);
            if (T1[index].empty){
                T1[index] = current_entry;
                T1[index].empty = false;
                size1++;
                return;
            } else {
                std::swap(current_entry, T1[index]);
                insert(current_entry.key, current_entry.value, 0, depth + 1);
            }
        }
    }


    V* find(const K& key) {
        size_t index0 = h0(key);
        size_t index1 = h1(key);
        if (!T0[index0].empty && T0[index0].key == key){ // it will be in T0
            return &T0[index0].value;
        } else if (!T1[index1].empty && T1[index1].key == key){ // or in T1
            return &T1[index1].value;
        } else {                                                // or in neither
            return nullptr;
        }
    }
    
    V* end() {return nullptr;}

private:
    struct Entry {
        K key;
        V value;
        bool empty = true;
    };

    size_t capacity;
    size_t size0 = 0;  
    size_t size1 = 0;  
    std::vector<Entry> T0;
    std::vector<Entry> T1;
    size_t MAX_SWITCHES;
    double max_load = 0.7;

    size_t h0(const K& key) const {
        size_t hash = std::hash<K>{}(key);
        hash ^= (hash >> 16);
        return hash & (capacity - 1);
    }

    size_t h1(const K& key) const {
        return (std::hash<K>{}(key) * 0x9e3779b97f4a7c15ULL) & (capacity - 1);
    }

    void rehash() {
        size_t new_capacity = capacity * 2;
        std::vector<Entry> old_T0 = std::move(T0);
        std::vector<Entry> old_T1 = std::move(T1); 
        
        T0 = std::vector<Entry>(new_capacity);
        T1 = std::vector<Entry>(new_capacity);
        capacity = new_capacity;
        size0 = 0;  
        size1 = 0;  
        MAX_SWITCHES = 100 * std::log2(capacity);

        for (auto& entry : old_T0){
            if (!entry.empty){
                insert(entry.key, entry.value);
            }
        }
        for (auto& entry : old_T1){
            if (!entry.empty){
                insert(entry.key, entry.value);
            }
        }
    }

    size_t next_pow2(size_t n) {
        if (n == 0) return 1;
        n--;
        n |= n >> 1;
        n |= n >> 2;
        n |= n >> 4;
        n |= n >> 8;
        n |= n >> 16;
        n |= n >> 32;
        return n + 1;
    }
}; 
