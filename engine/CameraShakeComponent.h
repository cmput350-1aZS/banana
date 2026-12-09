#pragma once

#include <unordered_map>

#include "Entity.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {
    
// Screen shake: while frameLimit > 0, the camera is jittered up to offset each frame.
struct CameraShake {
    int frameLimit;
    Point2D offset;
};

} 