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
};
int main()
{

    try
    {
            FullCopyStore store(-9);

        int v3 = store.update(0, 999, 500);

cout << "Last key: "
     << store.get(v3, 999).value() << endl;
    }
    catch (const out_of_range &error)
    {
        cout << "Error: " << error.what() << endl;
    }
    catch (const invalid_argument& error)
{
    cout << "Error: " << error.what() << endl;
}

    return 0;
}