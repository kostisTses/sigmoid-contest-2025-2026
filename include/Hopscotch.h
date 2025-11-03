#include <iostream>
#include <cmath>
#include <vector>

template <typename K , typename V> 
class Hopscotch{
    public:

    Hopscotch(size_t initial_size = 16)
        : capacity(next_pow2(initial_size))
        , size(0)
        , max_load(0.8)
        , table(next_pow2(initial_size))
        , hop_info(next_pow2(initial_size), 0)
        , H(static_cast<size_t>(std::log2(next_pow2(initial_size)))){}

    void insert(const K& key,const V& value){

        // if key already exists
        if (auto* existing = find(key); existing != nullptr) { *existing = value; return;}

        if (static_cast<double>(size) / capacity >= max_load) { rehash(); insert(key, value); return; }

        size_t index = hash(key);
        size_t homeBucket = index;
        size_t count = 0;

        Entry new_entry{key , value , false};

        if (full_bitmap(hop_info[homeBucket])) { rehash(); insert(key, value); return;}

        while(!table[index].empty){ index = (index + 1) & (capacity - 1); count++;} //find empty slot with linear probing

        if (count < H){ //in the neighbourhood
            hop_info[homeBucket] = (1UL << count) | hop_info[homeBucket];
            table[index] = new_entry;
            size++;
            return;
        }

        size_t emptySlot = index; //j
        size_t idealBucket_Y;
        bool swapped;
        while(true){
            if ( ((emptySlot - homeBucket) & (capacity - 1)) < H ) {
                hop_info[homeBucket] = (1UL << (((emptySlot - homeBucket) & (capacity - 1)))) | hop_info[homeBucket];
                table[emptySlot] = new_entry;
                size++;
                return;
            }
            index = (emptySlot - (H - 1)) & (capacity - 1);
            count = 0;
            swapped = false;
            while (count < H - 1){  //from [j-(H-1) , j - 1]

                idealBucket_Y = hash(table[index].key);

                if (((emptySlot - idealBucket_Y) & (capacity - 1)) < H){
                    std::swap(table[index] , table[emptySlot]);
                    hop_info[idealBucket_Y] = (1UL << (((emptySlot - idealBucket_Y) & (capacity - 1)))) | hop_info[idealBucket_Y];  // add new element to bitmap
                    hop_info[idealBucket_Y] = ~(1UL << (((index - idealBucket_Y) & (capacity - 1)))) & hop_info[idealBucket_Y];     // remove old element from bitmap
                    emptySlot = index;
                    index = (emptySlot - (H - 1)) & (capacity - 1);
                    count = 0;
                    swapped = true;
                    break;
                }
                index = (index + 1) & (capacity - 1);
                count++;
            }
            if (!swapped) { rehash(); insert(key, value); return; }
        }           
    }

    V* find(const K& key) {
        size_t home = hash(key);
        unsigned long tmp = 1UL;
        size_t index = home;
        size_t count = 0;

        if (hop_info[home] == 0UL) return nullptr;

        while (count < H){
            if ((hop_info[home] & tmp) != 0 && table[index].key == key) return &table[index].value;
            tmp = tmp << 1;
            index = (index + 1) & (capacity - 1);
            count++;
        }
        return nullptr;
    }

    bool full_bitmap (unsigned long num){
        unsigned long tmp = (1UL << H) - 1; //e.g with H = 4,  1 = 00001 => 10000 => 01111
        return (num & tmp) == tmp;          //1111 & 1111 = Full, but for example 1011 & 1111 != 1111 so not full 
    }
    
    V* end() {return nullptr;}

    private:

    struct Entry {
        K key;
        V value;
        bool empty = true;
    };

    size_t capacity;
    size_t size = 0;  
    double max_load = 0.8;

    std::vector<Entry> table;
    std::vector<unsigned long> hop_info;
    size_t H;

    size_t hash(K key){return std::hash<K>{}(key) & (capacity - 1);}

    void rehash() {
        size_t new_capacity = capacity * 2;
        std::vector<Entry> old_table = std::move(table);
        size_t old_capacity = capacity;
        
        table = std::vector<Entry>(new_capacity);
        capacity = new_capacity;
        H = static_cast<size_t>(std::log2(next_pow2(new_capacity))); // update neighbourhood size
        size = 0;  
        hop_info.assign(new_capacity, 0UL);
        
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