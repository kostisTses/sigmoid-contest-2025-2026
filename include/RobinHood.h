#include <iostream>
#include <vector>
#include <functional>
#include <utility>

template <typename K, typename V>
class RobinHood {
public:
    RobinHood(size_t initial_size = 32) : capacity(initial_size), size(0), table(initial_size) {}

    void insert(const K& key,const V& value) {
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
    double max_load = 0.8;

    inline size_t hash(const K& key) const {
        size_t h = std::hash<K>{}(key);
        // Fibonacci hashing
        h ^= h >> 33;
        h *= 0xff51afd7ed558ccdULL;
        h ^= h >> 33;
        h *= 0xc4ceb9fe1a85ec53ULL;
        h ^= h >> 33;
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
                insert(std::move(old_table[i].key), std::move(old_table[i].value));
            }
        }
    }
}; 
