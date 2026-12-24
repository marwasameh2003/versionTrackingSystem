#include <iostream>
#include "src/full_copy_store.hpp"

using namespace std;

int main()
{
    try
    {
        FullCopyStore store(3);

        cout << "Initial versions: "
             << store.getVersionCount() << endl;

        int v1 = store.update(0, 0, 30);

        int v2 = store.update(v1, 1, 3);

        int v3 = store.update(v1, 2, 100);

        cout << "Total versions: "
             << store.getVersionCount() << endl;

        cout << boolalpha; // to print boolean values as true/false instead of 1/0

        cout << "Version 2 exists: "
             << store.versionExists(2) << endl;

        cout << "Version 10 exists: "
             << store.versionExists(10) << endl;

        cout << "V2 retries: "
             << store.get(v2, 1).value() << endl;

        cout << "V3 retries exists: "
             << store.get(v3, 1).has_value() << endl;
    }
    catch (const out_of_range& error)
    {
        cout << "Error: " << error.what() << endl;
    }
    catch (const invalid_argument& error)
    {
        cout << "Error: " << error.what() << endl;
    }

    return 0;
}
