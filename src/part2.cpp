#include <iostream>
#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <range/v3/all.hpp>
#include "part1.h"
#include "part2.h"
#include <common.h>
#include <plan.h>
#include <statement.h>
#include <table.h>
#include <inner_column.h>

std::vector<column_t> column_t_scan(const ColumnarTable& table,
    uint16_t table_id,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    namespace views = ranges::views;
    std::vector<column_t> result;
    result.reserve(output_attrs.size());
    
    auto task = [&](size_t begin, size_t end) {
        for (size_t col_output_idx = begin; col_output_idx < end; ++col_output_idx) {
            size_t in_col_idx = std::get<0>(output_attrs[col_output_idx]);
            auto& input_column = table.columns[in_col_idx];
            result.emplace_back(input_column.type);
            auto& output_column = result.back();
        
            // check column to see if it is full
            bool column_no_null;
            size_t total_rows_no_null = 0;
            if (input_column.type == DataType::INT32) {
                column_no_null = true;
                for (auto* check_page : input_column.pages) {
                    uint16_t rows = *reinterpret_cast<uint16_t*>(check_page->data);
                    uint16_t data = *reinterpret_cast<uint16_t*>(check_page->data + 2);
                    if (rows != data) {
                        column_no_null = false; //has null value
                        break;
                    }
                    total_rows_no_null += rows;
                }

                if (column_no_null) {
                    output_column.no_null = true;
                    output_column.full_columns.reserve(total_rows_no_null);
                    for (auto* opt_page : input_column.pages) {
                        uint16_t opt_rows = *reinterpret_cast<uint16_t*>(opt_page->data);
                        int32_t* opt_data = reinterpret_cast<int32_t*>(opt_page->data + 4);
                        for (uint16_t i = 0; i < opt_rows; ++i) {
                            output_column.full_columns.push_back(opt_data[i]);
                        }
                        output_column.num_values += opt_rows;
                    }
                    continue;
                }
            }

            uint16_t page_idx = 0;
                
            for (auto* page : input_column.pages | views::transform([](auto* page) { return page->data; })) {
                switch (input_column.type) {
                case DataType::INT32: {
                    auto num_rows = *reinterpret_cast<uint16_t*>(page);
                    auto* data_begin = reinterpret_cast<int32_t*>(page + 4);
                    auto* bitmap = reinterpret_cast<uint8_t*>(page + PAGE_SIZE - (num_rows + 7) / 8);
                    uint16_t data_idx = 0;
                    
                    for (uint16_t i = 0; i < num_rows; ++i) {
                        if (get_bitmap2(bitmap, i)) {
                            value_t val;
                            val.type = VALUE_INT32;
                            val.data.int32 = data_begin[data_idx++];
                            output_column.push_value(val);
                        } else {
                            value_t val;
                            val.type = VALUE_NULL;
                            output_column.push_value(val);
                        }
                    }
                    break;
                }
                case DataType::VARCHAR: {
                    auto num_rows = *reinterpret_cast<uint16_t*>(page);
                    if (num_rows == 0xffff) {
                        value_t val;
                        val.type = VALUE_VARCHAR;
                        val.data.str_idx = varchar_idx(table_id, static_cast<uint16_t>(in_col_idx), page_idx, 0);
                        output_column.push_value(val);
                    } else if (num_rows == 0xfffe) {
                        // skip
                    } else {
                        auto* bitmap = reinterpret_cast<uint8_t*>(page + PAGE_SIZE - (num_rows + 7) / 8);
                        for (uint16_t i = 0; i < num_rows; ++i) {
                            value_t val;
                            if (get_bitmap2(bitmap, i)) {
                                val.type = VALUE_VARCHAR;
                                val.data.str_idx = varchar_idx(table_id, static_cast<uint16_t>(in_col_idx), page_idx, i);
                            } else {
                                val.type = VALUE_NULL;
                            }
                            output_column.push_value(val);
                        }
                    }
                    break;
                }
                default:
                    throw std::runtime_error("Unsupported DataType in column_t_scan");
                }
                page_idx++;
            }
        }
    };
    filter_tp.run(task, output_attrs.size());
    
    return result;
}

// Convert column_t vector to ColumnarTable for output
ColumnarTable column_t_to_columnar(const std::vector<column_t>& columns,
    const std::vector<DataType>& types,
    const std::vector<ColumnarTable>& inputs) {
    namespace views = ranges::views;
    ColumnarTable ret;
    ret.num_rows = columns.empty() ? 0 : columns[0].num_values;

    for (size_t col_idx = 0; col_idx < columns.size(); ++col_idx) {
        const auto& col = columns[col_idx];
        ret.columns.emplace_back(col.type);
        auto& output_column = ret.columns.back();

        switch (col.type) {
        case DataType::INT32: {
            uint16_t num_rows = 0;
            std::vector<int32_t> data;
            std::vector<uint8_t> bitmap;
            data.reserve(2048);
            bitmap.reserve(256);
            
            auto save_page = [&output_column, &num_rows, &data, &bitmap]() {
                auto* page = output_column.new_page()->data;
                *reinterpret_cast<uint16_t*>(page) = num_rows;
                *reinterpret_cast<uint16_t*>(page + 2) = static_cast<uint16_t>(data.size());
                memcpy(page + 4, data.data(), data.size() * 4);
                memcpy(page + PAGE_SIZE - bitmap.size(), bitmap.data(), bitmap.size());
                num_rows = 0;
                data.clear();
                bitmap.clear();
            };
            
            for (size_t i = 0; i < col.num_values; ++i) {
                const auto& v = col.get_value(i);
                    if (v.type == VALUE_INT32) {
                        if (4 + (data.size() + 1) * 4 + (num_rows / 8 + 1) > PAGE_SIZE) {
                            save_page();
                        }
                        set_bitmap2(bitmap, num_rows);
                        data.emplace_back(v.data.int32);
                        ++num_rows;
                    } else if  (v.type == VALUE_NULL) {
                        if (4 + (data.size()) * 4 + (num_rows / 8 + 1) > PAGE_SIZE) {
                            save_page();
                        }
                        unset_bitmap2(bitmap, num_rows);
                        ++num_rows;
                    } else {
                        throw std::runtime_error("INT32 column has non-int or non-null value_t");
                    }
            }
            if (num_rows != 0) {
                save_page();
            }
            break;
        }
        case DataType::VARCHAR: {
            uint16_t num_rows = 0;
            std::vector<char> data;
            std::vector<uint16_t> offsets;
            std::vector<uint8_t> bitmap;
            data.reserve(8192);
            offsets.reserve(4096);
            bitmap.reserve(512);
            
            auto save_long_string = [&output_column](std::string_view str_data) {
                size_t offset = 0;
                auto first_page = true;
                while (offset < str_data.size()) {
                    auto* page = output_column.new_page()->data;
                    if (first_page) {
                        *reinterpret_cast<uint16_t*>(page) = 0xffff;
                        first_page = false;
                    } else {
                        *reinterpret_cast<uint16_t*>(page) = 0xfffe;
                    }
                    auto page_data_len = std::min(str_data.size() - offset, PAGE_SIZE - 4);
                    *reinterpret_cast<uint16_t*>(page + 2) = page_data_len;
                    memcpy(page + 4, str_data.data() + offset, page_data_len);
                    offset += page_data_len;
                }
            };
            
            auto save_page = [&output_column, &num_rows, &data, &offsets, &bitmap]() {
                auto* page = output_column.new_page()->data;
                *reinterpret_cast<uint16_t*>(page) = num_rows;
                *reinterpret_cast<uint16_t*>(page + 2) = static_cast<uint16_t>(offsets.size());
                memcpy(page + 4, offsets.data(), offsets.size() * 2);
                memcpy(page + 4 + offsets.size() * 2, data.data(), data.size());
                memcpy(page + PAGE_SIZE - bitmap.size(), bitmap.data(), bitmap.size());
                num_rows = 0;
                data.clear();
                offsets.clear();
                bitmap.clear();
            };
            
            for (size_t i = 0; i < col.num_values; ++i) {
                const auto& v = col.get_value(i);
                if (v.type == VALUE_VARCHAR) {
                    uint16_t table_id = v.data.str_idx.get_table_id();
                    std::string str = materialize_str(inputs[table_id], v);
                    if (str.size() > PAGE_SIZE - 7) {
                        if (num_rows > 0) {
                            save_page();
                        }
                        save_long_string(str);
                    } else {
                        if (4 + (offsets.size() + 1) * 2 + (data.size() + str.size())
                                + (num_rows / 8 + 1)
                            > PAGE_SIZE) {
                            save_page();
                        }
                        set_bitmap2(bitmap, num_rows);
                        data.insert(data.end(), str.begin(), str.end());
                        offsets.emplace_back(data.size());
                        ++num_rows;
                    }
                } else if (v.type == VALUE_NULL) {
                    if (4 + offsets.size() * 2 + data.size() + (num_rows / 8 + 1) > PAGE_SIZE) {
                        save_page();
                    }
                    unset_bitmap2(bitmap, num_rows);
                    ++num_rows;
                } else {
                    throw std::runtime_error("not string or null");
                }
            }
            if (num_rows != 0) {
                save_page();
            }
            break;
        }
        default:
            throw std::runtime_error("Unsupported DataType in column_t_to_columnar");
        }
    }
    return ret;
}
