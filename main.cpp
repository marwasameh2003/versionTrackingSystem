#include <iostream>
#include "src/full_copy_store.hpp"
#include "src/delta_chain_store.hpp"
using namespace std;
int main()
{
    try
    {
        DeltaChainStore store(3);

        int v1 = store.update(0, 0, 30);

        int v2 = store.update(v1, 0, 50);

        int v3 = store.update(v1, 1, 10);

        int v4 = store.update(v2, 2, 100);

        int v5 = store.update(v3, 2, 200);

        cout << "V4 Key 0: "
             << store.get(v4, 0).value() << endl;

        cout << "V5 Key 0: "
             << store.get(v5, 0).value() << endl;

        auto result = store.get(v4, 1);

        if (result.has_value())
        {
            cout << "V4 Key 1: "
                 << result.value() << endl;
        }
        else
        {
            cout << "V4 Key 1: Missing" << endl;
        }

        cout << "Total versions: "
             << store.getVersionCount() << endl;
    }
    catch (const exception& error)
    {
        cout << "Error: " << error.what() << endl;
        return 1;
    }

    return 0;
}