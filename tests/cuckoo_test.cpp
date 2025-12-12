#include <cassert>
#include <iostream>
#include <string>
#include "Cuckoo.h"

static void test_insert_and_find() {
    std::cout << "cuckoo: insert_and_find\n";
    Cuckoo<int, std::string> hash_table(16);
    assert(hash_table.find(1) == hash_table.end());
    hash_table.emplace(1, "one");
    auto* found = hash_table.find(1);
    assert(found != hash_table.end());
    assert(*found == std::string("one"));
}

static void test_overwrite() {
    std::cout << "cuckoo: overwrite\n";
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(42, 7);
    assert(hash_table.find(42) && *hash_table.find(42) == 7);
    hash_table.emplace(42, 99);
    assert(hash_table.find(42) && *hash_table.find(42) == 99);
}

static void test_missing_key() {
    std::cout << "cuckoo: missing_key\n";
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(1, 10);
    assert(hash_table.find(2) == hash_table.end());
}

static void test_many_inserts() {
    std::cout << "cuckoo: many_inserts\n";
    Cuckoo<int, int> hash_table(32);
    for (int k = 0; k < 500; ++k) hash_table.emplace(k, k * k);
    for (int k = 0; k < 500; ++k) {
        auto* v = hash_table.find(k);
        assert(v != hash_table.end());
        assert(*v == k * k);
    }
}

static void test_rehash() {
    std::cout << "cuckoo: rehash\n";
    Cuckoo<int, int> hash_table(4);
    for (int k = 0; k < 400; ++k) hash_table.emplace(k, k + 1);
    for (int k = 0; k < 400; ++k) {
        auto* v = hash_table.find(k);
        assert(v != hash_table.end());
        assert(*v == k + 1);
    }
}

static void test_no_changes_after_overwrite() {
    std::cout << "cuckoo: no_changes_after_overwrite\n";
    Cuckoo<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    assert(hash_table.find(13) && *hash_table.find(13) == "NEW");
    assert(hash_table.find(12) && *hash_table.find(12) == "k12");
    assert(hash_table.find(14) && *hash_table.find(14) == "k14");
}

int main() {
    test_insert_and_find();
    test_overwrite();
    test_missing_key();
    test_many_inserts();
    test_rehash();
    test_no_changes_after_overwrite();
    std::cout << "cuckoo tests passed\n";
    return 0;
}
