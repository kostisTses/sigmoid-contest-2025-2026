#include <hardware.h>
#include <variant>
#include <plan.h>
#include <table.h>
#include <RobinHood.h>
#include <Cuckoo.h>
#include <Hopscotch.h>
#include <Unchained.h>
#include <part1.h>
#include <part2.h>

#include <thread>
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace Contest {

using ExecuteResult = std::vector<column_t>;

ExecuteResult execute_impl(const Plan& plan, size_t node_idx);

// Append all values of src column into dst column (used for merging thread-local results)
static void append_column(column_t& dst, const column_t& src) {
    const auto n = column_size(src);
    for (size_t i = 0; i < n; ++i) {
        dst.push_value(value_at(src, i));
    }
}

struct JoinAlgorithm {
    bool                                             build_left;
    ExecuteResult&                                   left;
    ExecuteResult&                                   right;
    ExecuteResult&                                   results;
    size_t                                           left_col, right_col;
    const std::vector<std::tuple<size_t, DataType>>& output_attrs;

    template <class T>
    auto run() {
        using RowId = size_t;

        // init output columns (global results)
        for (auto [col_idx, data_type] : output_attrs) {
            results.emplace_back(data_type);
        }

        auto choose_threads = [](size_t n) -> size_t {
            size_t t = std::thread::hardware_concurrency();
            if (t == 0) t = 4;
            if (n == 0) return 1;
            return std::max<size_t>(1, std::min(t, n));
        };

        if (build_left) {
            const auto& build_col = left[left_col];
            const auto& probe_col = right[right_col];

            // -------- Build side materialization --------
            std::vector<std::pair<T, RowId>> build_tuples;
            build_tuples.reserve(column_size(build_col));

            for (RowId left_idx = 0; left_idx < column_size(build_col); ++left_idx) {
                const auto& value = value_at(build_col, left_idx);
                if (value.type == VALUE_INT32) {
                    T key = value.data.int32;
                    build_tuples.emplace_back(key, left_idx);
                } else if (value.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }

            // -------- Parallel build of hashtable --------
            const size_t build_threads = choose_threads(build_tuples.size());
            auto hash_table = Unchained<T, RowId>::build_parallel(build_tuples, build_threads);

            // -------- Parallel probe + thread-local materialization --------
            const size_t probe_n = column_size(probe_col);
            const size_t num_threads = choose_threads(probe_n);

            std::vector<ExecuteResult> locals(num_threads);
            for (size_t tid = 0; tid < num_threads; ++tid) {
                locals[tid].reserve(output_attrs.size());
                for (auto [_, dt] : output_attrs) {
                    locals[tid].emplace_back(dt);
                }
            }


            {
                std::atomic<size_t> next_idx{0};
                const size_t chunk_size = 512;
                auto probe_worker = [&](size_t tid) {
                    auto& out = locals[tid];
                    while (true) {
                        size_t my_idx = next_idx.fetch_add(chunk_size);
                        if (my_idx >= probe_n) break;
                        size_t end = std::min(my_idx + chunk_size, probe_n);
                        for (RowId right_idx = my_idx; right_idx < end; ++right_idx) {
                            const auto& value = value_at(probe_col, right_idx);

                            if (value.type == VALUE_INT32) {
                                T key = value.data.int32;

                                auto [b, e] = hash_table.bucket_range(key);
                                if (!b && !e) continue;

                                for (const auto* cur = b; cur != e; ++cur) {
                                    if (cur->key != key) continue;

                                    RowId left_idx = cur->value;

                                    for (int attr = 0; attr < static_cast<int>(output_attrs.size()); ++attr) {
                                        auto [col_idx, _dt] = output_attrs[attr];
                                        value_t val;

                                        if (col_idx < left.size()) {
                                            val = value_at(left[col_idx], left_idx);
                                        } else {
                                            val = value_at(right[col_idx - left.size()], right_idx);
                                        }
                                        out[attr].push_value(val);
                                    }

                                }
                            } else if (value.type != VALUE_NULL) {
                                throw std::runtime_error("wrong type of field");
                            }
                        }
                    }
                };
                std::vector<std::thread> threads;
                threads.reserve(num_threads);
                for (size_t tid = 0; tid < num_threads; ++tid) {
                    threads.emplace_back(probe_worker, tid);
                }
                for (auto& th : threads) th.join();
            }

            // Merge locals -> results in tid order 
            for (size_t tid = 0; tid < num_threads; ++tid) {
                for (size_t c = 0; c < results.size(); ++c) {
                    append_column(results[c], locals[tid][c]);
                }
            }

        } else {
            const auto& build_col = right[right_col];
            const auto& probe_col = left[left_col];

            // -------- Build side materialization --------
            std::vector<std::pair<T, RowId>> build_tuples;
            build_tuples.reserve(column_size(build_col));

            for (RowId right_idx = 0; right_idx < column_size(build_col); ++right_idx) {
                const auto& value = value_at(build_col, right_idx);
                if (value.type == VALUE_INT32) {
                    T key = value.data.int32;
                    build_tuples.emplace_back(key, right_idx);
                } else if (value.type != VALUE_NULL) {
                    throw std::runtime_error("wrong type of field");
                }
            }

            // -------- Parallel build of hashtable --------
            const size_t build_threads = choose_threads(build_tuples.size());
            auto hash_table = Unchained<T, RowId>::build_parallel(build_tuples, build_threads);

            // -------- Parallel probe + thread-local materialization --------
            const size_t probe_n = column_size(probe_col);
            const size_t num_threads = choose_threads(probe_n);

            std::vector<ExecuteResult> locals(num_threads);
            for (size_t tid = 0; tid < num_threads; ++tid) {
                locals[tid].reserve(output_attrs.size());
                for (auto [_, dt] : output_attrs) {
                    locals[tid].emplace_back(dt);
                }
            }

            {
                std::atomic<size_t> next_idx{0};
                const size_t chunk_size = 512;
                auto probe_worker = [&](size_t tid) {
                    auto& out = locals[tid];
                    while (true) {
                        size_t my_idx = next_idx.fetch_add(chunk_size);
                        if (my_idx >= probe_n) break;
                        size_t end = std::min(my_idx + chunk_size, probe_n);
                        for (RowId left_idx = my_idx; left_idx < end; ++left_idx) {
                            const auto& value = value_at(probe_col, left_idx);

                            if (value.type == VALUE_INT32) {
                                T key = value.data.int32;

                                auto [b, e] = hash_table.bucket_range(key);
                                if (!b && !e) continue;

                                for (const auto* cur = b; cur != e; ++cur) {
                                    if (cur->key != key) continue;

                                    RowId right_idx = cur->value;

                                    for (int attr = 0; attr < static_cast<int>(output_attrs.size()); ++attr) {
                                        auto [col_idx, _dt] = output_attrs[attr];
                                        value_t val;
                                        if (col_idx < left.size()) {
                                            val = value_at(left[col_idx], left_idx);
                                        } else {
                                            val = value_at(right[col_idx - left.size()], right_idx);
                                        }
                                        out[attr].push_value(val);
                                    }
                                }
                                
                            } else if (value.type != VALUE_NULL) {
                                throw std::runtime_error("wrong type of field");
                            }
                        }
                    }
                };
                std::vector<std::thread> threads;
                threads.reserve(num_threads);
                for (size_t tid = 0; tid < num_threads; ++tid) {
                    threads.emplace_back(probe_worker, tid);
                }
                for (auto& th : threads) th.join();
            }

            // Merge locals -> results in tid order 
            for (size_t tid = 0; tid < num_threads; ++tid) {
                for (size_t c = 0; c < results.size(); ++c) {
                    append_column(results[c], locals[tid][c]);
                }
            }
        }
    }
};

ExecuteResult execute_hash_join(const Plan& plan,
                               const JoinNode& join,
                               const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    auto left_idx = join.left;
    auto right_idx = join.right;

    auto left = execute_impl(plan, left_idx);
    auto right = execute_impl(plan, right_idx);

    ExecuteResult results;

    JoinAlgorithm join_algorithm{
        .build_left  = join.build_left,
        .left        = left,
        .right       = right,
        .results     = results,
        .left_col    = join.left_attr,
        .right_col   = join.right_attr,
        .output_attrs= output_attrs
    };

    join_algorithm.run<int32_t>();
    return results;
}

ExecuteResult execute_scan(const Plan& plan,
                           const ScanNode& scan,
                           const std::vector<std::tuple<size_t, DataType>>& output_attrs) {
    auto table_id = scan.base_table_id;
    auto& input = plan.inputs[table_id];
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
