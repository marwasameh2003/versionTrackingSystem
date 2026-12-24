#pragma once

#include <vector>
#include <optional>
#include <stdexcept>
#include <utility>
#include <cstddef>

class FullCopyStore
{
private:
    std::vector<std::vector<std::optional<int>>> versions;

    void validate(int versionID, int key) const
    {
        if (!versionExists(versionID))
        {
            throw std::out_of_range("Version does not exist");
        }

        if (key < 0 ||
            static_cast<std::size_t>(key) >= versions.at(versionID).size())
        {
            throw std::out_of_range("Invalid key");
        }
    }

public:
    explicit FullCopyStore(int numberOfKeys)
    {
        if (numberOfKeys <= 0)
        {
            throw std::invalid_argument(
                "Number of keys must be positive"
            );
        }

        std::vector<std::optional<int>> initialVersion(
            numberOfKeys, std::nullopt
        );

        versions.push_back(std::move(initialVersion));
    }

    int update(int parentVersion, int key, int value)
    {
        validate(parentVersion, key);

        std::vector<std::optional<int>> newVersion =
            versions.at(parentVersion);

        newVersion.at(key) = value;

        versions.push_back(std::move(newVersion));

        return static_cast<int>(versions.size() - 1);
    }

    std::optional<int> get(int versionID, int key) const
    {
        validate(versionID, key);

        return versions.at(versionID).at(key);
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
};