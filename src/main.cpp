#include <iostream>
#include <vector>
#include <stdexcept>
#include <optional>
using namespace std;

class FullCopyStore
{
private:
    vector<vector<optional<int>>> versions;     // every version is a vector of integers representing the configuration parameters , optional<int> is used to represent the possibility of a parameter being unset or null in current version
    void validate(int versionID, int key) const // helper function to validate versionID and key whether they exist or not
    {
       if (!versionExists(versionID))
{
    throw out_of_range("Version does not exist");
}

        if (key < 0 || key >= versions.at(versionID).size())
        {
            throw out_of_range("Invalid key");
        }
    }

public:
explicit FullCopyStore(int numberOfKeys)
{
    if (numberOfKeys <= 0)
    {
        throw invalid_argument(
            "Number of keys must be positive"
        );
    }

    vector<optional<int>> initialVersion(numberOfKeys, nullopt);

    versions.push_back(initialVersion);
}

    int update(int parentVersion, int key, int value) // which version do we want to copy and update, which index/key , and what is the new value
    {
        validate(parentVersion, key);

        vector<optional<int>> newVersion = versions.at(parentVersion);

        newVersion.at(key) = value;

        versions.push_back(newVersion); // add it to the versions vector at the end to be the last version

        return versions.size() - 1; // representing the new version ID, which is the index of the last element in the versions vector
    }

    std::optional<int> get(int versionID, int key) const // const to ensure immutability
    {
        validate(versionID, key);

        return versions.at(versionID).at(key);
    }
size_t getVersionCount() const
{
    return versions.size();
}
bool versionExists(int versionID) const
{
    return versionID >= 0 &&
           static_cast<size_t>(versionID) < versions.size();
}
};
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
