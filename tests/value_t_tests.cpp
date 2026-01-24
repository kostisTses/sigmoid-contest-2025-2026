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
    value_t v = value_t::set_as_varchar(12, 34, 56, 78);
    REQUIRE(v.get_varchar_table_id() == 12);
    REQUIRE(v.get_varchar_col_id() == 34);
    REQUIRE(v.get_varchar_page_idx() == 56);
    REQUIRE(v.get_varchar_row_in_page() == 78);
    value_t v_max = value_t::set_as_varchar(0x3FFF, 0xFFFF, 0xFFFF, 0xFFFF);
    REQUIRE(v_max.get_varchar_table_id() == 0x3FFF);
    REQUIRE(v_max.get_varchar_col_id() == 0xFFFF);
    REQUIRE(v_max.get_varchar_page_idx() == 0xFFFF);
    REQUIRE(v_max.get_varchar_row_in_page() == 0xFFFF);
    value_t v_zero = value_t::set_as_varchar(0, 0, 0, 0);
    REQUIRE(v_zero.get_varchar_table_id() == 0);
    REQUIRE(v_zero.get_varchar_col_id() == 0);
    REQUIRE(v_zero.get_varchar_page_idx() == 0);
    REQUIRE(v_zero.get_varchar_row_in_page() == 0);
}

TEST_CASE("value-t", "[value_t]") {
    std::cout << "value-t\n";
    value_t v1 = value_t::set_null();
    REQUIRE(v1.get_type() == VALUE_NULL);
    value_t v2 = value_t::set_as_int32(42);
    REQUIRE(v2.get_type() == VALUE_INT32);
    REQUIRE(v2.get_int32() == 42);
    value_t v3 = value_t::set_as_varchar(1, 2, 3, 4);
    REQUIRE(v3.get_type() == VALUE_VARCHAR);
    REQUIRE(v3.get_varchar_table_id() == 1);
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
