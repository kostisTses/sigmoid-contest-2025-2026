#include <catch2/catch_test_macros.hpp>
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <Unchained.h>   

namespace {

// counts exact matches in a range
template <typename K, typename V>
std::vector<V> collect_values_for_key(typename Unchained<K, V>::NodeRange r, const K& key) {
    std::vector<V> out;
    const auto* begin = r.first;
    const auto* end   = r.second;
    if (!begin && !end) return out;

    for (auto* cur = begin; cur != end; ++cur) {
        if (cur->key == key) out.push_back(cur->value);
    }
    return out;
}

template <typename T>
void sort_vec(std::vector<T>& v) {
    std::sort(v.begin(), v.end());
}

} 

TEST_CASE("Unchained: empty build", "[unchained]") {
    using K = int;
    using V = std::size_t;
    std::vector<std::pair<K, V>> input;
    auto ht = Unchained<K, V>::build(input);

    REQUIRE(ht.find(0) == nullptr);

    auto [b, e] = ht.bucket_range(0);
    REQUIRE(b == nullptr);
    REQUIRE(e == nullptr);
}

TEST_CASE("Unchained: single element", "[unchained]") {
    using K = int;
    using V = std::size_t;
    std::vector<std::pair<K, V>> input{{42, 7}};
    auto ht = Unchained<K, V>::build(input);

    REQUIRE(ht.find(42) != nullptr);
    REQUIRE(*ht.find(42) == 7);

    REQUIRE(ht.find(41) == nullptr);
    REQUIRE(ht.find(43) == nullptr);

    auto r = ht.bucket_range(42);
    auto vals = collect_values_for_key<K, V>(r, 42);
    REQUIRE(vals.size() == 1);
    REQUIRE(vals[0] == 7);
}

TEST_CASE("Unchained: many unique keys, correctness of find()", "[unchained]") {
    using K = int;
    using V = std::size_t;
    constexpr int N = 5000;
    std::vector<std::pair<K, V>> input;
    input.reserve(N);

    for (int i = 0; i < N; ++i) {
        input.emplace_back(i, static_cast<V>(i * 10ull));
    }

    auto ht = Unchained<K, V>::build(input);

    // all keys must be found
    for (int i = 0; i < N; ++i) {
        const V* v = ht.find(i);
        REQUIRE(v != nullptr);
        REQUIRE(*v == static_cast<V>(i * 10ull));
    }

    // some keys must not be found
    REQUIRE(ht.find(-1) == nullptr);
    REQUIRE(ht.find(N) == nullptr);
    REQUIRE(ht.find(N + 12345) == nullptr);
}

TEST_CASE("Unchained: duplicates, bucket_range returns candidate bucket and caller filters exact matches", "[unchained]") {
    using K = int;
    using V = std::size_t;

    std::vector<std::pair<K, V>> input{
        {7,  100},
        {7,  101},
        {7,  102},
        {1,  200},
        {2,  300},
        {7,  103},
        {3,  400},
    };

    auto ht = Unchained<K, V>::build(input);
    const V* v = ht.find(7);
    REQUIRE(v != nullptr);
    REQUIRE((*v == 100 || *v == 101 || *v == 102 || *v == 103));

    // we should see all 4 values
    auto r = ht.bucket_range(7);
    auto vals = collect_values_for_key<K, V>(r, 7);
    sort_vec(vals);
    std::vector<V> expected{100, 101, 102, 103};
    REQUIRE(vals == expected);
    REQUIRE(ht.find(999) == nullptr);
    auto r2 = ht.bucket_range(999);
    auto vals2 = collect_values_for_key<K, V>(r2, 999);
    REQUIRE(vals2.empty());
}

TEST_CASE("Unchained: negative and mixed keys", "[unchained]") {
    using K = int;
    using V = std::size_t;

    std::vector<std::pair<K, V>> input{
        {-10, 1}, {-5, 2}, {-1, 3}, {0, 4}, {1, 5}, {5, 6}, {10, 7},
        {-10, 8}, // duplicate negative key
    };

    auto ht = Unchained<K, V>::build(input);

    // present
    REQUIRE(ht.find(-10) != nullptr);
    REQUIRE(ht.find(10) != nullptr);

    // absent
    REQUIRE(ht.find(-11) == nullptr);
    REQUIRE(ht.find(11) == nullptr);

    // duplicates for -10
    auto r = ht.bucket_range(-10);
    auto vals = collect_values_for_key<K, V>(r, -10);
    sort_vec(vals);
    REQUIRE(vals == std::vector<V>({1, 8}));
}

TEST_CASE("Unchained: works for non-integral keys (std::string)", "[unchained]") {
    using K = std::string;
    using V = std::size_t;

    std::vector<std::pair<K, V>> input{
        {"alpha", 10},
        {"beta",  20},
        {"gamma", 30},
        {"alpha", 40}, // duplicate key
    };

    auto ht = Unchained<K, V>::build(input);

    REQUIRE(ht.find("beta") != nullptr);
    REQUIRE(*ht.find("beta") == 20);

    REQUIRE(ht.find("does-not-exist") == nullptr);

    auto r = ht.bucket_range("alpha");
    auto vals = collect_values_for_key<K, V>(r, std::string("alpha"));
    sort_vec(vals);
    REQUIRE(vals == std::vector<V>({10, 40}));
}

TEST_CASE("Unchained: bucket_range candidate range is safe to scan", "[unchained]") {
    using K = int;
    using V = std::size_t;
    std::vector<std::pair<K, V>> input;
    for (int i = 0; i < 2000; ++i) input.emplace_back(i, static_cast<V>(i));

    auto ht = Unchained<K, V>::build(input);
    auto [b, e] = ht.bucket_range(1234);
    REQUIRE(b != nullptr);
    REQUIRE(e != nullptr);
    REQUIRE(b <= e);
    bool found = false;
    for (auto* cur = b; cur != e; ++cur) {
        if (cur->key == 1234) found = true;
    }
    REQUIRE(found);
    auto r2 = ht.bucket_range(500000);
    auto vals = collect_values_for_key<K, V>(r2, 500000);
    REQUIRE(vals.empty());
}
