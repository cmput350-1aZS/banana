#pragma once

#include <unordered_map>

#include "MathUtil.h"
#include "SpriteManager.h"
#include "Entity.h"

namespace ECSEngine {

// A score shown as three digit sprites. digitTextureID holds the pictures for 0 to 9 and digitID
// the entities showing the hundreds, tens and ones; ScoreSystem keeps them in step with score.
class ScoreComponent {
public:
    int score;
    SpriteID digitTextureID[10];
    EntityID digitID[3];

private:
};

}  // namespace ECSEngine
