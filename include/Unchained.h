#include <cstdint>
#include <iostream>
#include <vector>
#include <functional>
#include <utility>
#include <cmath>

template <typename K, typename V>
class Unchained {
public:
    Unchained() = default;

    struct Node {
        K key;
        V value;              // rowId (size_t)
        std::uint64_t hash;
    };
    using NodeRange = std::pair<const Node*, const Node*>;

    static Unchained build(const std::vector<std::pair<K, V>>& input) {
        Unchained table;

        const std::size_t n = input.size();
        if (n == 0) {
            return table; // empty
        }

        const std::size_t target_bucket_size = 8;
        std::size_t slots = 1;
        while (slots < (n / target_bucket_size) && slots < (1ull << 20)) {
            slots <<= 1; // grow by powers of two
        }
        if (slots == 0) slots = 1; // just in case

        // Number of prefix bits = log2(slots)
        std::size_t prefix_bits = 0;
        while ((1ull << prefix_bits) < slots) {
            ++prefix_bits;
        }
        table.shift = 64 - prefix_bits;

        // Materialize all nodes with hashes
        std::vector<Node> tmp;
        tmp.reserve(n);

        std::hash<K> hasher;

        for (const auto& kv : input) {
            Node node;
            node.key = kv.first;
            node.value = kv.second;
            node.hash = H(node.key);  
            tmp.push_back(node);
        }


        // Count how many elements go to each slot
        std::vector<std::size_t> counts(slots, 0);
        for (const Node& node : tmp) {
            std::size_t slot = node.hash >> table.shift;
            if (slot >= slots) slot = slots - 1; // safety
            counts[slot]++;
        }

        // Prefix sums -> starting offset of each slot in nodes
        std::vector<std::size_t> offsets(slots + 1, 0);
        for (std::size_t i = 0; i < slots; ++i) {
            offsets[i + 1] = offsets[i] + counts[i];
        }

        table.nodes.resize(n);

        // track current write index per slot
        std::vector<std::size_t> current = offsets;

        // Build Bloom filters per slot
        std::vector<std::uint16_t> filters(slots, 0);

        // Place nodes into the final array grouped by slot
        for (const Node& node : tmp) {
            std::size_t slot = node.hash >> table.shift;
            if (slot >= slots) slot = slots - 1; // safety

            std::size_t pos = current[slot]++;
            table.nodes[pos] = node;

            // update filter 
            filters[slot] = static_cast<std::uint16_t>(filters[slot] | makeTag(node.hash));
        }


        // Build directory entries
        table.directory_.resize(slots + 1);

        Node* base = table.nodes.data();

        for (std::size_t slot = 0; slot < slots; ++slot) {
            Node* ptr_start = base + offsets[slot];
            std::uint16_t filter = filters[slot];
            table.directory_[slot] = Entry::make(ptr_start, filter);
        }

        // Sentinel entry for the end (slot == slots)
        Node* ptr_end = base + n;
        table.directory_[slots] = Entry::make(ptr_end, 0);

        return table;
    }

    const V* find(const K& key) const {
        if (nodes.empty()) return nullptr;

        std::uint64_t h = H(key);


        std::size_t slots = directory_.size() - 1;
        std::size_t slot = h >> shift;
        if (slot >= slots) slot = slots - 1; // safety

        const Entry& e = directory_[slot];
        std::uint16_t filter = e.filter();

        std::uint16_t tag = makeTag(h);
        if ((filter & tag) != tag) {
            return nullptr; 
        }


        // Range for this slot: [start, end)
        const Node* start = directory_[slot].pointer();
        const Node* end   = directory_[slot + 1].pointer();

        for (const Node* cur = start; cur != end; ++cur) {
            if (cur->key == key) {
                return &cur->value;
            }
        }
        return nullptr;
    }

    // return full bucket range (caller will filter by key)
    NodeRange equal_range(const K& key) const {
        if (nodes.empty()) return {nullptr, nullptr};

        std::uint64_t h = H(key);


        std::size_t slots = directory_.size() - 1;
        std::size_t slot = h >> shift;
        if (slot >= slots) slot = slots - 1; // safety

        const Entry& e = directory_[slot];
        std::uint16_t filter = e.filter();

        std::uint16_t tag = makeTag(h);
        if ((filter & tag) != tag) {
            return {nullptr, nullptr};
        }


        const Node* start = directory_[slot].pointer();
        const Node* end   = directory_[slot + 1].pointer();
        return {start, end};
    }

    V* end() { return nullptr; }

private:
    static std::uint16_t makeTag(std::uint64_t h) {
        // take 32 low bits of h and derive 4 bit positions in [0, 15]
        std::uint32_t x = static_cast<std::uint32_t>(h);

        std::uint16_t b0 =  (x      ) & 0xF;
        std::uint16_t b1 =  (x >> 4 ) & 0xF;
        std::uint16_t b2 =  (x >> 8 ) & 0xF;
        std::uint16_t b3 =  (x >> 12) & 0xF;

        std::uint16_t tag = 0;
        tag |= static_cast<std::uint16_t>(1u << b0);
        tag |= static_cast<std::uint16_t>(1u << b1);
        tag |= static_cast<std::uint16_t>(1u << b2);
        tag |= static_cast<std::uint16_t>(1u << b3);

        return tag;
    }

    static std::uint64_t fibonacci_hash(std::uint64_t x) {
        // Standard 64-bit Fibonacci / multiplicative hashing constant
        constexpr std::uint64_t A = 11400714819323198485ull;
        return x * A;
    }

    static std::uint64_t H(const K& key) {
        if constexpr (std::is_integral_v<K>) {
            // For integer keys, use the value directly
            std::uint64_t x = static_cast<std::uint64_t>(key);
            return fibonacci_hash(x);
        } else {
            // Fallback: hash to size_t first, then apply Fibonacci
            std::uint64_t x = static_cast<std::uint64_t>(std::hash<K>{}(key));
            return fibonacci_hash(x);
        }
    }


    struct Entry {
        std::uint64_t raw;

        Node* pointer() const {
            return reinterpret_cast<Node*>(raw >> 16);
        }

        std::uint16_t filter() const {
            return static_cast<std::uint16_t>(raw);
        }

        static Entry make(Node* ptr, std::uint16_t filter) {
            Entry e;
            e.raw = (std::uint64_t(ptr) << 16) | filter;
            return e;
        }
    };

    std::vector<Node>  nodes;
    std::vector<Entry> directory_;
    std::uint64_t      shift = 0;
};
