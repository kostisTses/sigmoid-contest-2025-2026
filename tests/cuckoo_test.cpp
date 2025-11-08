#include <string>
#include "Cuckoo.h"
#include "acutest.h"

static void test_insert_and_find(void) {
    Cuckoo<int, std::string> hash_table(16);
    TEST_CHECK(hash_table.find(1) == hash_table.end());
    hash_table.emplace(1, "one");
    TEST_CHECK(hash_table.find(1) != hash_table.end());
    TEST_CHECK(*hash_table.find(1) == std::string("one"));
}

static void test_overwrite(void) {
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(42, 7);
    TEST_CHECK(hash_table.find(42) != hash_table.end());
    TEST_CHECK(*hash_table.find(42) == 7);
    hash_table.emplace(42, 99);                 // overwrite same key
    TEST_CHECK(hash_table.find(42) != hash_table.end());
    TEST_CHECK(*hash_table.find(42) == 99);
}

static void test_missing_key(void) {
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(1, 10);
    TEST_CHECK(hash_table.find(2) == hash_table.end()); 
}

static void test_many_inserts(void) {
    Cuckoo<int, int> hash_table(32);
    for (int k = 0; k < 500; ++k) hash_table.emplace(k, k*k);
    for (int k = 0; k < 500; ++k) {
        auto* v = hash_table.find(k);
        TEST_CHECK(v != hash_table.end());
        if (v) TEST_CHECK(*v == k*k);
    }
}

static void test_rehash(void) {
    Cuckoo<int, int> hash_table(4);             // small to trigger rehashes
    for (int k = 0; k < 400; ++k) hash_table.emplace(k, k+1);
    for (int k = 0; k < 400; ++k) {
        auto* v = hash_table.find(k);
        TEST_CHECK(v != hash_table.end());
        if (v) TEST_CHECK(*v == k+1);
    }
}

static void test_overwrite_after_rehash(void) {
    Cuckoo<int, int> hash_table(4);
    for (int k = 0; k < 100; ++k) hash_table.emplace(k, k*10);
    hash_table.emplace(17, 999);                // overwrite after some rehashing
    auto* v = hash_table.find(17);
    TEST_CHECK(v != hash_table.end());
    if (v) TEST_CHECK(*v == 999);
}

static void test_no_changes_after_overwrite(void) {
    Cuckoo<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    TEST_CHECK(*hash_table.find(13) == "NEW");
    TEST_CHECK(*hash_table.find(12) == "k12");
    TEST_CHECK(*hash_table.find(14) == "k14");
}

static void test_small_stress(void) {
    Cuckoo<int, int> hash_table(8);
    for (int i = 0; i < 1000; ++i) hash_table.emplace(i, i * 3);
    for (int i = 0; i < 1000; i += 7) hash_table.emplace(i, -i);   // overwrites
    for (int i = 0; i < 1000; ++i) {
        auto* v = hash_table.find(i);
        TEST_CHECK(v != hash_table.end());
        if (v) {
            int expected = (i % 7 == 0) ? -i : i * 3;
            TEST_CHECK(*v == expected);
        }
    }
}

TEST_LIST = {
    { "insert_and_find",        test_insert_and_find },
    { "update_existing_key",    test_overwrite },
    { "missing_key",            test_missing_key },
    { "many_inserts",           test_many_inserts },
    { "rehash_preserves_pairs", test_rehash },
    { "overwrite_after_rehash", test_overwrite_after_rehash },
    { "neighbor_integrity",     test_no_changes_after_overwrite },
    { "small_stress",           test_small_stress },
    { NULL, NULL }
};
