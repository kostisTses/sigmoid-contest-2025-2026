#pragma once

#include <cstdint>
#include <vector>
#include <tuple>
#include <plan.h>

enum { 
    VALUE_NULL = 0,
    VALUE_INT32 = 1,
    VALUE_VARCHAR = 2
};

struct value_t {
    uint64_t data;

    // Constructors
    value_t() : data(0) {} // NULL by default
    static value_t set_null() {
        value_t v;
        v.data = 0ULL;
        return v;
    }
    static value_t set_as_int32(int32_t x) {
        value_t v;
        v.data = (1ULL << 62) | (static_cast<uint32_t>(x) & 0xFFFFFFFFULL);
        return v;
    }
    static value_t set_as_varchar(uint16_t table_id, uint16_t col_id, uint16_t page_idx, uint16_t row_in_page) {
        value_t v;
        v.data = (2ULL << 62)
            | ((static_cast<uint64_t>(table_id) & 0x3FFFULL) << 48)
            | ((static_cast<uint64_t>(col_id) & 0xFFFFULL) << 32)
            | ((static_cast<uint64_t>(page_idx) & 0xFFFFULL) << 16)
            | ((static_cast<uint64_t>(row_in_page) & 0xFFFFULL));
        return v;
    }

    // Type access
    int get_type() const {
        return static_cast<int>((data >> 62) & 0x3ULL);
    }

    // INT32 access
    int32_t get_int32() const {
        return static_cast<int32_t>(data & 0xFFFFFFFFULL);
    }

    // VARCHAR access
    uint16_t get_varchar_table_id() const {
        return static_cast<uint16_t>((data >> 48) & 0x3FFFULL);
    }
    uint16_t get_varchar_col_id() const {
        return static_cast<uint16_t>((data >> 32) & 0xFFFFULL);
    }
    uint16_t get_varchar_page_idx() const {
        return static_cast<uint16_t>((data >> 16) & 0xFFFFULL);
    }
    uint16_t get_varchar_row_in_page() const {
        return static_cast<uint16_t>(data & 0xFFFFULL);
    }
};

std::vector<std::vector<value_t>> value_t_scan(
    const ColumnarTable& table,
    uint16_t table_id,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs);

std::string materialize_str(const ColumnarTable& table, const value_t& var);

Data materialize_value_t(const value_t& val, const std::vector<ColumnarTable>& inputs);

ColumnarTable value_t_to_columnar( const std::vector<std::vector<value_t>>& rows, const std::vector<DataType>& types, const std::vector<ColumnarTable>& inputs);

inline bool get_bitmap2(const uint8_t* bitmap, uint16_t idx) {
    auto byte_idx = idx / 8;
    auto bit      = idx % 8;
    return bitmap[byte_idx] & (1u << bit);
}

inline void set_bitmap2(std::vector<uint8_t>& bitmap, uint16_t idx) {
    while (bitmap.size() < idx / 8 + 1) {
        bitmap.emplace_back(0);
    }
    auto byte_idx     = idx / 8;
    auto bit          = idx % 8;
    bitmap[byte_idx] |= (1u << bit);
}

inline void unset_bitmap2(std::vector<uint8_t>& bitmap, uint16_t idx) {
    while (bitmap.size() < idx / 8 + 1) {
        bitmap.emplace_back(0);
    }
    auto byte_idx     = idx / 8;
    auto bit          = idx % 8;
    bitmap[byte_idx] &= ~(1u << bit);
}

