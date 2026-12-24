#pragma once

#include <vector>
#include <optional>
#include <stdexcept>
#include <cstddef>

class DeltaChainStore
{
private:

    struct Version
    {
        int parentVersionID;
        int key;
        int value;
    };

    std::vector<Version> versions;

    int numberOfKeys; // since the versions size doesn't necessarily reflect the number of keys, we need to store it separately

    void validate(int versionID, int key) const
    {
        if (!versionExists(versionID))
        {
            throw std::out_of_range("Version does not exist");
        }

        if (key < 0 || key >= numberOfKeys)
        {
            throw std::out_of_range("Invalid key");
        }
    }

public:

    explicit DeltaChainStore(int capacity)
    {
        if (capacity <= 0)
        {
            throw std::invalid_argument(
                "Number of keys must be positive"
            );
        }

        numberOfKeys = capacity;

        versions.push_back({-1, -1, 0});
    }

    std::size_t getVersionCount() const
    {
        return versions.size();
    }

    bool versionExists(int versionID) const
    {
        return versionID >= 0 &&
               static_cast<std::size_t>(versionID) < versions.size();
    }
    std::optional<int> get(int versionID, int key) const
{
    validate(versionID, key);

    int currentVersion = versionID;

    while (currentVersion != 0)
    {
        if (versions.at(currentVersion).key == key)
        {
            return versions.at(currentVersion).value;
        }

        currentVersion =
            versions.at(currentVersion).parentVersionID;
    }

    return std::nullopt;
}
    int update(int parentVersionID, int key, int value)
{
    validate(parentVersionID, key);

    Version newVersion = {parentVersionID, key, value};

    versions.push_back(newVersion);

    return static_cast<int>(versions.size() - 1);
}
};