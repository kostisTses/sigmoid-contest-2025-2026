#include <string>
#include <future>
#include <chrono>
#include "RobinHood.h"  
#include "acutest.h"   


static void test_insert_and_find_single(void) {
    RobinHood<int, std::string> hash_table(16);
    TEST_CHECK(hash_table.find(7) == hash_table.end());  
    hash_table.emplace(7, std::string("seven"));
    auto* v = hash_table.find(7);
    TEST_CHECK(v != hash_table.end());
    if (v) TEST_CHECK(*v == "seven");
}

static void test_update_existing_key(void) {
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(42, 100);
    auto* v1 = hash_table.find(42);
    TEST_CHECK(v1 && *v1 == 100);
    hash_table.emplace(42, 999);
    auto* v2 = hash_table.find(42);
    TEST_CHECK(v2 && *v2 == 999);
}

static void test_missing_key_returns_nullptr(void) {
    RobinHood<int, int> hash_table(16);
    hash_table.emplace(1, 111);
    hash_table.emplace(3, 333);
    TEST_CHECK(hash_table.find(2) == hash_table.end());   // 2 never inserted
}

static void test_no_changes_after_overwrite(void) {
    RobinHood<int, std::string> hash_table(16);
    hash_table.emplace(12, "k12");
    hash_table.emplace(13, "k13");
    hash_table.emplace(14, "k14");
    hash_table.emplace(13, "NEW");
    TEST_CHECK(hash_table.find(13) && *hash_table.find(13) == "NEW");
    TEST_CHECK(hash_table.find(12) && *hash_table.find(12) == "k12");
    TEST_CHECK(hash_table.find(14) && *hash_table.find(14) == "k14");
}

static void test_few_inserts_all_readable(void) {
    RobinHood<int, int> hash_table(8);
    hash_table.emplace(10, 100);
    hash_table.emplace(11, 121);
    hash_table.emplace(20, 400);
    hash_table.emplace(21, 441);
    hash_table.emplace(30, 900);
    TEST_CHECK(hash_table.find(10) && *hash_table.find(10) == 100);
    TEST_CHECK(hash_table.find(11) && *hash_table.find(11) == 121);
    TEST_CHECK(hash_table.find(20) && *hash_table.find(20) == 400);
    TEST_CHECK(hash_table.find(21) && *hash_table.find(21) == 441);
    TEST_CHECK(hash_table.find(30) && *hash_table.find(30) == 900);
}

/* static void test_rehash(void) {
    RobinHood<int, std::string> hash_table(4);
    hash_table.emplace(1, "a");
    hash_table.emplace(2, "b");
    hash_table.emplace(3, "c");  
    TEST_CHECK(hash_table.find(1) && *hash_table.find(1) == "a");
    TEST_CHECK(hash_table.find(2) && *hash_table.find(2) == "b");
    TEST_CHECK(hash_table.find(3) && *hash_table.find(3) == "c");
    hash_table.emplace(2, "B");
    TEST_CHECK(hash_table.find(2) && *hash_table.find(2) == "B");
}

static void test_rehash_detected_via_timeout(void) {
    using namespace std::chrono_literals;
    auto task = std::async(std::launch::async, [] {
        RobinHood<int, int> hash_table(4);
        hash_table.emplace(1, 10);
        hash_table.emplace(2, 20);
        hash_table.emplace(3, 30);
        hash_table.emplace(4, 40);
        hash_table.emplace(5, 50);
        return true;
    });

    // if rehash is disabled, it will hang
    auto status = task.wait_for(1s); 
    TEST_CHECK_(status == std::future_status::ready,
                "Rehash disabled");
    if (status == std::future_status::ready) {
        TEST_CHECK(task.get()); 
    }
}
 */


TEST_LIST = {
    { "insert_and_find_single",          test_insert_and_find_single },
    { "update_existing_key",             test_update_existing_key },
    { "missing_key_returns_nullptr",     test_missing_key_returns_nullptr },
    { "no_changes_after_overwrite",      test_no_changes_after_overwrite },
    { "few_inserts_all_readable",        test_few_inserts_all_readable },
/*     { "rehash", test_rehash },
    { "rehash_detected_via_timeout", test_rehash_detected_via_timeout }, */
    { NULL, NULL }
};
