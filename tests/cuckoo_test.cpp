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

int main() {
    std::cout << "\n=== Cuckoo Hashing Tests ===\n\n";

    basic_tests();
    duplicate_inserts();
    collision_tests();
    rehash_test();

    std::cout << "=== Tests Finished ===\n";
    return 0;
}
