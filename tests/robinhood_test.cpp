#include <cassert>
#include <iostream>
#include <string>
#include "RobinHood.h"

static void test_insert_and_find_single() {
    std::cout << "robinhood: insert_and_find_single\n";
    RobinHood<int, std::string> hash_table(16);
    assert(hash_table.find(7) == hash_table.end());
    hash_table.emplace(7, std::string("seven"));
    auto* v = hash_table.find(7);
    assert(v != hash_table.end());
    assert(*v == "seven");
}

static void test_update_existing_key() {
    std::cout << "robinhood: update_existing_key\n";
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    assert(hash_table.find(42) && *hash_table.find(42) == 100);
    hash_table.emplace(42, 999);
    assert(hash_table.find(42) && *hash_table.find(42) == 999);
}

static void test_missing_key_returns_nullptr() {
    std::cout << "robinhood: missing_key_returns_nullptr\n";
    RobinHood<int, int> hash_table(16);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    assert(hash_table.find(2) == hash_table.end());
}

static void test_no_changes_after_overwrite() {
    std::cout << "robinhood: no_changes_after_overwrite\n";
    RobinHood<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    assert(hash_table.find(13) && *hash_table.find(13) == "NEW");
    assert(hash_table.find(12) && *hash_table.find(12) == "k12");
    assert(hash_table.find(14) && *hash_table.find(14) == "k14");
}

static void test_few_inserts_all_readable() {
    std::cout << "robinhood: few_inserts_all_readable\n";
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(10, 100);
    hash_table.emplace(11, 121);
    hash_table.emplace(20, 400);
    hash_table.emplace(21, 441);
    hash_table.emplace(30, 900);
    assert(hash_table.find(10) && *hash_table.find(10) == 100);
    assert(hash_table.find(11) && *hash_table.find(11) == 121);
    assert(hash_table.find(20) && *hash_table.find(20) == 400);
    assert(hash_table.find(21) && *hash_table.find(21) == 441);
    assert(hash_table.find(30) && *hash_table.find(30) == 900);
}

int main() {
    test_insert_and_find_single();
    test_update_existing_key();
    test_missing_key_returns_nullptr();
    test_no_changes_after_overwrite();
    test_few_inserts_all_readable();
    std::cout << "robinhood tests passed\n";
    return 0;
}
