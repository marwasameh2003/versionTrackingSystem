#include "src/full_copy_store.hpp"
#include "src/delta_chain_store.hpp"
#include "src/persistent_tree_store.hpp"
#include <iostream>
#include <sstream>
#include <string>

using namespace std;

#include <limits>

bool readNumber(string prompt, int& n, int minimum, int maximum)
{
    string line, extra;
    while (cout << prompt && getline(cin, line))
    {
        istringstream input(line);
        if (input >> n && !(input >> extra) && n >= minimum && n <= maximum)
            return true;
        cout << "Enter an integer from " << minimum << " to " << maximum << endl;
    }
    return false;
}

template<class Store>
void run(Store& store, int keys)
{
    cout << "Empty V0. History lasts until exit.\n";
    while (true)
    {
        cout << "\n1. Update a key\n2. Get a value\n3. Show versions\n4. Exit\n";
        int choice, version, key, value;
        if (!readNumber("Choice: ", choice, 1, 4) || choice == 4)
            return;

        int last = static_cast<int>(store.getVersionCount() - 1);
        if (choice == 3)
        {
            cout << store.getVersionCount() << " retained, V0 through V" << last << endl;
            continue;
        }

        string prompt = choice == 1 ? "Parent version: " : "Version: ";
        if (!readNumber(prompt, version, 0, last)) return;
        if (!readNumber("Key: ", key, 0, keys - 1)) return;

        try
        {
            if (choice == 1)
            {
                if (!readNumber("New value: ", value, numeric_limits<int>::min(),
                                numeric_limits<int>::max())) return;
                int id = store.update(version, key, value);
                cout << "Created V" << id << " from V" << version << endl;
            }
            else
            {
                auto result = store.get(version, key);
                if (result.has_value())
                    cout << "Value: " << result.value() << endl;
                else
                    cout << "Missing" << endl;
            }
        }
        catch (const exception& error)
        {
            cout << "Error: " << error.what() << endl;
        }
    }
}

int main()
{
    cout << "Version Tracking System\n1. Full Copy\n2. Delta Chain\n3. Persistent Tree\n";
    int choice, keys;
    if (!readNumber("Store: ", choice, 1, 3)) return 0;
    if (!readNumber("Number of keys: ", keys, 1, 1000000)) return 0;

    if (choice == 1)
    {
        FullCopyStore store(keys);
        run(store, keys);
    }
    else if (choice == 2)
    {
        DeltaChainStore store(keys);
        run(store, keys);
    }
    else
    {
        PersistentTreeStore store(keys);
        run(store, keys);
    }
}
