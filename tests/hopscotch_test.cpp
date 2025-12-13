#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <string>
#include "Hopscotch.h"

TEST_CASE("hs-insert-find", "[hopscotch]") {
    std::cout << "hopscotch: insert_and_find\n";
    Hopscotch<int, std::string> hash_table(16);
    REQUIRE(hash_table.find(7) == hash_table.end());
    hash_table.emplace(7, "seven");
    auto* k = hash_table.find(7);
    REQUIRE(k != hash_table.end());
    REQUIRE(*k == "seven");
}

TEST_CASE("hs-overwrite", "[hopscotch]") {
    std::cout << "hopscotch: overwrite_existing_key\n";
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 100));
    hash_table.emplace(42, 999);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 999));
}

TEST_CASE("hs-missing", "[hopscotch]") {
    std::cout << "hopscotch: missing_key_returns_nullptr\n";
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    REQUIRE(hash_table.find(2) == hash_table.end());
}

TEST_CASE("hs-overwrite-stability", "[hopscotch]") {
    std::cout << "hopscotch: no_changes_after_overwrite\n";
    Hopscotch<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    REQUIRE((hash_table.find(13) && *hash_table.find(13) == "NEW"));
    REQUIRE((hash_table.find(12) && *hash_table.find(12) == "k12"));
    REQUIRE((hash_table.find(14) && *hash_table.find(14) == "k14"));
}

TEST_CASE("hs-full-bitmap-true", "[hopscotch]") {
    std::cout << "hopscotch: full_bitmap_true\n";
    Hopscotch<int, int> hash_table(8);
    unsigned long mask_all_ones = (1UL << 3) - 1;
    REQUIRE(hash_table.full_bitmap(mask_all_ones));
    REQUIRE(hash_table.full_bitmap(mask_all_ones | (1UL << 10)));
}

TEST_CASE("hs-full-bitmap-false", "[hopscotch]") {
    std::cout << "hopscotch: full_bitmap_false\n";
    Hopscotch<int, int> hash_table(8);
    unsigned long almost_full = 0b101;
    REQUIRE(!hash_table.full_bitmap(almost_full));
    REQUIRE(!hash_table.full_bitmap(0UL));
}

TEST_CASE("hs-rehash", "[hopscotch]") {
    std::cout << "hopscotch: rehash\n";
    Hopscotch<int, std::string> hash_table(4);
    hash_table.emplace(1, "a");
    hash_table.emplace(2, "b");
    hash_table.emplace(3, "c");
    hash_table.emplace(4, "d");
    hash_table.emplace(5, "e");
    REQUIRE((hash_table.find(1) && *hash_table.find(1) == "a"));
    REQUIRE((hash_table.find(2) && *hash_table.find(2) == "b"));
    REQUIRE((hash_table.find(3) && *hash_table.find(3) == "c"));
    REQUIRE((hash_table.find(4) && *hash_table.find(4) == "d"));
    REQUIRE((hash_table.find(5) && *hash_table.find(5) == "e"));
    hash_table.emplace(2, "B");
    REQUIRE((hash_table.find(2) && *hash_table.find(2) == "B"));
}

TEST_CASE("hs-non-pow2", "[hopscotch]") {
    std::cout << "hopscotch: non_power_of_two_initial_size\n";
    Hopscotch<int, std::string> hash_table(13);
    hash_table.emplace(100, "x");
    hash_table.emplace(101, "y");
    REQUIRE((hash_table.find(100) && *hash_table.find(100) == "x"));
    REQUIRE((hash_table.find(101) && *hash_table.find(101) == "y"));
}


