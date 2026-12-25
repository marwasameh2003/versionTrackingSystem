#include "../src/persistent_tree_store.hpp"
#include <iostream>
#include <string>
#include <stdexcept>

using namespace std;

int passed = 0;
int total = 0;

void test(string name, bool result)
{
    total++;
    if (result)
    {
        passed++;
        cout << "[PASS] " << name << endl;
    }
    else
    {
        cout << "[FAIL] " << name << endl;
    }
}

// Each test creates its own store. True means the expected behavior occurred.

// T01 Read unknown version
bool testInvalidVersion()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.get(1, 0);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T02 Update unknown version
bool testInvalidParent()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.update(1, 0, 30);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T03 Negative version
bool testNegativeVersion()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.get(-1, 0);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            // The read was rejected. Now check the update.
        }
        try
        {
            store.update(-1, 0, 30);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T04 Read invalid key
bool testInvalidReadKey()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.get(0, 50);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T05 Update invalid key
bool testInvalidUpdateKey()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.update(0, 50, 30);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T06 Negative key
bool testNegativeKey()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.get(0, -1);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            // The read was rejected. Now check the update.
        }
        try
        {
            store.update(0, -1, 30);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T07 Unset key after another key changes
bool testMissingKey()
{
    try
    {
        PersistentTreeStore store(3);
        int v = store.update(0, 0, 30);
        return !store.get(v, 1).has_value();
    }
    catch (...)
    {
        return false;
    }
}

// T08 Zero is a value
bool testZeroValue()
{
    try
    {
        PersistentTreeStore store(3);
        int v = store.update(0, 1, 0);
        return store.get(v, 1) == 0 && !store.get(0, 1).has_value();
    }
    catch (...)
    {
        return false;
    }
}

// T09 Bad parent leaves no version or ID gap
bool testFailedParentUpdate()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.update(9, 0, 1);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return !store.versionExists(1) && store.update(0, 0, 30) == 1;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T10 Historical reads
bool testHistoricalReads()
{
    try
    {
        PersistentTreeStore store(3);
        int v1 = store.update(0, 0, 30);
        int v2 = store.update(v1, 0, 60);
        return !store.get(0, 0).has_value() && store.get(v1, 0) == 30 && store.get(v2, 0) == 60;
    }
    catch (...)
    {
        return false;
    }
}

// T11 Branch inherits selected parent
bool testBranchParent()
{
    try
    {
        PersistentTreeStore store(3);
        int v1 = store.update(0, 0, 30);
        store.update(v1, 0, 60);
        int branch = store.update(v1, 1, 5);
        return store.get(branch, 0) == 30 && store.get(branch, 1) == 5;
    }
    catch (...)
    {
        return false;
    }
}

// T12 Repeated updates preserve every value
bool testRepeatedUpdates()
{
    try
    {
        PersistentTreeStore store(1);
        for (int i = 1; i <= 100; ++i)
            if (store.update(i - 1, 0, -i) != i) return false;
        for (int i = 1; i <= 100; ++i)
            if (store.get(i, 0) != -i) return false;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

// T13 Negative capacity
bool testNegativeSize()
{
    try
    {
        try
        {
            PersistentTreeStore store(-5);
            return false; // The operation should have thrown an exception.
        }
        catch (const invalid_argument&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T14 Zero capacity
bool testZeroSize()
{
    try
    {
        try
        {
            PersistentTreeStore store(0);
            return false; // The operation should have thrown an exception.
        }
        catch (const invalid_argument&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T15 Last valid key
bool testLastKey()
{
    try
    {
        PersistentTreeStore store(1000);
        int v = store.update(0, 999, 500);
        return store.get(v, 999) == 500;
    }
    catch (...)
    {
        return false;
    }
}

// T16 Key equal to capacity
bool testKeyAtCapacity()
{
    try
    {
        PersistentTreeStore store(3);
        try
        {
            store.get(0, 3);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            // The read was rejected. Now check the update.
        }
        try
        {
            store.update(0, 3, 1);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return true;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T17 One key
bool testSingleKey()
{
    try
    {
        PersistentTreeStore store(1);
        int v = store.update(0, 0, 7);
        return store.get(v, 0) == 7;
    }
    catch (...)
    {
        return false;
    }
}

// T18 All keys initially missing
bool testInitiallyMissing()
{
    try
    {
        PersistentTreeStore store(10);
        for (int k = 0; k < 10; ++k)
            if (store.get(0, k).has_value()) return false;
        return true;
    }
    catch (...)
    {
        return false;
    }
}

// T19 Initial version count
bool testInitialCount()
{
    try
    {
        PersistentTreeStore store(3);
        return store.getVersionCount() == 1 && store.versionExists(0);
    }
    catch (...)
    {
        return false;
    }
}

// T20 One new version per update
bool testCountAfterUpdate()
{
    try
    {
        PersistentTreeStore store(3);
        int v = store.update(0, 0, 30);
        return v == 1 && store.getVersionCount() == 2;
    }
    catch (...)
    {
        return false;
    }
}

// T21 Retained versions exist
bool testRetainedVersions()
{
    try
    {
        PersistentTreeStore store(3);
        store.update(0, 1, 5);
        return store.versionExists(0) && store.versionExists(1);
    }
    catch (...)
    {
        return false;
    }
}

// T22 Unknown version
bool testUnknownVersion()
{
    try
    {
        PersistentTreeStore store(3);
        return !store.versionExists(1);
    }
    catch (...)
    {
        return false;
    }
}

// T23 Negative version does not exist
bool testNegativeVersionExists()
{
    try
    {
        PersistentTreeStore store(3);
        return !store.versionExists(-1);
    }
    catch (...)
    {
        return false;
    }
}

// T24 Branch isolation
bool testBranchIsolation()
{
    try
    {
        PersistentTreeStore store(3);
        int parent = store.update(0, 0, 30);
        int left = store.update(parent, 1, 3);
        int right = store.update(parent, 2, 100);
        return store.get(left, 1) == 3 && !store.get(left, 2).has_value()
            && store.get(right, 2) == 100 && !store.get(right, 1).has_value()
            && !store.get(parent, 1).has_value() && !store.get(parent, 2).has_value();
    }
    catch (...)
    {
        return false;
    }
}

// T25 Failed key update preserves count and contents
bool testFailedKeyUpdate()
{
    try
    {
        PersistentTreeStore store(3);
        int v = store.update(0, 0, 30);
        auto before = store.getVersionCount();
        try
        {
            store.update(v, 3, 99);
            return false; // The operation should have thrown an exception.
        }
        catch (const out_of_range&)
        {
            return store.getVersionCount() == before && store.get(v, 0) == 30;
        }
    }
    catch (...)
    {
        return false;
    }
}

// T26 Changing the left leaf must preserve both the old leaf and its sibling.
bool testTwoKeys()
{
    try
    {
        PersistentTreeStore store(2);
        int v1 = store.update(0, 0, 30);
        int v2 = store.update(v1, 1, 10);
        int v3 = store.update(v2, 0, 50);

        return store.get(v2, 0) == 30 && store.get(v3, 0) == 50 &&
               store.get(v2, 1) == 10 && store.get(v3, 1) == 10;
    }
    catch (...)
    {
        return false;
    }
}

// T27 The range 0..4 splits into 0..2 and 3..4.
bool testUnevenSplit()
{
    try
    {
        PersistentTreeStore store(5);
        int v1 = store.update(0, 2, 12);
        int v2 = store.update(v1, 3, 13);
        int v3 = store.update(v2, 4, 14);
        int branch = store.update(v2, 2, 22);
        return store.get(v3, 2) == 12 && store.get(v3, 3) == 13 &&
               store.get(v3, 4) == 14 && store.get(branch, 2) == 22 &&
               store.get(branch, 3) == 13 && !store.get(branch, 4).has_value();
    }
    catch (...)
    {
        return false;
    }
}

// T28 An untouched subtree must read as missing, even next to a stored zero.
bool testSparseKeys()
{
    try
    {
        PersistentTreeStore store(1000000);
        int v1 = store.update(0, 999999, 0);
        int v2 = store.update(v1, 0, -1);
        return !store.get(v1, 0).has_value() && store.get(v2, 0) == -1 &&
               !store.get(v2, 500000).has_value() &&
               !store.get(v2, 999998).has_value() && store.get(v2, 999999) == 0;
    }
    catch (...)
    {
        return false;
    }
}

int main()
{
    test("T01 Read unknown version", testInvalidVersion());
    test("T02 Update unknown version", testInvalidParent());
    test("T03 Negative version", testNegativeVersion());
    test("T04 Read invalid key", testInvalidReadKey());
    test("T05 Update invalid key", testInvalidUpdateKey());
    test("T06 Negative key", testNegativeKey());
    test("T07 Unset key after another key changes", testMissingKey());
    test("T08 Zero is a value", testZeroValue());
    test("T09 Bad parent leaves no version or ID gap", testFailedParentUpdate());
    test("T10 Historical reads", testHistoricalReads());
    test("T11 Branch inherits selected parent", testBranchParent());
    test("T12 Repeated updates preserve every value", testRepeatedUpdates());
    test("T13 Negative capacity", testNegativeSize());
    test("T14 Zero capacity", testZeroSize());
    test("T15 Last valid key", testLastKey());
    test("T16 Key equal to capacity", testKeyAtCapacity());
    test("T17 One key", testSingleKey());
    test("T18 All keys initially missing", testInitiallyMissing());
    test("T19 Initial version count", testInitialCount());
    test("T20 One new version per update", testCountAfterUpdate());
    test("T21 Retained versions exist", testRetainedVersions());
    test("T22 Unknown version", testUnknownVersion());
    test("T23 Negative version does not exist", testNegativeVersionExists());
    test("T24 Branch isolation", testBranchIsolation());
    test("T25 Failed key update preserves count and contents", testFailedKeyUpdate());
    test("T26 Update one leaf and preserve the other", testTwoKeys());
    test("T27 Uneven range split and branching", testUnevenSplit());
    test("T28 Sparse keys and stored zero", testSparseKeys());

    cout << "Total: " << total << endl;
    cout << "Passed: " << passed << endl;
    cout << "Failed: " << total - passed << endl;

    return passed == total ? 0 : 1;
}
