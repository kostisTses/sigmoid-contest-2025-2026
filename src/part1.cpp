#include <iostream>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <common.h>
#include <plan.h>
#include <statement.h>
#include <table.h>
#include <inner_column.h>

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


bool get_bitmap(const uint8_t* bitmap, uint16_t idx);

std::vector<std::vector<value_t>> value_t_scan(const ColumnarTable& table,
    uint16_t table_id,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    namespace views = ranges::views;
    std::vector<std::vector<value_t>> results(table.num_rows,
        std::vector<value_t>(output_attrs.size()));
    std::vector<DataType> types(table.columns.size());
    
    auto task = [&](size_t begin, size_t end) {
        for (size_t column_idx = begin; column_idx < end; ++column_idx) {
            size_t in_col_idx = std::get<0>(output_attrs[column_idx]);
            auto& column = table.columns[in_col_idx];
            types[in_col_idx] = column.type;
            size_t row_idx = 0;
            uint16_t page_idx = 0;
            for (auto* page:
                column.pages | views::transform([](auto* page) { return page->data; })) {
                switch (column.type) {
                case DataType::INT32: {
                    auto  num_rows   = *reinterpret_cast<uint16_t*>(page);
                    auto* data_begin = reinterpret_cast<int32_t*>(page + 4);
                    auto* bitmap =
                        reinterpret_cast<uint8_t*>(page + PAGE_SIZE - (num_rows + 7) / 8);
                    uint16_t data_idx = 0;
                    for (uint16_t i = 0; i < num_rows; ++i) {
                        if (get_bitmap(bitmap, i)) {
                            auto value = data_begin[data_idx++];
                            if (row_idx >= table.num_rows) {
                                throw std::runtime_error("row_idx");
                            }
                            results[row_idx][column_idx].type = VALUE_INT32;
                            results[row_idx][column_idx].data.int32 = value;
                            ++row_idx;
                        } else {
                            ++row_idx;
                        }
                    }
                    break;
                }
                case DataType::VARCHAR: {
                    auto num_rows = *reinterpret_cast<uint16_t*>(page);
                    if (num_rows == 0xffff) {
                        if (row_idx >= table.num_rows) {
                            throw std::runtime_error("row_idx");
                        }
                        results[row_idx][column_idx].type = VALUE_VARCHAR;
                        results[row_idx][column_idx].data.str_idx = varchar_idx(table_id, static_cast<uint16_t>(in_col_idx), page_idx, 0);
                        ++row_idx;
                    } else if (num_rows == 0xfffe) {
                        //skip
                    } else {
                        auto* bitmap = reinterpret_cast<uint8_t*>(page + PAGE_SIZE - (num_rows + 7) / 8);
                        for (uint16_t i = 0; i < num_rows; ++i) {
                            if (get_bitmap(bitmap, i)) {
                                if (row_idx >= table.num_rows) {
                                    throw std::runtime_error("row_idx");
                                }
                                results[row_idx][column_idx].type = VALUE_VARCHAR;
                                results[row_idx][column_idx].data.str_idx = 
                                    varchar_idx(table_id, static_cast<uint16_t>(in_col_idx), page_idx, i);
                                ++row_idx;
                            } else {
                                ++row_idx;
                            }
                        }
                    }
                    break;
                }
                }
                page_idx++;
            }
        }
    };
    filter_tp.run(task, output_attrs.size());
    return results;
}

std::string materialize_str(const ColumnarTable& table, const value_t& var){

    u_int16_t col_id = var.data.str_idx.get_col_id();
    u_int16_t page_idx = var.data.str_idx.get_page_idx();
    u_int16_t row_in_page = var.data.str_idx.get_row_in_page();

    auto* page_data = table.columns[col_id].pages[page_idx]->data;
    auto num_rows = *reinterpret_cast<uint16_t*>(page_data);
    auto n_v = *reinterpret_cast<uint16_t*>(page_data + 2);
    if (num_rows == 0xffff){
        auto* char_begin = reinterpret_cast<char*>(page_data + 4);
        std::string value{char_begin , char_begin + n_v};

        auto* next_page_data = table.columns[col_id].pages[++page_idx]->data; //check next pages data to see if 0xfffe 
        auto n_r = *reinterpret_cast<uint16_t*>(next_page_data);

        //go until the string ends, even if its multiple pages long
        while(n_r == 0xfffe){                           
                auto next_offset = *reinterpret_cast<uint16_t*>(next_page_data + 2);
                auto* next_char_begin = reinterpret_cast<char*>(next_page_data + 4);
                std::string next_value{next_char_begin , next_char_begin + next_offset};
                value.append(next_value);
                next_page_data = table.columns[col_id].pages[++page_idx]->data;
                n_r = *reinterpret_cast<uint16_t*>(next_page_data);
        }
        return value;

    } else {
        auto* offsets = reinterpret_cast<uint16_t*>(page_data + 4);
        auto* char_begin   = reinterpret_cast<char*>(page_data + 4 + n_v * 2);
        auto* bitmap = reinterpret_cast<uint8_t*>(page_data + PAGE_SIZE - (num_rows + 7) / 8);

        //if string is in the first row, else start from the end of the previous row
        auto start_offset = (row_in_page == 0) ? 0 : offsets[row_in_page - 1];
        auto end_offset = offsets[row_in_page];
        std::string value{char_begin + start_offset, char_begin + end_offset};
        return value;
    }
}

Data materialize_value_t(const value_t& val, const std::vector<ColumnarTable>& inputs) {
    if (val.type == VALUE_NULL) {
        return std::monostate{};
    } else if (val.type == VALUE_INT32) {
        return val.data.int32;
    } else if (val.type == VALUE_VARCHAR) {
        uint16_t table_id = val.data.str_idx.get_table_id();
        return materialize_str(inputs[table_id], val);
    }
    return std::monostate{};
}
