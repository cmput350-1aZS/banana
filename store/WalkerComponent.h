#pragma once

#include <cstddef>
#include <vector>

// Route-following state for anything that walks the store. WalkSystem fills and advances it.
struct WalkerComponent {
    std::vector<int> route;  // empty means "pick a new goal"
    std::size_t step = 0;    // index of the square in route being walked to
    float speed = 0;         // px/s
};
