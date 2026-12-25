#pragma once

#include <cstddef>
#include <limits>
#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

class PersistentTreeStore
{
private:
    struct Node
    {
        std::optional<int> value;
        std::shared_ptr<const Node> left;
        std::shared_ptr<const Node> right;

        // A leaf represents one key.
        explicit Node(int newValue)
            : value(newValue), left(nullptr), right(nullptr) {}

        // An internal node connects two ranges of keys.
        Node(std::shared_ptr<const Node> leftChild,
             std::shared_ptr<const Node> rightChild)
            : value(std::nullopt), left(leftChild), right(rightChild) {}
    };

    using NodePtr = std::shared_ptr<const Node>;
    std::vector<NodePtr> roots;  // roots[versionID] is the root of that snapshot.
    int numberOfKeys;

    void validate(int versionID, int key) const
    {
        if (!versionExists(versionID))
            throw std::out_of_range("Version does not exist");
        if (key < 0 || key >= numberOfKeys)
            throw std::out_of_range("Invalid key");
    }

    static NodePtr createLeaf(int value)
    {
        return NodePtr(new const Node(value));
    }

    static NodePtr createParent(const NodePtr& left, const NodePtr& right)
    {
        return NodePtr(new const Node(left, right));
    }

    // The inclusive range [low, high] shrinks with each call.
    NodePtr copyPath(const NodePtr& oldNode, int low, int high,
                     int key, int value) const
    {
        if (low == high)
            return createLeaf(value);

        // Copy the pointers only. The old nodes stay unchanged.
        NodePtr left = nullptr;
        NodePtr right = nullptr;
        if (oldNode)
        {
            left = oldNode->left;
            right = oldNode->right;
        }

        int mid = low + (high - low) / 2;

        // Replace one child and share the other child with the old version.
        if (key <= mid)
            left = copyPath(left, low, mid, key, value);
        else
            right = copyPath(right, mid + 1, high, key, value);

        return createParent(left, right);
    }

public:
    explicit PersistentTreeStore(int capacity)
    {
        if (capacity <= 0)
            throw std::invalid_argument("Number of keys must be positive");

        numberOfKeys = capacity;
        roots.push_back(nullptr);  // V0 has no assigned keys.
    }

    int update(int parentVersionID, int key, int value)
    {
        validate(parentVersionID, key);
        if (roots.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
            throw std::overflow_error("No version IDs left");

        NodePtr newRoot = copyPath(roots.at(parentVersionID),
                                   0, numberOfKeys - 1, key, value);
        roots.push_back(newRoot);
        return static_cast<int>(roots.size() - 1);
    }

    std::optional<int> get(int versionID, int key) const
    {
        validate(versionID, key);
        NodePtr current = roots.at(versionID);
        int low = 0;
        int high = numberOfKeys - 1;

        while (current && low < high)
        {
            int mid = low + (high - low) / 2;
            if (key <= mid)
            {
                current = current->left;
                high = mid;
            }
            else
            {
                current = current->right;
                low = mid + 1;
            }
        }

        if (!current)
            return std::nullopt;
        return current->value;
    }

    std::size_t getVersionCount() const
    {
        return roots.size();
    }

    bool versionExists(int versionID) const
    {
        return versionID >= 0 &&
               static_cast<std::size_t>(versionID) < roots.size();
    }
};
