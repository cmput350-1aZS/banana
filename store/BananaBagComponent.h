#pragma once

// The most bananas the player can carry.
const int kMaxBananas = 3;

// How many bananas an entity is carrying. Only the player has one.
struct BananaBagComponent {
    int held = 0;
    bool qWasDown = false;  // Q was held last frame, so a throw needs a fresh press.
};
