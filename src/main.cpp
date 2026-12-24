#include <iostream>
#include <vector>
#include <stdexcept>
using namespace std;

class FullCopyStore
{
private:
    vector<vector<int>> versions;               // every version is a vector of integers representing the configuration parameters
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
        versions.push_back({30, 3, 100}); // assuming this is the initial configuration: timeout=30, retries=3, bufferSize=100
    }

    int update(int parentVersion, int key, int value) // which version do we want to copy and update, which index/key , and what is the new value
    {
        validate(parentVersion, key);

        vector<int> newVersion = versions.at(parentVersion);

        newVersion.at(key) = value;

        versions.push_back(newVersion); // add it to the versions vector at the end to be the last version

        return versions.size() - 1; // representing the new version ID, which is the index of the last element in the versions vector
    }

    int get(int versionID, int key) const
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
        cout << store.get(100, 0) << endl;
    }
    catch (const out_of_range &error)
    {
        cout << "Error: " << error.what() << endl;
    }

    cout << "Program is still running" << endl;
    return 0;
}