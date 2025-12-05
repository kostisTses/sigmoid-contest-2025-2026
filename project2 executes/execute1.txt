#include <hardware.h>
#include <variant>
#include <plan.h>
#include <table.h>
#include <RobinHood.h>
#include <Cuckoo.h>
#include <Hopscotch.h>
#include <part1.h>

namespace Contest {

using ExecuteResult = std::vector<std::vector<value_t>>;

ExecuteResult execute_impl(const Plan& plan, size_t node_idx);

struct JoinAlgorithm {
    bool                                             build_left;
    ExecuteResult&                                   left;
    ExecuteResult&                                   right;
    ExecuteResult&                                   results;
    size_t                                           left_col, right_col;
    const std::vector<std::tuple<size_t, DataType>>& output_attrs;

    template <class T>
    auto run() {
        namespace views = ranges::views;
        std::unordered_map<T, std::vector<size_t>> hash_table;
        //RobinHood<T , std::vector<size_t>> hash_table ((build_left ? left.size() : right.size()));
        //Cuckoo<T , std::vector<size_t>> hash_table;
        //Hopscotch<T , std::vector<size_t>> hash_table;
        if (build_left) {
            for (auto&& [idx, record]: left | views::enumerate) {
                const auto& key_val = record[left_col];
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr == hash_table.end()) {
                        hash_table.emplace(key, std::vector<size_t>(1, idx));
                    } else {
                        itr->second.push_back(idx);
                        /* itr->push_back(idx); */
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
            for (auto& right_record: right) {
                const auto& key_val = right_record[right_col];
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr != hash_table.end()) {
                        for (auto left_idx: /* *itr */ itr->second ) { 
                            auto&             left_record = left[left_idx];
                            std::vector<value_t> new_record;
                            new_record.reserve(output_attrs.size());
                            for (auto [col_idx, _]: output_attrs) {
                                if (col_idx < left_record.size()) {
                                    new_record.emplace_back(left_record[col_idx]);
                                } else {
                                    new_record.emplace_back(
                                        right_record[col_idx - left_record.size()]);
                                }
                            }
                            results.emplace_back(std::move(new_record));
                        }
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
        } else {
            for (auto&& [idx, record]: right | views::enumerate) {
                const auto& key_val = record[right_col];
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr == hash_table.end()) {
                        hash_table.emplace(key, std::vector<size_t>(1, idx));
                    } else {
                        itr->second.push_back(idx);
                        /* itr->push_back(idx); */
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
            for (auto& left_record: left) {
                const auto& key_val = left_record[left_col];
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr != hash_table.end()) {
                        for (auto right_idx: /* *itr */ itr->second) {  
                            auto&             right_record = right[right_idx];
                            std::vector<value_t> new_record;
                            new_record.reserve(output_attrs.size());
                            for (auto [col_idx, _]: output_attrs) {
                                if (col_idx < left_record.size()) {
                                    new_record.emplace_back(left_record[col_idx]);
                                } else {
                                    new_record.emplace_back(
                                        right_record[col_idx - left_record.size()]);
                                }
                            }
                            results.emplace_back(std::move(new_record));
                        }
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
        }
    }
};

ExecuteResult execute_hash_join(const Plan&          plan,
    const JoinNode&                                  join,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    auto                           left_idx    = join.left;
    auto                           right_idx   = join.right;
    auto&                          left_node   = plan.nodes[left_idx];
    auto&                          right_node  = plan.nodes[right_idx];
    auto&                          left_types  = left_node.output_attrs;
    auto&                          right_types = right_node.output_attrs;
    auto                           left        = execute_impl(plan, left_idx);
    auto                           right       = execute_impl(plan, right_idx);
    std::vector<std::vector<value_t>> results;

    JoinAlgorithm join_algorithm{.build_left = join.build_left,
        .left                                = left,
        .right                               = right,
        .results                             = results,
        .left_col                            = join.left_attr,
        .right_col                           = join.right_attr,
        .output_attrs                        = output_attrs};

        join_algorithm.run<int32_t>(); 
        return results;
}

ExecuteResult execute_scan(const Plan&               plan,
    const ScanNode&                                  scan,
    const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    auto                           table_id = scan.base_table_id;
    auto&                          input    = plan.inputs[table_id];
    return value_t_scan(input, table_id,output_attrs);
}

ExecuteResult execute_impl(const Plan& plan, size_t node_idx) {
    auto& node = plan.nodes[node_idx];
    return std::visit(
        [&](const auto& value) {
            using T = std::decay_t<decltype(value)>;
            if constexpr (std::is_same_v<T, JoinNode>) {
                return execute_hash_join(plan, value, node.output_attrs);
            } else {
                return execute_scan(plan, value, node.output_attrs);
            }
        },
        node.data);
}
// !! 1.1 execute !!
// ColumnarTable execute(const Plan& plan, [[maybe_unused]] void* context) {
//     namespace views = ranges::views;
//     auto ret        = execute_impl(plan, plan.root);
//     auto ret_types  = plan.nodes[plan.root].output_attrs
//                    | views::transform([](const auto& v) { return std::get<1>(v); })
//                    | ranges::to<std::vector<DataType>>();

//     std::vector<std::vector<Data>> materialized_data(ret.size());           //materialize value_t 
//     for (int row_idx = 0; row_idx < ret.size(); row_idx++) {
//         auto& row = ret[row_idx];
//         std::vector<Data> data_row;
//         data_row.reserve(row.size());
//         for (int col_idx = 0; col_idx < row.size(); ++col_idx) {
//             auto& val = row[col_idx];
//             Data converted_value = materialize_value_t(val, plan.inputs);
//             data_row.push_back(converted_value);
//         }
//         materialized_data[row_idx] = data_row;
//     }
    
//     Table table{std::move(materialized_data), std::move(ret_types)};
//     return table.to_columnar();
// }

// !! 1.2 execute !!
ColumnarTable execute(const Plan& plan, [[maybe_unused]] void* context) {
    namespace views = ranges::views;
    auto rows = execute_impl(plan, plan.root);
    auto types = plan.nodes[plan.root].output_attrs
        | views::transform([](const auto& v) { return std::get<1>(v); })
        | ranges::to<std::vector<DataType>>();

    return value_t_to_columnar(rows, types, plan.inputs);
}


void* build_context() {
    return nullptr;
}

void destroy_context([[maybe_unused]] void* context) {}

} // namespace Contest