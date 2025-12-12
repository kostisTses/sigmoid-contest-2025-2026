#include <cassert>
#include <iostream>
#include <string>
#include "Hopscotch.h"

static void test_insert_and_find() {
    std::cout << "hopscotch: insert_and_find\n";
    Hopscotch<int, std::string> hash_table(16);
    assert(hash_table.find(7) == hash_table.end());
    hash_table.emplace(7, "seven");
    auto* k = hash_table.find(7);
    assert(k != hash_table.end());
    assert(*k == "seven");
}

static void test_overwrite_existing_key() {
    std::cout << "hopscotch: overwrite_existing_key\n";
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    assert(hash_table.find(42) && *hash_table.find(42) == 100);
    hash_table.emplace(42, 999);
    assert(hash_table.find(42) && *hash_table.find(42) == 999);
}

static void test_missing_key_returns_nullptr() {
    std::cout << "hopscotch: missing_key_returns_nullptr\n";
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    assert(hash_table.find(2) == hash_table.end());
}

static void test_no_changes_after_overwrite() {
    std::cout << "hopscotch: no_changes_after_overwrite\n";
    Hopscotch<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    assert(hash_table.find(13) && *hash_table.find(13) == "NEW");
    assert(hash_table.find(12) && *hash_table.find(12) == "k12");
    assert(hash_table.find(14) && *hash_table.find(14) == "k14");
}

static void test_full_bitmap_true_when_low_H_bits_all_one() {
    std::cout << "hopscotch: full_bitmap_true\n";
    Hopscotch<int, int> hash_table(8);
    unsigned long mask_all_ones = (1UL << 3) - 1;
    assert(hash_table.full_bitmap(mask_all_ones));
    assert(hash_table.full_bitmap(mask_all_ones | (1UL << 10)));
}

static void test_full_bitmap_false_when_any_low_bit_is_zero() {
    std::cout << "hopscotch: full_bitmap_false\n";
    Hopscotch<int, int> hash_table(8);
    unsigned long almost_full = 0b101;
    assert(!hash_table.full_bitmap(almost_full));
    assert(!hash_table.full_bitmap(0UL));
}

static void test_rehash() {
    std::cout << "hopscotch: rehash\n";
    Hopscotch<int, std::string> hash_table(4);
    hash_table.emplace(1, "a");
    hash_table.emplace(2, "b");
    hash_table.emplace(3, "c");
    hash_table.emplace(4, "d");
    hash_table.emplace(5, "e");
    assert(hash_table.find(1) && *hash_table.find(1) == "a");
    assert(hash_table.find(2) && *hash_table.find(2) == "b");
    assert(hash_table.find(3) && *hash_table.find(3) == "c");
    assert(hash_table.find(4) && *hash_table.find(4) == "d");
    assert(hash_table.find(5) && *hash_table.find(5) == "e");
    hash_table.emplace(2, "B");
    assert(hash_table.find(2) && *hash_table.find(2) == "B");
}

static void test_non_power_of_two_initial_size() {
    std::cout << "hopscotch: non_power_of_two_initial_size\n";
    Hopscotch<int, std::string> hash_table(13);
    hash_table.emplace(100, "x");
    hash_table.emplace(101, "y");
    assert(hash_table.find(100) && *hash_table.find(100) == "x");
    assert(hash_table.find(101) && *hash_table.find(101) == "y");
}

int main() {
    test_insert_and_find();
    test_overwrite_existing_key();
    test_missing_key_returns_nullptr();
    test_no_changes_after_overwrite();
    test_full_bitmap_true_when_low_H_bits_all_one();
    test_full_bitmap_false_when_any_low_bit_is_zero();
    test_rehash();
    test_non_power_of_two_initial_size();
    std::cout << "hopscotch tests passed\n";
    return 0;
}
