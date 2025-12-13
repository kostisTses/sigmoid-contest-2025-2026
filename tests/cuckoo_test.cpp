#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <string>
#include "Cuckoo.h"

TEST_CASE("ck-insert-find", "[cuckoo]") {
    std::cout << "cuckoo: insert_and_find\n";
    Cuckoo<int, std::string> hash_table(16);
    REQUIRE(hash_table.find(1) == hash_table.end());
    hash_table.emplace(1, "one");
    auto* found = hash_table.find(1);
    REQUIRE(found != hash_table.end());
    REQUIRE(*found == std::string("one"));
}

TEST_CASE("ck-overwrite", "[cuckoo]") {
    std::cout << "cuckoo: overwrite\n";
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(42, 7);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 7));
    hash_table.emplace(42, 99);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 99));
}

TEST_CASE("ck-missing", "[cuckoo]") {
    std::cout << "cuckoo: missing_key\n";
    Cuckoo<int, int> hash_table(8);
    hash_table.emplace(1, 10);
    REQUIRE(hash_table.find(2) == hash_table.end());
}

TEST_CASE("ck-many-inserts", "[cuckoo]") {
    std::cout << "cuckoo: many_inserts\n";
    Cuckoo<int, int> hash_table(32);
    for (int k = 0; k < 500; ++k) hash_table.emplace(k, k * k);
    for (int k = 0; k < 500; ++k) {
        auto* v = hash_table.find(k);
        REQUIRE(v != hash_table.end());
        REQUIRE(*v == k * k);
    }
}

TEST_CASE("ck-rehash", "[cuckoo]") {
    std::cout << "cuckoo: rehash\n";
    Cuckoo<int, int> hash_table(4);
    for (int k = 0; k < 400; ++k) hash_table.emplace(k, k + 1);
    for (int k = 0; k < 400; ++k) {
        auto* v = hash_table.find(k);
        REQUIRE(v != hash_table.end());
        REQUIRE(*v == k + 1);
    }
}

TEST_CASE("ck-overwrite-stability", "[cuckoo]") {
    std::cout << "cuckoo: no_changes_after_overwrite\n";
    Cuckoo<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    REQUIRE((hash_table.find(13) && *hash_table.find(13) == "NEW"));
    REQUIRE((hash_table.find(12) && *hash_table.find(12) == "k12"));
    REQUIRE((hash_table.find(14) && *hash_table.find(14) == "k14"));
}


