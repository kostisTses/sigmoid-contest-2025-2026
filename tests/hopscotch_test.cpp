#include "Hopscotch.h"
#include <iostream>
#include <string>
#include <vector>
#include <random>

#define PASS(msg) std::cout << "[PASS] " << msg << "\n"
#define FAIL(msg) std::cout << "[FAIL] " << msg << "\n"

void basic_insert_find() {
    std::cout << "=== Basic Insert & Find Tests ===\n";
    Hopscotch<int, std::string> table;

    table.insert(1, "apple");
    table.insert(2, "banana");
    table.insert(3, "cherry");

    auto res = table.find(2);
    if (res && *res == "banana") PASS("Find(2) works");
    else FAIL("Find(2) failed");

    res = table.find(4);
    if (!res) PASS("Find(4) correctly returns nullptr");
    else FAIL("Find(4) incorrectly found");

    res = table.find(1);
    if (res && *res == "apple") PASS("Find(1) works");
    else FAIL("Find(1) failed");

    std::cout << std::endl;
}

void collision_stress() {
    std::cout << "=== Collision Stress Test ===\n";
    std::cout << "--- Test 1: 100 keys into capacity-16 table ---\n";
    
    Hopscotch<int, int> table(16);
    
    for (int i = 0; i < 100; i++) {
        table.insert(i, i * 10);
    }
    
    int found = 0;
    for (int i = 0; i < 100; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 100) PASS("100/100 keys found after heavy collisions");
    else FAIL("Only " + std::to_string(found) + "/100 keys found");

    std::cout << std::endl;
}

void pathological_collisions() {
    std::cout << "=== Pathological Collision Patterns ===\n";
    std::cout << "--- Test 1: Keys that hash to same bucket (multiples of capacity) ---\n";
    
    Hopscotch<int, int> table(32);
    
    // Insert 150 keys that collide at bucket 0
    for (int i = 0; i < 150; i++) {
        table.insert(i * 32, i);  // All hash to bucket 0
    }
    
    int found = 0;
    for (int i = 0; i < 150; i++) {
        if (table.find(i * 32)) found++;
    }
    
    if (found == 150) PASS("150/150 colliding keys found");
    else FAIL("Only " + std::to_string(found) + "/150 colliding keys found");

    std::cout << "\n--- Test 2: Sequential collision chain ---\n";
    
    Hopscotch<int, int> table2(64);
    
    // Create a long collision chain
    for (int i = 0; i < 200; i++) {
        table2.insert(i * 64, i);  // All collide
    }
    
    found = 0;
    for (int i = 0; i < 200; i++) {
        if (table2.find(i * 64)) found++;
    }
    
    if (found == 200) PASS("200/200 sequential collisions handled");
    else FAIL("Only " + std::to_string(found) + "/200 found");

    std::cout << std::endl;
}

void wrap_around_test() {
    std::cout << "=== Wrap-Around (Circular Buffer) Tests ===\n";
    std::cout << "--- Test 1: Insert near end, wrap to beginning ---\n";
    
    Hopscotch<int, int> table(32);
    
    // Fill buckets 28-31 (near end)
    for (int i = 28; i < 32; i++) {
        table.insert(i, i * 100);
    }
    
    // Insert more that will wrap around
    for (int i = 0; i < 10; i++) {
        table.insert(i, i * 200);
    }
    
    int found = 0;
    for (int i = 28; i < 32; i++) {
        if (table.find(i)) found++;
    }
    for (int i = 0; i < 10; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 14) PASS("14/14 keys found across wrap boundary");
    else FAIL("Only " + std::to_string(found) + "/14 found");

    std::cout << std::endl;
}

void neighborhood_displacement() {
    std::cout << "=== Neighborhood Displacement Tests ===\n";
    std::cout << "--- Test 1: Force displacements beyond initial H ---\n";
    
    Hopscotch<int, int> table(16);  // H = log2(16) = 4
    
    // Insert many keys hashing to same bucket to force displacement
    for (int i = 0; i < 50; i++) {
        table.insert(i * 16 + 5, i);  // All hash to bucket 5
    }
    
    int found = 0;
    for (int i = 0; i < 50; i++) {
        if (table.find(i * 16 + 5)) found++;
    }
    
    if (found == 50) PASS("50/50 keys found after forced displacements");
    else FAIL("Only " + std::to_string(found) + "/50 found");

    std::cout << std::endl;
}

void large_scale_insert() {
    std::cout << "=== Large Scale Insertion Tests ===\n";
    std::cout << "--- Test 1: 500 sequential keys ---\n";
    
    Hopscotch<int, int> table(64);
    
    for (int i = 0; i < 500; i++) {
        table.insert(i, i * 3);
    }
    
    int found = 0;
    for (int i = 0; i < 500; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 500) PASS("500/500 sequential keys found");
    else FAIL("Only " + std::to_string(found) + "/500 found");

    std::cout << "\n--- Test 2: 1000 random keys ---\n";
    
    Hopscotch<int, int> table2(128);
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(0, 100000);
    
    std::vector<int> keys;
    for (int i = 0; i < 1000; i++) {
        int key = dist(rng);
        keys.push_back(key);
        table2.insert(key, i);
    }
    
    found = 0;
    for (int key : keys) {
        if (table2.find(key)) found++;
    }
    
    if (found == 1000) PASS("1000/1000 random keys found");
    else FAIL("Only " + std::to_string(found) + "/1000 found");

    std::cout << std::endl;
}

void negative_keys() {
    std::cout << "=== Negative Key Tests ===\n";
    
    Hopscotch<int, int> table(32);
    
    for (int i = -100; i < 0; i++) {
        table.insert(i, -i);
    }
    
    int found = 0;
    for (int i = -100; i < 0; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 100) PASS("100/100 negative keys found");
    else FAIL("Only " + std::to_string(found) + "/100 found");

    std::cout << std::endl;
}

void mixed_positive_negative() {
    std::cout << "=== Mixed Positive/Negative Keys ===\n";
    
    Hopscotch<int, int> table(64);
    
    for (int i = -200; i < 200; i++) {
        table.insert(i, i * i);
    }
    
    int found = 0;
    for (int i = -200; i < 200; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 400) PASS("400/400 mixed keys found");
    else FAIL("Only " + std::to_string(found) + "/400 found");

    std::cout << std::endl;
}

void sparse_keys() {
    std::cout << "=== Sparse Key Distribution ===\n";
    
    Hopscotch<int, int> table(32);
    
    // Keys with large gaps
    for (int i = 0; i < 300; i++) {
        table.insert(i * 1000, i);
    }
    
    int found = 0;
    for (int i = 0; i < 300; i++) {
        if (table.find(i * 1000)) found++;
    }
    
    if (found == 300) PASS("300/300 sparse keys found");
    else FAIL("Only " + std::to_string(found) + "/300 found");

    std::cout << std::endl;
}

void large_prime_keys() {
    std::cout << "=== Large Prime Number Keys ===\n";
    
    Hopscotch<int, int> table(64);
    
    for (int i = 0; i < 250; i++) {
        int key = 1000000007 + i * 17;  // Large primes
        table.insert(key, i);
    }
    
    int found = 0;
    for (int i = 0; i < 250; i++) {
        int key = 1000000007 + i * 17;
        if (table.find(key)) found++;
    }
    
    if (found == 250) PASS("250/250 large prime keys found");
    else FAIL("Only " + std::to_string(found) + "/250 found");

    std::cout << std::endl;
}

void string_keys() {
    std::cout << "=== String Key Tests ===\n";
    
    Hopscotch<std::string, int> table(32);
    
    std::vector<std::string> keys = {
        "apple", "banana", "cherry", "date", "elderberry",
        "fig", "grape", "honeydew", "kiwi", "lemon",
        "mango", "nectarine", "orange", "papaya", "quince"
    };
    
    for (size_t i = 0; i < keys.size(); i++) {
        table.insert(keys[i], static_cast<int>(i));
    }
    
    int found = 0;
    for (const auto& key : keys) {
        if (table.find(key)) found++;
    }
    
    if (found == static_cast<int>(keys.size())) {
        PASS(std::to_string(keys.size()) + "/" + std::to_string(keys.size()) + " string keys found");
    } else {
        FAIL("Only " + std::to_string(found) + "/" + std::to_string(keys.size()) + " found");
    }

    std::cout << std::endl;
}

void rehash_trigger() {
    std::cout << "=== Rehash Trigger Tests ===\n";
    std::cout << "--- Test 1: Force rehash with high load ---\n";
    
    Hopscotch<int, int> table(16);
    
    // Insert enough to trigger multiple rehashes
    for (int i = 0; i < 200; i++) {
        table.insert(i, i * 2);
    }
    
    int found = 0;
    for (int i = 0; i < 200; i++) {
        if (table.find(i)) found++;
    }
    
    if (found == 200) PASS("200/200 keys found after rehashing");
    else FAIL("Only " + std::to_string(found) + "/200 found after rehash");

    std::cout << std::endl;
}


void extreme_collisions() {
    std::cout << "=== Extreme Collision Test ===\n";
    std::cout << "--- All keys hash to bucket 0 ---\n";
    
    Hopscotch<int, int> table(128);
    
    // 500 keys all hashing to same bucket
    for (int i = 0; i < 500; i++) {
        table.insert(i * 128, i);
    }
    
    int found = 0;
    for (int i = 0; i < 500; i++) {
        if (table.find(i * 128)) found++;
    }
    
    if (found == 500) PASS("500/500 extreme collision keys found");
    else FAIL("Only " + std::to_string(found) + "/500 found");

    std::cout << std::endl;
}

int main() {
    std::cout << "\n=== Hopscotch Hashing Tests ===\n\n";

    basic_insert_find();
    collision_stress();
    pathological_collisions();
    wrap_around_test();
    neighborhood_displacement();
    large_scale_insert();
    negative_keys();
    mixed_positive_negative();
    sparse_keys();
    large_prime_keys();
    string_keys();
    rehash_trigger();
    extreme_collisions();

    std::cout << "=== All Tests Finished ===\n";
    std::cout << "\nNote: Watch console output for rehash frequency.\n";
    std::cout << "Too many rehashes may indicate hop_info bitmap issues.\n";
    
    return 0;
}
