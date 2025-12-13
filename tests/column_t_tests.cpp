#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include "../include/part2.h"

TEST_CASE("column-push-get", "[column_t]") {
    std::cout << "column-push-get\n";

    column_t col(DataType::INT32);

    for (int32_t i = 0; i < 10; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = i * 100;
        col.push_value(val);
    }

    for (int32_t i = 0; i < 10; ++i) {
        const value_t& retrieved = col.get_value(i);
        REQUIRE(retrieved.type == VALUE_INT32);
        REQUIRE(retrieved.data.int32 == i * 100);
    }
}

TEST_CASE("column-size", "[column_t]") {
    std::cout << "column-size\n";

    column_t col(DataType::INT32);
    REQUIRE(column_size(col) == 0);

    for (int i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = i;
        col.push_value(val);
    }
    
    REQUIRE(column_size(col) == 5);

    for (int i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_NULL;
        col.push_value(val);
    }

    REQUIRE(column_size(col) == 10);
}

TEST_CASE("value-at", "[column_t]") {
    std::cout << "value-at\n";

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
            REQUIRE(val.type == VALUE_INT32);
            REQUIRE(val.data.int32 == i * 1000);
        } else {
            REQUIRE(val.type == VALUE_NULL);
        }
    }
}

TEST_CASE("column-varchar", "[column_t]") {
    std::cout << "column-varchar\n";

    column_t col(DataType::VARCHAR);

    for (uint16_t i = 0; i < 5; ++i) {
        value_t val;
        val.type = VALUE_VARCHAR;
        val.data.str_idx = varchar_idx(0, 1, 2, i);
        col.push_value(val);
    }

    REQUIRE(column_size(col) == 5);

    for (uint16_t i = 0; i < 5; ++i) {
        const value_t& val = value_at(col, i);
        REQUIRE(val.type == VALUE_VARCHAR);
        REQUIRE(val.data.str_idx.get_row_in_page() == i);
        REQUIRE(val.data.str_idx.get_table_id() == 0);
    }

}

TEST_CASE("column-pagination", "[column_t]") {
    std::cout << "column-pagination\n";

    column_t col(DataType::INT32);
    size_t values_per_page = PAGE_SIZE / sizeof(value_t);

    size_t total_values = values_per_page * 2 + 10;
    for (size_t i = 0; i < total_values; ++i) {
        value_t val;
        val.type = VALUE_INT32;
        val.data.int32 = static_cast<int32_t>(i);
        col.push_value(val);
    }

    REQUIRE(column_size(col) == total_values);
    REQUIRE(col.pages.size() >= 3);

    for (size_t i = 0; i < total_values; ++i) {
        const value_t& val = value_at(col, i);
        REQUIRE(val.type == VALUE_INT32);
        REQUIRE(val.data.int32 == static_cast<int32_t>(i));
    }
}
