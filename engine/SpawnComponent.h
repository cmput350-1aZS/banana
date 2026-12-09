#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include "Entity.h"

namespace ECSEngine {

// A spawner: SpawnSystem creates an entity at the owner's location every timeBetweenSpawns frames.
class SpawnComponent {
public:
    EntityID entityID;  // The owner whose location spawns appear at.
    std::string spawnType;
    SpriteID spawnTextureID;
    int timeToNextSpawn;    // Frames until the next spawn.
    int timeBetweenSpawns;  // Frames.
    int totalSpawns;        // Spawns left; the spawner stops at 0.

private:
};

}  // namespace ECSEngine
