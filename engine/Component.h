#pragma once

#include <cstddef>
#include <vector>


namespace ECSEngine {

// Dense storage for one component type, indexed by entity ID, with a free list for reuse.
template <typename T>
class ComponentStorage {
public:
    std::vector<T> mStorage;
    std::vector<bool> mValid;
    std::vector<size_t> mFreeList;
};

}  // namespace ECSEngine
