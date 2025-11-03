#include <iostream>
#include <vector>
#include <functional>
#include <utility>

template <typename K, typename V>
class RobinHood {
public:
    RobinHood(size_t initial_size = 32) : capacity(next_pow2(initial_size)), size(0), table(next_pow2(initial_size)) {}

    void insert(const K& key,const V& value) {

        // if key already exists
        if (auto* existing = find(key); existing != nullptr) { *existing = value; return;}

        if (static_cast<double>(size) / capacity >= max_load) rehash();

        size_t index = hash(key);
        Entry new_entry{key, value, false, 0};

        while (true) {
            if (table[index].empty) {
                table[index] = std::move(new_entry);
                size++;
                return;
            }

            if (new_entry.psl > table[index].psl) {
                std::swap(new_entry, table[index]);
            }

            index = (index + 1) & (capacity - 1);
            new_entry.psl++;
        }
    }
    V* find(const K& key) {
        size_t index = hash(key);
        size_t current_psl = 0;
        for (size_t i = 0 ; i < capacity ; i++){
            if (table[index].empty || table[index].psl < current_psl) return nullptr;

            if (table[index].key == key) return &table[index].value;

            index = (index + 1) & (capacity - 1);
            current_psl++;
        }
        return nullptr;
    }
    
    V* end() {return nullptr;}

private:
    struct Entry {
        K key;
        V value;
        bool empty = true;
        size_t psl = 0;  
    };

    size_t capacity;
    size_t size = 0;  
    std::vector<Entry> table;
    double max_load = 0.75;

inline size_t hash(const K& key) const {
    size_t h = std::hash<K>{}(key);
    h *= 0x9e3779b97f4a7c15ULL;
    return h & (capacity - 1);
}

    void rehash() {
        size_t new_capacity = capacity * 2;
        std::vector<Entry> old_table = std::move(table);
        size_t old_capacity = capacity;
        
        table = std::vector<Entry>(new_capacity);
        capacity = new_capacity;
        size = 0;  
        
        for (size_t i = 0; i < old_capacity; i++) {
            if (!old_table[i].empty) {
                insert(old_table[i].key, old_table[i].value);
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
