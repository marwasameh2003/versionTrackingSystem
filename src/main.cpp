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
        if (versionID < 0 || versionID >= versions.size())
        {
            throw out_of_range("Version does not exist");
        }

        if (key < 0 || key >= versions.at(versionID).size())
        {
            throw out_of_range("Invalid key");
        }
    }

public:
    FullCopyStore()
    {
        versions.push_back({nullopt, nullopt, nullopt}); // starting with an initial version with 3 unset parameters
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
};
int main()
{
    FullCopyStore store;

    try
    {
        optional<int> result = store.get(0, 0);

        if (result.has_value())
        {
            cout << result.value() << endl;
        }
        else
        {
            cout << "Value is missing" << endl;
        }

        int v1 = store.update(0, 0, 30);

        cout << "V1 Timeout: "
             << store.get(v1, 0).value() << endl;

        int v2 = store.update(v1, 1, 0);

        cout << "V2 Retries: "
             << store.get(v2, 1).value() << endl;
    }
    catch (const out_of_range &error)
    {
        cout << "Error: " << error.what() << endl;
    }

    return 0;
}