#include <iostream>
#include <vector>
#include <functional>

template <typename K, typename V>
class RobinHood {
public:
    RobinHood(size_t initial_size = 8) : capacity(initial_size), size(0), table(initial_size) {}

    void insert(K& key, V& value) {
        if (size == capacity) rehash() ;
        
        size_t index = hash(key);
        Entry new_entry{key, value, false, 0};

        while (true){

            if (table[index].empty) {
                table[index] = new_entry;
                size++;
                return;
            }
            
            if (new_entry.psl > table[index].psl) {
                std::swap(new_entry, table[index]);
            }

            index = (index + 1) % capacity;
            new_entry.psl++;
        }
    }
    V* find(const K& key) {
        size_t index = hash(key);
        size_t current_psl = 0;
        while (!table[index].empty && current_psl <= table[index].psl) {
            if (table[index].key == key) return &table[index].value;
            index = (index + 1) % capacity;  
            current_psl++;
        }
        return nullptr;
    }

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

    size_t hash(K key){return std::hash<K>{}(key) % capacity;}

    void rehash() {
        size_t new_capacity = capacity * 2;
        std::vector<Entry> new_table(new_capacity);
        size_t old_capacity = capacity;
        
        std::vector<Entry> old_table = table;
        
        table = new_table;
        capacity = new_capacity;
        size = 0;  
        
        for (size_t i = 0; i < old_capacity; i++) {
            if (!old_table[i].empty) {
                insert(old_table[i].key, old_table[i].value);
            }
        }
    }

};