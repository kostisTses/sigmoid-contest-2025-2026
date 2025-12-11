#include <cassert>
#include <iostream>
#include "../include/part2.h"

void test_column_t_push_and_get() {
    std::cout << "Testing column_t push_value and get_value...\n";
    
    column_t col(DataType::INT32);
    
    for (int32_t i = 0; i < 10; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = i * 100;
        col.push_value(val);
    }
    
    for (int32_t i = 0; i < 10; ++i) {
        const value_t& retrieved = col.get_value(i);
        assert(retrieved.type == VALUE_INT32);
        assert(retrieved.data.int32 == i * 100);
    }
    
    std::cout << "✓ column_t push_value and get_value passed\n";
}

void test_column_size() {
    std::cout << "Testing column_size...\n";
    
    column_t col(DataType::INT32);
    assert(column_size(col) == 0);
    
    for (int i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = i;
        col.push_value(val);
    }
    
    assert(column_size(col) == 5);
    
    for (int i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_NULL;
        col.push_value(val);
    }
    
    assert(column_size(col) == 10);
    
    std::cout << "✓ column_size passed\n";
}

void test_value_at() {
    std::cout << "Testing value_at...\n";
    
    column_t col(DataType::INT32);
    
    for (int i = 0; i < 8; ++i) {
        value_t val;
        if (i % 2 == 0) {
            val.type = VALUE_INT32;
            val.data.int32 = i * 1000;
        } else {
            val.type = VALUE_NULL;
        }
        col.push_value(val);
    }
    
    for (int i = 0; i < 8; ++i) {
        const value_t& val = value_at(col, i);
        if (i % 2 == 0) {
            assert(val.type == VALUE_INT32);
            assert(val.data.int32 == i * 1000);
        } else {
            assert(val.type == VALUE_NULL);
        }
    }
    
    std::cout << "✓ value_at passed\n";
}

void test_column_t_varchar() {
    std::cout << "Testing column_t with VARCHAR...\n";
    
    column_t col(DataType::VARCHAR);
    
    for (uint16_t i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_VARCHAR;
        val.data.str_idx = varchar_idx(0, 1, 2, i);
        col.push_value(val);
    }
    
    assert(column_size(col) == 5);
    
    for (uint16_t i = 0; i < 5; ++i) {
        const value_t& val = value_at(col, i);
        assert(val.type == VALUE_VARCHAR);
        assert(val.data.str_idx.get_row_in_page() == i);
        assert(val.data.str_idx.get_table_id() == 0);
    }
    
    std::cout << "✓ column_t with VARCHAR passed\n";
}

void test_column_t_pagination() {
    std::cout << "Testing column_t pagination...\n";
    
    column_t col(DataType::INT32);
    size_t values_per_page = PAGE_SIZE / sizeof(value_t);
    
    size_t total_values = values_per_page * 2 + 10;
    for (size_t i = 0; i < total_values; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = static_cast<int32_t>(i);
        col.push_value(val);
    }
    
    assert(column_size(col) == total_values);
    assert(col.pages.size() >= 3);
    
    for (size_t i = 0; i < total_values; ++i) {
        const value_t& val = value_at(col, i);
        assert(val.type == VALUE_INT32);
        assert(val.data.int32 == static_cast<int32_t>(i));
    }
    
    std::cout << "✓ column_t pagination passed\n";
}

int main() {
    std::cout << "=== Running part2 unit tests ===\n\n";
    
    try {
        test_column_t_push_and_get();
        test_column_size();
        test_value_at();
        test_column_t_varchar();
        test_column_t_pagination();
        
        std::cout << "\n=== All tests passed! ===\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "\n✗ Test failed with exception: " << e.what() << "\n";
        return 1;
    }
}
