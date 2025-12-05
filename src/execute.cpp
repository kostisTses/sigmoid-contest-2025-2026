#include <hardware.h>
#include <variant>
#include <plan.h>
#include <table.h>
#include <RobinHood.h>
#include <Cuckoo.h>
#include <Hopscotch.h>
#include <part1.h>
#include <part2.h>

namespace Contest {

using ExecuteResult = std::vector<column_t>;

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
        
        // Initialize output columns
        for (auto [col_idx, data_type] : output_attrs) {
            results.emplace_back(data_type);
        }
        
        if (build_left) {
            // Build phase: iterate through left column at left_col index
            const auto& left_key_col = left[left_col];
            for (size_t left_idx = 0; left_idx < column_size(left_key_col); ++left_idx) {
                const auto& key_val = value_at(left_key_col, left_idx);
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr == hash_table.end()) {
                        hash_table.emplace(key, std::vector<size_t>(1, left_idx));
                    } else {
                        itr->second.push_back(left_idx);
                        /* itr->push_back(idx); */
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
            
            // Probe phase: iterate through right column at right_col index
            const auto& right_key_col = right[right_col];
            for (size_t right_idx = 0; right_idx < column_size(right_key_col); ++right_idx) {
                const auto& key_val = value_at(right_key_col, right_idx);
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr != hash_table.end()) {
                        for (auto left_idx : /* *itr */ itr->second) {
                            for (size_t attr = 0; attr < output_attrs.size(); ++attr) {
                                auto [col_idx, _] = output_attrs[attr];
                                value_t val;
                                if (col_idx < left.size()) {                                    
                                    val = value_at(left[col_idx], left_idx);
                                } else {
                                    val = value_at(right[col_idx - left.size()], right_idx);
                                }
                                results[attr].push_value(val);
                            }
                        }
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
        } else {
            // Build phase: iterate through right column at right_col index
            const auto& right_key_col = right[right_col];
            for (size_t right_idx = 0; right_idx < column_size(right_key_col); ++right_idx) {
                const auto& key_val = value_at(right_key_col, right_idx);
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr == hash_table.end()) {
                        hash_table.emplace(key, std::vector<size_t>(1, right_idx));
                    } else {
                        itr->second.push_back(right_idx);
                    }
                } else if (key_val.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }
            
            // Probe phase: iterate through left column at left_col index
            const auto& left_key_col = left[left_col];
            for (size_t left_idx = 0; left_idx < column_size(left_key_col); ++left_idx) {
                const auto& key_val = value_at(left_key_col, left_idx);
                if (key_val.type == VALUE_INT32) {
                    int32_t key = key_val.data.int32;
                    if (auto itr = hash_table.find(key); itr != hash_table.end()) {
                        for (auto right_idx : /* *itr */ itr->second) {
                            for (size_t attr = 0; attr < output_attrs.size(); ++attr) {
                                auto [col_idx, _] = output_attrs[attr];
                                value_t val;
                                if (col_idx < left.size()) {
                                    val = value_at(left[col_idx], left_idx);
                                } else {
                                    val = value_at(right[col_idx - left.size()], right_idx);
                                }
                                results[attr].push_value(val);
                            }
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
    ExecuteResult                  results;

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
    return column_t_scan(input, table_id, output_attrs);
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

// !! 1.2 execute !!
ColumnarTable execute(const Plan& plan, [[maybe_unused]] void* context) {
    namespace views = ranges::views;
    auto columns = execute_impl(plan, plan.root);
    auto types = plan.nodes[plan.root].output_attrs
        | views::transform([](const auto& v) { return std::get<1>(v); })
        | ranges::to<std::vector<DataType>>();

    return column_t_to_columnar(columns, types, plan.inputs);
}


void* build_context() {
    return nullptr;
}

void destroy_context([[maybe_unused]] void* context) {}

} // namespace Contest