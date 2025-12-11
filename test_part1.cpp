#include <cassert>
#include <iostream>
#include <vector>
#include <cstdint>
#include "../include/part1.h"

// Test bitmap get_bitmap2
void test_get_bitmap2() {
    std::cout << "Testing get_bitmap2...\n";
    
    std::vector<uint8_t> bitmap = {0b00010100};  // bits 2 and 4 set
    
    assert(get_bitmap2(bitmap.data(), 0) == false);
    assert(get_bitmap2(bitmap.data(), 1) == false);
    assert(get_bitmap2(bitmap.data(), 2) == true);
    assert(get_bitmap2(bitmap.data(), 3) == false);
    assert(get_bitmap2(bitmap.data(), 4) == true);
    assert(get_bitmap2(bitmap.data(), 5) == false);
    
    std::cout << "✓ get_bitmap2 passed\n";
}

// Test bitmap set_bitmap2
void test_set_bitmap2() {
    std::cout << "Testing set_bitmap2...\n";
    
    std::vector<uint8_t> bitmap;
    
    set_bitmap2(bitmap, 0);
    assert(bitmap[0] == 0b00000001);
    
    set_bitmap2(bitmap, 3);
    assert(bitmap[0] == 0b00001001);
    
    set_bitmap2(bitmap, 8);
    assert(bitmap.size() == 2);
    assert(bitmap[1] == 0b00000001);
    
    set_bitmap2(bitmap, 15);
    assert(bitmap.size() == 2);
    assert(bitmap[1] == 0b10000001);
    
    std::cout << "✓ set_bitmap2 passed\n";
}

// Test bitmap unset_bitmap2
void test_unset_bitmap2() {
    std::cout << "Testing unset_bitmap2...\n";
    
    std::vector<uint8_t> bitmap = {0b11111111, 0b11111111};
    
    unset_bitmap2(bitmap, 0);
    assert(bitmap[0] == 0b11111110);
    
    unset_bitmap2(bitmap, 3);
    assert(bitmap[0] == 0b11110110);
    
    unset_bitmap2(bitmap, 8);
    assert(bitmap[1] == 0b11111110);
    
    unset_bitmap2(bitmap, 15);
    assert(bitmap[1] == 0b01111110);
    
    std::cout << "✓ unset_bitmap2 passed\n";
}

// Test varchar_idx constructor and getters
void test_varchar_idx() {
    std::cout << "Testing varchar_idx...\n";
    
    // Test construction and getter methods
    varchar_idx idx(12, 34, 56, 78);
    
    assert(idx.get_table_id() == 12);
    assert(idx.get_col_id() == 34);
    assert(idx.get_page_idx() == 56);
    assert(idx.get_row_in_page() == 78);
    
    // Test with max values (16-bit)
    varchar_idx idx_max(0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF);
    assert(idx_max.get_table_id() == 0xFFFF);
    assert(idx_max.get_col_id() == 0xFFFF);
    assert(idx_max.get_page_idx() == 0xFFFF);
    assert(idx_max.get_row_in_page() == 0xFFFF);
    
    // Test with zeros
    varchar_idx idx_zero(0, 0, 0, 0);
    assert(idx_zero.get_table_id() == 0);
    assert(idx_zero.get_col_id() == 0);
    assert(idx_zero.get_page_idx() == 0);
    assert(idx_zero.get_row_in_page() == 0);
    
    std::cout << "✓ varchar_idx passed\n";
}

// Test value_t initialization
void test_value_t() {
    std::cout << "Testing value_t...\n";
    
    // Test default construction (NULL)
    value_t v1;
    assert(v1.type == VALUE_NULL);
    
    // Test int32 value
    value_t v2;
    v2.type = VALUE_INT32;
    v2.data.int32 = 42;
    assert(v2.type == VALUE_INT32);
    assert(v2.data.int32 == 42);
    
    // Test varchar value
    value_t v3;
    v3.type = VALUE_VARCHAR;
    v3.data.str_idx = varchar_idx(1, 2, 3, 4);
    assert(v3.type == VALUE_VARCHAR);
    assert(v3.data.str_idx.get_table_id() == 1);
    
    std::cout << "✓ value_t passed\n";
}

// Test bitmap operations in sequence
void test_bitmap_sequence() {
    std::cout << "Testing bitmap sequence operations...\n";
    
    std::vector<uint8_t> bitmap;
    
    // Set bits 0, 5, 10, 15
    set_bitmap2(bitmap, 0);
    set_bitmap2(bitmap, 5);
    set_bitmap2(bitmap, 10);
    set_bitmap2(bitmap, 15);
    
    // Check all are set
    assert(get_bitmap2(bitmap.data(), 0) == true);
    assert(get_bitmap2(bitmap.data(), 5) == true);
    assert(get_bitmap2(bitmap.data(), 10) == true);
    assert(get_bitmap2(bitmap.data(), 15) == true);
    
    // Check others are not set
    assert(get_bitmap2(bitmap.data(), 1) == false);
    assert(get_bitmap2(bitmap.data(), 6) == false);
    
    // Unset one
    unset_bitmap2(bitmap, 5);
    assert(get_bitmap2(bitmap.data(), 5) == false);
    assert(get_bitmap2(bitmap.data(), 0) == true);  // Others unchanged
    
    std::cout << "✓ bitmap sequence operations passed\n";
}

int main() {
    std::cout << "=== Running part1 unit tests ===\n\n";
    
    try {
        test_get_bitmap2();
        test_set_bitmap2();
        test_unset_bitmap2();
        test_varchar_idx();
        test_value_t();
        test_bitmap_sequence();
        
        std::cout << "\n=== All tests passed! ===\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}
