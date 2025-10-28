#include "Cuckoo.h"
#include <iostream>
#include <string>

#define PASS(msg) std::cout << "[PASS] " << msg << "\n"
#define FAIL(msg) std::cout << "[FAIL] " << msg << "\n"

void basic_tests() {
    std::cout << "=== Basic Insert & Find Tests ===\n";
    Cuckoo<int, std::string> table;

    table.insert(1, "apple");
    table.insert(2, "banana");
    table.insert(3, "cherry");

    auto res = table.find(2);
    if (res && *res == "banana") PASS("Find(2) works");
    else FAIL("Find(2) failed");

    res = table.find(4);
    if (!res) PASS("Find(4) correctly not found");
    else FAIL("Find(4) incorrectly found");

    std::cout << std::endl;
}

void duplicate_inserts() {
    std::cout << "=== Duplicate Inserts ===\n";
    Cuckoo<int, std::string> table;

    table.insert(10, "first");
    table.insert(10, "second");  // same key again

    auto res = table.find(10);
    if (res) {
        std::cout << "Value = " << *res << "\n";
        PASS("Duplicate insert handled (key not lost)");
    } else {
        FAIL("Duplicate insert caused loss of key");
    }

    std::cout << std::endl;
}

void collision_tests() {
    std::cout << "=== Collision & Swapping Tests ===\n";
    // Small table to force collisions
    Cuckoo<int, std::string> table(4);

    table.insert(1, "A");
    table.insert(5, "B");
    table.insert(9, "C");
    table.insert(13, "D");

    int found = 0;
    for (int k : {1, 5, 9, 13}) {
        auto res = table.find(k);
        if (res) found++;
    }

    if (found == 4) PASS("All colliding keys found correctly");
    else FAIL("Missing keys after collisions");

    std::cout << std::endl;
}

void rehash_test() {
    std::cout << "=== Rehash Trigger Test ===\n";
    Cuckoo<int, std::string> table(4);

    for (int i = 0; i < 20; i++) {
        table.insert(i, "v" + std::to_string(i));
    }

    int found = 0;
    for (int i = 0; i < 20; i++) {
        if (table.find(i)) found++;
    }

    if (found == 20) PASS("All keys survived rehash");
    else FAIL("Keys lost during rehash");

    std::cout << std::endl;
}

void switch_count_test() {
    std::cout << "=== Switch/Kick-out Count Test ===\n";
    
    // Test 1: Many insertions into small table
    std::cout << "--- Test 1: 100 insertions into capacity-16 table ---\n";
    Cuckoo<int, int> table1(16);
    
    for (int i = 0; i < 100; i++) {
        table1.insert(i, i * 10);
    }
    
    int found1 = 0;
    for (int i = 0; i < 100; i++) {
        if (table1.find(i)) found1++;
    }
    
    if (found1 == 100) {
        PASS("100/100 keys found in small table");
    } else {
        FAIL("Only " + std::to_string(found1) + "/100 keys found");
    }
    
    // Test 2: Even more insertions
    std::cout << "\n--- Test 2: 500 insertions into capacity-32 table ---\n";
    Cuckoo<int, int> table2(32);
    
    for (int i = 0; i < 500; i++) {
        table2.insert(i, i * 2);
    }
    
    int found2 = 0;
    for (int i = 0; i < 500; i++) {
        if (table2.find(i)) found2++;
    }
    
    if (found2 == 500) {
        PASS("500/500 keys found");
    } else {
        FAIL("Only " + std::to_string(found2) + "/500 keys found");
    }
    
    // Test 3: Pathological collision pattern (multiples of capacity)
    std::cout << "\n--- Test 3: 200 colliding keys (multiples of 16) ---\n";
    Cuckoo<int, int> table3(16);
    
    for (int i = 0; i < 200; i++) {
        table3.insert(i * 16, i);  // All hash to same initial positions
    }
    
    int found3 = 0;
    for (int i = 0; i < 200; i++) {
        if (table3.find(i * 16)) found3++;
    }
    
    if (found3 == 200) {
        PASS("200/200 pathological keys found");
    } else {
        FAIL("Only " + std::to_string(found3) + "/200 pathological keys found");
    }
    
    // Test 4: Large prime numbers
    std::cout << "\n--- Test 4: 300 large prime-like numbers ---\n";
    Cuckoo<int, int> table4(64);
    
    for (int i = 0; i < 300; i++) {
        int key = 1000000007 + i * 17;  // Large primes
        table4.insert(key, i);
    }
    
    int found4 = 0;
    for (int i = 0; i < 300; i++) {
        int key = 1000000007 + i * 17;
        if (table4.find(key)) found4++;
    }
    
    if (found4 == 300) {
        PASS("300/300 large prime keys found");
    } else {
        FAIL("Only " + std::to_string(found4) + "/300 large prime keys found");
    }
    
    // Test 5: Sequential insertions with high load
    std::cout << "\n--- Test 5: 1000 sequential keys, capacity-128 ---\n";
    Cuckoo<int, int> table5(128);
    
    for (int i = 0; i < 1000; i++) {
        table5.insert(i, i * i);
    }
    
    int found5 = 0;
    for (int i = 0; i < 1000; i++) {
        if (table5.find(i)) found5++;
    }
    
    if (found5 == 1000) {
        PASS("1000/1000 sequential keys found");
    } else {
        FAIL("Only " + std::to_string(found5) + "/1000 sequential keys found");
    }
    
    // Test 6: Negative keys
    std::cout << "\n--- Test 6: 150 negative keys ---\n";
    Cuckoo<int, int> table6(32);
    
    for (int i = -150; i < 0; i++) {
        table6.insert(i, -i);
    }
    
    int found6 = 0;
    for (int i = -150; i < 0; i++) {
        if (table6.find(i)) found6++;
    }
    
    if (found6 == 150) {
        PASS("150/150 negative keys found");
    } else {
        FAIL("Only " + std::to_string(found6) + "/150 negative keys found");
    }
    
    // Test 7: Mixed positive/negative/zero
    std::cout << "\n--- Test 7: 400 mixed keys (neg/zero/pos) ---\n";
    Cuckoo<int, int> table7(64);
    
    for (int i = -200; i < 200; i++) {
        table7.insert(i, i * 3);
    }
    
    int found7 = 0;
    for (int i = -200; i < 200; i++) {
        if (table7.find(i)) found7++;
    }
    
    if (found7 == 400) {
        PASS("400/400 mixed keys found");
    } else {
        FAIL("Only " + std::to_string(found7) + "/400 mixed keys found");
    }
    
    // Test 8: Sparse keys (large gaps)
    std::cout << "\n--- Test 8: 250 sparse keys (gaps of 1000) ---\n";
    Cuckoo<int, int> table8(32);
    
    for (int i = 0; i < 250; i++) {
        table8.insert(i * 1000, i);
    }
    
    int found8 = 0;
    for (int i = 0; i < 250; i++) {
        if (table8.find(i * 1000)) found8++;
    }
    
    if (found8 == 250) {
        PASS("250/250 sparse keys found");
    } else {
        FAIL("Only " + std::to_string(found8) + "/250 sparse keys found");
    }

    std::cout << "\n--- Summary ---\n";
    std::cout << "Check console output above for 'rehashing for depth' messages.\n";
    std::cout << "If many appear, MAX_SWITCHES may be too low or hash functions need improvement.\n";

    std::cout << std::endl;
}

int main() {
    std::cout << "\n=== Cuckoo Hashing Tests ===\n\n";

    basic_tests();
    duplicate_inserts();
    collision_tests();
    rehash_test();
    switch_count_test();

    std::cout << "=== Tests Finished ===\n";
    return 0;
}
