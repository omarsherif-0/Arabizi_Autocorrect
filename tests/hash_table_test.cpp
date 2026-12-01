#include "HashTable.h"

#include <iostream>
#include <string>
#include <vector>

using namespace std;

namespace {

vector<string> makeKeys(int count) {
    const string stems[] = {"3ayez", "7abibi", "ma3lesh", "delwa2ty", "5alas", "sho8l", "ezayak", "kwayes"};
    vector<string> keys;
    for (int i = 0; i < count; ++i) {
        keys.push_back(stems[i % 8] + to_string(i));
    }
    return keys;
}

}

int main() {

    int failures = 0;
    auto check = [&failures](bool condition, const string& what) {
        if (!condition) {
            ++failures;
        cout << "  FAILED: " << what << '\n';
        }
    };
    HashTable<int> table;
    const vector<string> keys = makeKeys(2000);

    cout << "1. inserting 2000 keys\n";
    for (size_t i = 0; i < keys.size(); ++i) {
        check(table.insert(keys[i], static_cast<int>(i)), "insert " + keys[i]);
        check(table.stats().occupancy <= HashTable<int>::kMaxOccupancy + 1e-9, "occupancy limit kept");
    }
    check(!table.insert(keys[0], -1), "duplicate key rejected");
    check(table.size() == keys.size(), "size is 2000");
    for (size_t i = 0; i < keys.size(); ++i) {
        const int* value = table.find(keys[i]);
        check(value != nullptr && *value == static_cast<int>(i), "find " + keys[i]);
    }
    HashTableStats s = table.stats();
    cout << "   capacity " << s.capacity << ", load factor " << s.loadFactor << ", resizes " << s.resizeCount
              << ", average probes " << s.averageProbes << ", max probes " << s.maxProbes << '\n';

    cout << "2. deleting every other key, then searching for all the rest\n";
    for (size_t i = 0; i < keys.size(); i += 2) check(table.remove(keys[i]), "remove " + keys[i]);
    for (size_t i = 0; i < keys.size(); ++i) {
        const bool shouldExist = (i % 2 == 1);
        check(table.contains(keys[i]) == shouldExist, "after deletions, search for " + keys[i]);
    }
    check(!table.remove(keys[0]), "removing a missing key fails cleanly");
    s = table.stats();
    cout << "   " << s.entries << " keys left, " << s.tombstones << " tombstones\n";

    cout << "3. re-inserting deleted keys (reuses tombstones / triggers clean-up)\n";
    for (size_t i = 0; i < keys.size(); i += 2) check(table.insert(keys[i], 7), "re-insert " + keys[i]);
    for (const string& key : keys) check(table.contains(key), "final search for " + key);
    s = table.stats();
    cout << "   " << s.entries << " keys, " << s.tombstones << " tombstones, clean-ups " << s.cleanupCount << '\n';

    cout << "4. delete everything, table must be empty and searches must still terminate\n";
    for (const string& key : keys) check(table.remove(key), "remove all " + key);
    check(table.empty(), "table empty");
    check(!table.contains("3ayez"), "search in an all-tombstone table terminates");

    cout << "5. inserting new keys into a table full of tombstones (clean-up or growth)\n";
    const vector<string> fresh = makeKeys(6000);
    for (size_t i = 2000; i < fresh.size(); ++i) check(table.insert(fresh[i], 1), "insert fresh " + fresh[i]);
    for (size_t i = 2000; i < fresh.size(); ++i) check(table.contains(fresh[i]), "find fresh " + fresh[i]);
    s = table.stats();
    cout << "   " << s.entries << " keys, capacity " << s.capacity << ", tombstones " << s.tombstones
              << ", clean-ups " << s.cleanupCount << ", resizes " << s.resizeCount << '\n';

    cout << "6. insert/delete churn on a small table (tombstones must be cleaned up, not grow forever)\n";
    HashTable<int> churn;
    churn.insert("ana", 1);
    churn.insert("enta", 2);
    for (int i = 0; i < 5000; ++i) {
        const string key = "kelma" + to_string(i);
        check(churn.insert(key, i), "churn insert " + key);
        check(churn.remove(key), "churn remove " + key);
        check(churn.contains("ana") && churn.contains("enta"), "permanent keys survive churn");
    }
    s = churn.stats();
    cout << "   " << s.entries << " keys, capacity " << s.capacity << ", tombstones " << s.tombstones
              << ", clean-ups " << s.cleanupCount << ", resizes " << s.resizeCount << '\n';
    check(s.cleanupCount > 0 && s.capacity < 100, "churn handled by clean-ups instead of growth");

    cout << (failures == 0 ? "ALL CHECKS PASSED\n" : "SOME CHECKS FAILED\n");
    return failures == 0 ? 0 : 1;
}
