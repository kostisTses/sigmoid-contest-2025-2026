#include "robinHood.cpp"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

// Tests tailored to YOUR current RobinHood API:
// - insert(K&, V&) requires lvalue references (no temporaries)
// - find(const K&) returns V*
// - Avoid collisions to not rely on PSL bookkeeping

static void test_basic_no_collision() {
    std::cout << "Test 1: basic insert/find without collisions... ";
    RobinHood<int, int> map(8);

    int k0 = 0, v0 = 100;
    int k1 = 1, v1 = 200;
    int k2 = 2, v2 = 300;

    map.insert(k0, v0);
    map.insert(k1, v1);
    map.insert(k2, v2);

    int* p0 = map.find(k0);
    int* p1 = map.find(k1);
    int* p2 = map.find(k2);

    assert(p0 && *p0 == 100);
    assert(p1 && *p1 == 200);
    assert(p2 && *p2 == 300);
    std::cout << "OK\n";
}

static void test_not_found() {
    std::cout << "Test 2: not-found lookup... ";
    RobinHood<int, int> map(8);

    int k0 = 0, v0 = 42;
    map.insert(k0, v0);

    int k_missing = 999;
    int* pm = map.find(k_missing);
    assert(pm == nullptr);
    std::cout << "OK\n";
}

static void test_rehash_simple() {
    std::cout << "Test 3: rehash on growth (no collisions)... ";
    // Start tiny to force rehash; use keys that map to distinct buckets
    RobinHood<int, int> map(2);

    int k0 = 0, v0 = 10; // bucket 0
    int k1 = 1, v1 = 20; // bucket 1
    int k2 = 2, v2 = 30; // triggers rehash; then bucket 2 in cap=4

    map.insert(k0, v0);
    map.insert(k1, v1);
    map.insert(k2, v2);

    int* p0 = map.find(k0);
    int* p1 = map.find(k1);
    int* p2 = map.find(k2);

    assert(p0 && *p0 == 10);
    assert(p1 && *p1 == 20);
    assert(p2 && *p2 == 30);
    std::cout << "OK\n";
}

static void test_vector_value_no_collision() {
    std::cout << "Test 4: vector value type (no collisions)... ";
    RobinHood<int, std::vector<int>> map(8);

    int k0 = 0; std::vector<int> v0{1,2,3};
    int k1 = 1; std::vector<int> v1{4,5};

    map.insert(k0, v0);
    map.insert(k1, v1);

    auto* p0 = map.find(k0);
    auto* p1 = map.find(k1);

    assert(p0 && p0->size() == 3 && (*p0)[0] == 1 && (*p0)[2] == 3);
    assert(p1 && p1->size() == 2 && (*p1)[0] == 4 && (*p1)[1] == 5);
    std::cout << "OK\n";
}

static void test_with_collisions() {
    std::cout << "Test 5: collisions (same bucket chain)... ";
    // Small capacity to force collisions on modulo arithmetic
    RobinHood<int, int> map(4);

    // Choose keys that map to the same bucket when using key % capacity
    // This typically collides for ints with std::hash
    int k0 = 0,  v0 = 10;
    int k1 = 4,  v1 = 20; // 4 % 4 == 0
    int k2 = 8,  v2 = 30; // 8 % 4 == 0
    int k3 = 12, v3 = 40; // 12 % 4 == 0

    map.insert(k0, v0);
    map.insert(k1, v1);
    map.insert(k2, v2);
    map.insert(k3, v3);

    int* p0 = map.find(k0);
    int* p1 = map.find(k1);
    int* p2 = map.find(k2);
    int* p3 = map.find(k3);

    assert(p0 && *p0 == v0);
    assert(p1 && *p1 == v1);
    assert(p2 && *p2 == v2);
    assert(p3 && *p3 == v3);
    std::cout << "OK\n";
}

static void test_many_entries() {
    std::cout << "Test 6: many entries (20k inserts)... ";
    RobinHood<int, int> map(8);

    const int N = 20000;
    std::vector<int> keys(N), vals(N);
    for (int i = 0; i < N; ++i) {
        keys[i] = i;
        vals[i] = i * 7; // deterministic value
        map.insert(keys[i], vals[i]);
    }

    // Verify a sample and boundaries
    int* p_first = map.find(keys.front());
    int* p_last  = map.find(keys.back());
    assert(p_first && *p_first == vals.front());
    assert(p_last && *p_last == vals.back());

    // Sample every 997th element to keep runtime low
    for (int i = 0; i < N; i += 997) {
        int* pv = map.find(keys[i]);
        assert(pv && *pv == vals[i]);
    }
    std::cout << "OK\n";
}

int main() {
    std::cout << "\n=== RobinHood minimal compatibility tests ===\n";
    test_basic_no_collision();
    test_not_found();
    test_rehash_simple();
    test_vector_value_no_collision();
    test_with_collisions();
    test_many_entries();
    std::cout << "All tests passed.\n";
    return 0;
}
