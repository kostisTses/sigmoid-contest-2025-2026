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

struct varchar_idx {
    std::uint64_t entry;
    
    static constexpr uint64_t MASK_16 = 0xFFFF;
    
    varchar_idx() : entry(0) {}

    varchar_idx(uint16_t table_id, uint16_t col_id, uint16_t page_idx, uint16_t row_in_page) {
        entry = (static_cast<uint64_t>(table_id) << 0) |
                (static_cast<uint64_t>(col_id) << 16) |
                (static_cast<uint64_t>(page_idx) << 32) |
                (static_cast<uint64_t>(row_in_page) << 48);
    }
    
    uint16_t get_table_id() const {
        return static_cast<uint16_t>(entry & MASK_16);
    }
    
    uint16_t get_col_id() const {
        return static_cast<uint16_t>((entry >> 16) & MASK_16);
    }
    
    uint16_t get_page_idx() const {
        return static_cast<uint16_t>((entry >> 32) & MASK_16);
    }
    
    uint16_t get_row_in_page() const {
        return static_cast<uint16_t>((entry >> 48) & MASK_16);
    }
};

struct value_t {
    char type; // VALUE_NULL / VALUE_INT32 / VALUE_VARCHAR
    union {
        std::int32_t int32;
        varchar_idx  str_idx;
    } data;
    
    value_t() : type(VALUE_NULL), data{} {}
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

