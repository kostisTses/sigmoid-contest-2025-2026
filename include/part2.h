#pragma once

#include <cstdint>
#include <vector>
#include <tuple>
#include <plan.h>
#include <part1.h>


struct column_t {
    DataType type;
    std::vector<std::vector<value_t>> pages;  
    size_t num_values;  
    
    column_t(DataType data_type) : type(data_type), num_values(0) {}
    
    void push_value(const value_t& val) {
        size_t values_per_page = PAGE_SIZE / sizeof(value_t);
        
        if (pages.empty() || pages.back().size() >= values_per_page) {
            pages.emplace_back();
            pages.back().reserve(values_per_page);
        }
        
        pages.back().push_back(val);
        num_values++;
    }
    
    const value_t& get_value(size_t idx) const {
        size_t values_per_page = PAGE_SIZE / sizeof(value_t);
        size_t page_idx = idx / values_per_page;
        size_t offset_in_page = idx % values_per_page;
        return pages[page_idx][offset_in_page];
    }
    
};

inline size_t column_size(const column_t& column) {
    return column.num_values;
}

inline const value_t& value_at(const column_t& column, size_t row_idx) {
    return column.get_value(row_idx);
}

std::vector<column_t> column_t_scan(
    const ColumnarTable& table,
    uint16_t table_id,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs);

ColumnarTable column_t_to_columnar(
    const std::vector<column_t>& columns,
    const std::vector<DataType>& types,
    const std::vector<ColumnarTable>& inputs);
