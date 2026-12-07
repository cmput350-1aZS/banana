#pragma once

// The most bananas the player can carry. 3 is a playtest value; the HUD will size itself from it.
const int kMaxBananas = 3;

// How many bananas an entity is carrying. Only the player has one. GrabSystem adds to it; the
// throw and the HUD will read it.
struct BananaBagComponent {
    int held = 0;
    bool spaceWasDown = false;
};
