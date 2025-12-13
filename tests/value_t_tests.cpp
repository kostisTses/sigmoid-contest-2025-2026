#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <vector>
#include <cstdint>
#include "../include/part1.h"

TEST_CASE("get-bitmap2", "[value_t]") {
    std::cout << "get-bitmap2\n";
    std::vector<uint8_t> bitmap = {0b00010100};
    REQUIRE(get_bitmap2(bitmap.data(), 0) == false);
    REQUIRE(get_bitmap2(bitmap.data(), 1) == false);
    REQUIRE(get_bitmap2(bitmap.data(), 2) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 3) == false);
    REQUIRE(get_bitmap2(bitmap.data(), 4) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 5) == false);
}

TEST_CASE("set-bitmap2", "[value_t]") {
    std::cout << "set-bitmap2\n";
    std::vector<uint8_t> bitmap;
    set_bitmap2(bitmap, 0);
    REQUIRE(bitmap[0] == 0b00000001);
    set_bitmap2(bitmap, 3);
    REQUIRE(bitmap[0] == 0b00001001);
    set_bitmap2(bitmap, 8);
    REQUIRE(bitmap.size() == 2);
    REQUIRE(bitmap[1] == 0b00000001);
    set_bitmap2(bitmap, 15);
    REQUIRE(bitmap.size() == 2);
    REQUIRE(bitmap[1] == 0b10000001);
}

TEST_CASE("unset-bitmap2", "[value_t]") {
    std::cout << "unset-bitmap2\n";
    std::vector<uint8_t> bitmap = {0b11111111, 0b11111111};
    unset_bitmap2(bitmap, 0);
    REQUIRE(bitmap[0] == 0b11111110);
    unset_bitmap2(bitmap, 3);
    REQUIRE(bitmap[0] == 0b11110110);
    unset_bitmap2(bitmap, 8);
    REQUIRE(bitmap[1] == 0b11111110);
    unset_bitmap2(bitmap, 15);
    REQUIRE(bitmap[1] == 0b01111110);
}

TEST_CASE("varchar-idx", "[value_t]") {
    std::cout << "varchar-idx\n";
    varchar_idx idx(12, 34, 56, 78);
    REQUIRE(idx.get_table_id() == 12);
    REQUIRE(idx.get_col_id() == 34);
    REQUIRE(idx.get_page_idx() == 56);
    REQUIRE(idx.get_row_in_page() == 78);
    varchar_idx idx_max(0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF);
    REQUIRE(idx_max.get_table_id() == 0xFFFF);
    REQUIRE(idx_max.get_col_id() == 0xFFFF);
    REQUIRE(idx_max.get_page_idx() == 0xFFFF);
    REQUIRE(idx_max.get_row_in_page() == 0xFFFF);
    varchar_idx idx_zero(0, 0, 0, 0);
    REQUIRE(idx_zero.get_table_id() == 0);
    REQUIRE(idx_zero.get_col_id() == 0);
    REQUIRE(idx_zero.get_page_idx() == 0);
    REQUIRE(idx_zero.get_row_in_page() == 0);
}

TEST_CASE("value-t", "[value_t]") {
    std::cout << "value-t\n";
    value_t v1;
    REQUIRE(v1.type == VALUE_NULL);
    value_t v2;
    v2.type = VALUE_INT32;
    v2.data.int32 = 42;
    REQUIRE(v2.type == VALUE_INT32);
    REQUIRE(v2.data.int32 == 42);
    value_t v3;
    v3.type = VALUE_VARCHAR;
    v3.data.str_idx = varchar_idx(1, 2, 3, 4);
    REQUIRE(v3.type == VALUE_VARCHAR);
    REQUIRE(v3.data.str_idx.get_table_id() == 1);
}

TEST_CASE("bitmap-sequence", "[value_t]") {
    std::cout << "bitmap-sequence\n";
    std::vector<uint8_t> bitmap;
    set_bitmap2(bitmap, 0);
    set_bitmap2(bitmap, 5);
    set_bitmap2(bitmap, 10);
    set_bitmap2(bitmap, 15);
    REQUIRE(get_bitmap2(bitmap.data(), 0) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 5) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 10) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 15) == true);
    REQUIRE(get_bitmap2(bitmap.data(), 1) == false);
    REQUIRE(get_bitmap2(bitmap.data(), 6) == false);
    unset_bitmap2(bitmap, 5);
    REQUIRE(get_bitmap2(bitmap.data(), 5) == false);
    REQUIRE(get_bitmap2(bitmap.data(), 0) == true);
}
