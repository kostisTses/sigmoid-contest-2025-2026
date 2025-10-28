#include <iostream>
#include <cmath>

template <typename K , typename V> 
class Hopscotch{
    public:

    Hopscotch(size_t initial_size = 16) : capacity(initial_size), size(0), table(initial_size), H(static_cast<size_t>(std::log2(initial_size))) {}

    void insert(const K& key,const V& value){}

    V* find(const K& key) {}

    private:

    struct Entry {
        K key;
        V value;
        unsigned long bitmap = 1;
        bool empty = true;
        size_t slot;
        size_t home_slot;
    };

    size_t capacity;
    size_t size = 0;  
    std::vector<Entry> table;
    double max_load = 0.8;
    size_t H;

    size_t hash(K key){return std::hash<K>{}(key) & (capacity - 1);}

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