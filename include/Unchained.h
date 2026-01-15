#include <cstdint>
#include <iostream>
#include <vector>
#include <functional>
#include <utility>
#include <cmath>
#include <thread>
#include <algorithm>
#include <atomic>
#include <stdexcept>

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

    static Unchained build_parallel(const std::vector<std::pair<K, V>>& input, std::size_t num_threads) {
        Unchained table;
        const std::size_t n = input.size();
        if (n == 0) return table;

        // ---------- same sizing logic as your build() ----------
        const std::size_t target_bucket_size = 8;
        std::size_t slots = 1;
        while (slots < (n / target_bucket_size) && slots < (1ull << 20)) {
            slots <<= 1;
        }
        if (slots == 0) slots = 1;

        // prefix bits = log2(slots)
        std::size_t prefix_bits = 0;
        while ((1ull << prefix_bits) < slots) ++prefix_bits;

        table.shift = 64 - prefix_bits;          // slot = hash >> shift
        const std::size_t k = prefix_bits;       // slots = 2^k

        if (num_threads == 0) num_threads = 1;
        num_threads = std::min<std::size_t>(num_threads, n == 0 ? 1 : n);

        auto floor_pow2 = [](std::size_t x) {
            std::size_t p = 1;
            while ((p << 1) <= x) p <<= 1;
            return p;
        };

        // P: power-of-two partitions, not more than slots
        std::size_t P = floor_pow2(num_threads);
        if (P == 0) P = 1;
        if (P > slots) P = slots;

        std::size_t part_bits = 0;
        while ((1ull << part_bits) < P) ++part_bits;

        // ---------- chunk structures (slab-like) ----------
        struct Chunk {
            Node* data;
            std::size_t cap;
            std::size_t size;
            Chunk* next;
        };
        struct PartList {
            Chunk* head = nullptr;
            Chunk* tail = nullptr;
            std::size_t total = 0; // total tuples in this partition for this thread
        };
        struct ThreadLocal {
            std::vector<PartList> parts;
        };

        auto alloc_chunk = [](std::size_t cap) -> Chunk* {
            Chunk* c = new Chunk;
            c->data = static_cast<Node*>(::operator new(sizeof(Node) * cap));
            c->cap = cap;
            c->size = 0;
            c->next = nullptr;
            return c;
        };

        constexpr std::size_t CHUNK_CAP = 256;

        std::vector<ThreadLocal> tls(num_threads);
        for (auto& t : tls) t.parts.resize(P);

        // ---------- PHASE 1: parallel collect into thread-local partitions ----------
        auto collect_worker = [&](std::size_t tid) {
            const std::size_t begin = (n * tid) / num_threads;
            const std::size_t end   = (n * (tid + 1)) / num_threads;

            for (std::size_t i = begin; i < end; ++i) {
                Node node;
                node.key = input[i].first;
                node.value = input[i].second;
                node.hash = H(node.key);

                // partition from high bits of hash (as in the pdf)
                std::size_t p = node.hash >> (64 - part_bits);
                if (p >= P) p = P - 1;

                PartList& pl = tls[tid].parts[p];

                if (!pl.tail || pl.tail->size == pl.tail->cap) {
                    Chunk* c = alloc_chunk(CHUNK_CAP);
                    if (!pl.head) pl.head = c;
                    else pl.tail->next = c;
                    pl.tail = c;
                }

                pl.tail->data[pl.tail->size++] = node;
                pl.total++;
            }
        };

        std::vector<std::thread> threads;
        threads.reserve(num_threads);
        for (std::size_t tid = 0; tid < num_threads; ++tid) {
            threads.emplace_back(collect_worker, tid);
        }
        for (auto& th : threads) th.join();
        threads.clear();

        // ---------- compute global partition offsets (prevCount idea) ----------
        std::vector<std::size_t> part_counts(P, 0);
        for (std::size_t p = 0; p < P; ++p) {
            std::size_t sum = 0;
            for (std::size_t tid = 0; tid < num_threads; ++tid) sum += tls[tid].parts[p].total;
            part_counts[p] = sum;
        }

        std::vector<std::size_t> part_offsets(P + 1, 0);
        for (std::size_t p = 0; p < P; ++p) part_offsets[p + 1] = part_offsets[p] + part_counts[p];

        // final contiguous storage + directory
        table.nodes.resize(n);
        table.directory.resize(slots + 1);
        std::vector<std::uint16_t> filters(slots, 0);

        // ---------- PHASE 2: one worker per partition (count + prefix + scatter) ----------
        auto build_partition = [&](std::size_t p) {
            // slot range for this partition (matches the pdf formula)
            // start = (p * slots) / P, end = ((p + 1) * slots) / P
            const std::size_t start_slot = (p * slots) / P;
            const std::size_t end_slot   = ((p + 1) * slots) / P;
            const std::size_t range = end_slot - start_slot;

            // Merge chunk lists for partition p across all threads (zero copy)
            // IMPORTANT: Move ownership (detach lists) to avoid double-free during cleanup.
            Chunk* merged = nullptr;
            Chunk* merged_tail = nullptr;

            for (std::size_t tid = 0; tid < num_threads; ++tid) {
                PartList& pl = tls[tid].parts[p];
                if (!pl.head) continue;

                Chunk* h = pl.head;
                Chunk* t = pl.tail;

                // Detach from TLS (ownership transfers to this worker)
                pl.head = nullptr;
                pl.tail = nullptr;
                pl.total = 0;

                if (!merged) {
                    merged = h;
                    merged_tail = t;
                } else {
                    merged_tail->next = h;
                    merged_tail = t;
                }
            }

            // counts per slot in this partition range
            std::vector<std::size_t> counts(range, 0);

            // counting + bloom/tag
            for (Chunk* c = merged; c; c = c->next) {
                for (std::size_t i = 0; i < c->size; ++i) {
                    const Node& node = c->data[i];
                    std::size_t slot = node.hash >> table.shift;
                    if (slot >= slots) slot = slots - 1;

                    // Fail fast if mapping is wrong (never silently drop tuples)
                    if (slot < start_slot || slot >= end_slot) {
                        throw std::runtime_error("partition/slot mismatch in counting");
                    }

                    counts[slot - start_slot]++;
                    filters[slot] = static_cast<std::uint16_t>(filters[slot] | makeTag(node.hash));
                }
            }

            // prefix sums inside this partition
            std::vector<std::size_t> offsets(range + 1, 0);
            for (std::size_t i = 0; i < range; ++i) offsets[i + 1] = offsets[i] + counts[i];

            // write directory start pointers
            Node* base = table.nodes.data();
            const std::size_t base_off = part_offsets[p];

            for (std::size_t i = 0; i < range; ++i) {
                std::size_t slot = start_slot + i;
                Node* ptr_start = base + (base_off + offsets[i]);
                table.directory[slot] = Entry::make(ptr_start, filters[slot]);
            }

            // scatter tuples into final contiguous storage
            std::vector<std::size_t> current = offsets;

            for (Chunk* c = merged; c; c = c->next) {
                for (std::size_t i = 0; i < c->size; ++i) {
                    const Node& node = c->data[i];
                    std::size_t slot = node.hash >> table.shift;
                    if (slot >= slots) slot = slots - 1;

                    if (slot < start_slot || slot >= end_slot) {
                        throw std::runtime_error("partition/slot mismatch in scatter");
                    }

                    std::size_t idx = slot - start_slot;
                    std::size_t pos = base_off + current[idx]++;
                    table.nodes[pos] = node;
                }
            }

            // Free merged chunk list here (single owner)
            for (Chunk* c = merged; c;) {
                Chunk* nxt = c->next;
                ::operator delete(c->data);
                delete c;
                c = nxt;
            }
        };

        // run partition builds in parallel
        threads.reserve(num_threads);
        for (std::size_t tid = 0; tid < num_threads; ++tid) {
            threads.emplace_back([&, tid]() {
                for (std::size_t p = tid; p < P; p += num_threads) {
                    build_partition(p);
                }
            });
        }
        for (auto& th : threads) th.join();
        threads.clear();

        // last directory entry points to end of nodes
        table.directory[slots] = Entry::make(table.nodes.data() + n, 0);

        return table;
    }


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

        // prefix bits = log2(slots)
        std::size_t prefix_bits = 0;
        while ((1ull << prefix_bits) < slots) {
            ++prefix_bits;
        }
        table.shift = 64 - prefix_bits;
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

        std::vector<std::size_t> counts(slots, 0);
        for (const Node& node : tmp) {
            std::size_t slot = node.hash >> table.shift;
            if (slot >= slots) slot = slots - 1; // for safety
            counts[slot]++;
        }

        // prefix sums are starting offset of each slot in nodes
        std::vector<std::size_t> offsets(slots + 1, 0);
        for (std::size_t i = 0; i < slots; ++i) {
            offsets[i + 1] = offsets[i] + counts[i];
        }

        table.nodes.resize(n);
        std::vector<std::size_t> current = offsets;
        std::vector<std::uint16_t> filters(slots, 0);

        for (const Node& node : tmp) {
            std::size_t slot = node.hash >> table.shift;
            if (slot >= slots) slot = slots - 1;
            std::size_t pos = current[slot]++;
            table.nodes[pos] = node;
            filters[slot] = static_cast<std::uint16_t>(filters[slot] | makeTag(node.hash));
        }

        table.directory.resize(slots + 1);
        Node* base = table.nodes.data();

        for (std::size_t slot = 0; slot < slots; ++slot) {
            Node* ptr_start = base + offsets[slot];
            std::uint16_t filter = filters[slot];
            table.directory[slot] = Entry::make(ptr_start, filter);
        }

        Node* ptr_end = base + n;
        table.directory[slots] = Entry::make(ptr_end, 0);
        return table;
    }

    const V* find(const K& key) const {
        if (nodes.empty()) return nullptr;
        std::uint64_t h = H(key);
        std::size_t slots = directory.size() - 1;
        std::size_t slot = h >> shift;
        if (slot >= slots) slot = slots - 1;
        const Entry& e = directory[slot];
        std::uint16_t filter = e.filter();
        std::uint16_t tag = makeTag(h);

        if ((filter & tag) != tag) {
            return nullptr; 
        }

        const Node* start = directory[slot].pointer();
        const Node* end = directory[slot + 1].pointer();

        for (const Node* cur = start; cur != end; ++cur) {
            if (cur->key == key) {
                return &cur->value;
            }
        }
        return nullptr;
    }

    // return full bucket range 
    NodeRange bucket_range(const K& key) const {
        if (nodes.empty()) return {nullptr, nullptr};

        std::uint64_t h = H(key);
        std::size_t slots = directory.size() - 1;
        std::size_t slot = h >> shift;
        if (slot >= slots) slot = slots - 1; 
        const Entry& e = directory[slot];
        std::uint16_t filter = e.filter();
        std::uint16_t tag = makeTag(h);

        if ((filter & tag) != tag) {
            return {nullptr, nullptr};
        }

        const Node* start = directory[slot].pointer();
        const Node* end = directory[slot + 1].pointer();
        return {start, end};
    }

    V* end() { return nullptr; }

private:
    static std::uint16_t makeTag(std::uint64_t h) {
        // take 32 low bits of h and take 4 bit positions in [0, 15]
        std::uint32_t x = static_cast<std::uint32_t>(h);

        std::uint16_t b0 =  (x) & 0xF;
        std::uint16_t b1 =  (x >> 4) & 0xF;
        std::uint16_t b2 =  (x >> 8) & 0xF;
        std::uint16_t b3 =  (x >> 12) & 0xF;

        std::uint16_t tag = 0;
        tag |= static_cast<std::uint16_t>(1u << b0);
        tag |= static_cast<std::uint16_t>(1u << b1);
        tag |= static_cast<std::uint16_t>(1u << b2);
        tag |= static_cast<std::uint16_t>(1u << b3);

        return tag;
    }

    static std::uint64_t H(const K& key) {
        if constexpr (std::is_integral_v<K>) {
            std::uint64_t x = static_cast<std::uint64_t>(key);
            return x * 0x9e3779b97f4a7c15ULL;   //fibonacci
        } else {
            std::uint64_t x = static_cast<std::uint64_t>(std::hash<K>{}(key));
            return x * 0x9e3779b97f4a7c15ULL;   //fibonacci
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

    std::vector<Node> nodes;
    std::vector<Entry> directory;
    std::uint64_t shift = 0;
};
