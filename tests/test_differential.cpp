#include "../src/full_copy_store.hpp"
#include "../src/delta_chain_store.hpp"
#include "../src/persistent_tree_store.hpp"
#include <iostream>
#include <random>
#include <string>
#include <optional>
#include <exception>

using namespace std;

string display(optional<int> value)
{
    if (!value.has_value()) return "Missing";
    return to_string(value.value());
}

bool compareHistory(int keys, int updates, unsigned seed)
{
    FullCopyStore full(keys);
    DeltaChainStore delta(keys);
    PersistentTreeStore tree(keys);
    mt19937 randomNumber(seed);
    cout << "Seed " << seed << ", keys " << keys << ", updates " << updates << endl;

    // Create one update at a time and replay it on all three stores.
    for (int id = 1; id <= updates; ++id)
    {
        int parent = id - 1;
        if (id % 4 == 0)
            parent = randomNumber() % (id - 1); // Choose an older version.

        int key = randomNumber() % keys;
        int value = static_cast<int>(randomNumber() % 201) - 100;

        // Start with a predictable fork: V2 and V3 both inherit V1.
        if (id == 1) { parent = 0; key = 0; value = 30; }
        if (id == 2) { parent = 1; key = 0; value = 50; }
        if (id == 3) { parent = 1; key = keys - 1; value = 0; }

        int a = full.update(parent, key, value);
        int b = delta.update(parent, key, value);
        int c = tree.update(parent, key, value);
        if (a != id || b != id || c != id)
        {
            cerr << "Unexpected IDs at update " << id << ": " << a << ", " << b << ", " << c << endl;
            return false;
        }
    }

    // Revisit every snapshot after all later changes have been made.
    int checks = 0;
    for (int version = 0; version <= updates; ++version)
    {
        for (int key = 0; key < keys; ++key)
        {
            auto expected = full.get(version, key);
            auto deltaValue = delta.get(version, key);
            auto treeValue = tree.get(version, key);

            if (deltaValue != expected || treeValue != expected)
            {
                cerr << "[FAIL] V" << version << ", key " << key
                     << " | Full=" << display(expected)
                     << " Delta=" << display(deltaValue)
                     << " Tree=" << display(treeValue) << endl;
                return false;
            }
            ++checks;
        }
    }
    cout << "[PASS] " << checks << " version/key pairs" << endl;
    return true;
}

int main()
{
    try
    {
        if (!compareHistory(3, 3, 618)) return 1;
        if (!compareHistory(8, 2000, 42)) return 1;
        if (!compareHistory(31, 3000, 2026)) return 1;
        cout << "All histories matched." << endl;
        return 0;
    }
    catch (const exception& error)
    {
        cerr << "[FAIL] " << error.what() << endl;
        return 1;
    }
}
