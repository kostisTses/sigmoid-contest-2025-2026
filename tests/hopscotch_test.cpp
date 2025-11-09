#include <string>
#include "acutest.h"
#include "Hopscotch.h"  

static void test_insert_and_find(void) {
    Hopscotch<int, std::string> hash_table(16);
    TEST_CHECK(hash_table.find(7) == hash_table.end());      
    hash_table.emplace(7, "seven");
    auto* k = hash_table.find(7);
    TEST_CHECK(k != hash_table.end());
    if (k) TEST_CHECK(*k == "seven");
}


static void test_overwrite_existing_key(void) {
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    TEST_CHECK(hash_table.find(42) && *hash_table.find(42) == 100);
    hash_table.emplace(42, 999);                     
    TEST_CHECK(hash_table.find(42) && *hash_table.find(42) == 999);
}

static void test_missing_key_returns_nullptr(void) {
    Hopscotch<int, int> hash_table(8);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    TEST_CHECK(hash_table.find(2) == hash_table.end());    
}

static void test_no_changes_after_overwrite(void) {
    Hopscotch<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    TEST_CHECK(hash_table.find(13) && *hash_table.find(13) == "NEW");
    TEST_CHECK(hash_table.find(12) && *hash_table.find(12) == "k12");
    TEST_CHECK(hash_table.find(14) && *hash_table.find(14) == "k14");
}

static void test_full_bitmap_true_when_low_H_bits_all_one(void) {
    Hopscotch<int, int> hash_table(8);               // capacity = 8, so H = log2(8) = 3
    unsigned long mask_all_ones = (1UL << 3) - 1; // 0b111
    TEST_CHECK(hash_table.full_bitmap(mask_all_ones));    // exactly 0b111
    TEST_CHECK(hash_table.full_bitmap(mask_all_ones | (1UL << 10))); // higher bits don't matter
}

static void test_full_bitmap_false_when_any_low_bit_is_zero(void) {
    Hopscotch<int, int> hash_table(8);               // H = 3, need low 3 bits all 1
    unsigned long almost_full = 0b101;       // one low bit (bit1) is 0 -> should be false
    TEST_CHECK(!hash_table.full_bitmap(almost_full));
    TEST_CHECK(!hash_table.full_bitmap(0UL));        // none set
}

static void test_rehash(void) {
    Hopscotch<int, std::string> hash_table(4); // capacity=4, H=2
    hash_table.emplace(1, "a");
    hash_table.emplace(2, "b");
    hash_table.emplace(3, "c");
    hash_table.emplace(4, "d");
    hash_table.emplace(5, "e");  
    TEST_CHECK(hash_table.find(1) && *hash_table.find(1) == "a");
    TEST_CHECK(hash_table.find(2) && *hash_table.find(2) == "b");
    TEST_CHECK(hash_table.find(3) && *hash_table.find(3) == "c");
    TEST_CHECK(hash_table.find(4) && *hash_table.find(4) == "d");
    TEST_CHECK(hash_table.find(5) && *hash_table.find(5) == "e");
    hash_table.emplace(2, "B");
    TEST_CHECK(hash_table.find(2) && *hash_table.find(2) == "B");
}


static void test_non_power_of_two_initial_size(void) {
    Hopscotch<int, std::string> hash_table(13);  // capacity becomes next power of two (16)
    hash_table.emplace(100, "x");
    hash_table.emplace(101, "y");
    TEST_CHECK(hash_table.find(100) && *hash_table.find(100) == "x");
    TEST_CHECK(hash_table.find(101) && *hash_table.find(101) == "y");
}


TEST_LIST = {
    { "insert_and_find",                test_insert_and_find },
    { "overwrite_existing_key",                test_overwrite_existing_key },
    { "missing_key_returns_nullptr",           test_missing_key_returns_nullptr },
    { "no_changes_after_overwrite",            test_no_changes_after_overwrite},
    { "full_bitmap_true_when_low_H_bits_all_one",  test_full_bitmap_true_when_low_H_bits_all_one },
    { "full_bitmap_false_when_any_low_bit_is_zero", test_full_bitmap_false_when_any_low_bit_is_zero },
    { "rehash",        test_rehash },
    { "non_power_of_two_initial_size",         test_non_power_of_two_initial_size },
    { NULL, NULL }
};
