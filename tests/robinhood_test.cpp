#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <string>
#include "RobinHood.h"

TEST_CASE("rh-insert-find", "[robinhood]") {
    std::cout << "robinhood: insert_and_find_single\n";
    RobinHood<int, std::string> hash_table(16);
    REQUIRE(hash_table.find(7) == hash_table.end());
    hash_table.emplace(7, std::string("seven"));
    auto* v = hash_table.find(7);
    REQUIRE(v != hash_table.end());
    REQUIRE(*v == "seven");
}

TEST_CASE("rh-overwrite", "[robinhood]") {
    std::cout << "robinhood: update_existing_key\n";
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 100));
    hash_table.emplace(42, 999);
    REQUIRE((hash_table.find(42) && *hash_table.find(42) == 999));
}

TEST_CASE("rh-missing", "[robinhood]") {
    std::cout << "robinhood: missing_key_returns_nullptr\n";
    RobinHood<int, int> hash_table(16);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    REQUIRE(hash_table.find(2) == hash_table.end());
}

TEST_CASE("rh-overwrite-stability", "[robinhood]") {
    std::cout << "robinhood: no_changes_after_overwrite\n";
    RobinHood<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    REQUIRE((hash_table.find(13) && *hash_table.find(13) == "NEW"));
    REQUIRE((hash_table.find(12) && *hash_table.find(12) == "k12"));
    REQUIRE((hash_table.find(14) && *hash_table.find(14) == "k14"));
}

TEST_CASE("rh-readability", "[robinhood]") {
    std::cout << "robinhood: few_inserts_all_readable\n";
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(10, 100);
    hash_table.emplace(11, 121);
    hash_table.emplace(20, 400);
    hash_table.emplace(21, 441);
    hash_table.emplace(30, 900);
    REQUIRE((hash_table.find(10) && *hash_table.find(10) == 100));
    REQUIRE((hash_table.find(11) && *hash_table.find(11) == 121));
    REQUIRE((hash_table.find(20) && *hash_table.find(20) == 400));
    REQUIRE((hash_table.find(21) && *hash_table.find(21) == 441));
    REQUIRE((hash_table.find(30) && *hash_table.find(30) == 900));
}


