#pragma once

#include <cstddef>
#include <vector>

// Anything that walks routes around the store (shoppers and employees). WalkSystem fills the
// route from NavGrid::FindRoute and walks it one square at a time at this walker's speed.
struct WalkerComponent {
    std::vector<int> route;  // squares from NavGrid::FindRoute; empty means "pick a new goal"
    std::size_t step = 0;    // the walker is walking toward route[step]
    float speed = 0;         // pixels per second
};
