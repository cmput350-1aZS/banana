#pragma once

#include <array>
#include <bitset>
#include <string>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <algorithm>

#include "CameraComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>
#include <SFML/Graphics/VertexArray.hpp>

namespace ECSEngine {

// Draws all sprites in layer and depth order, batching consecutive sprites that share a shader
// into one draw call.
template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        auto& spriteManager = engine->GetSpriteManager();
        auto& windowManager = scene->GetWindowManager();

        auto window = windowManager.GetWindow();

        if (!window || !window->isOpen()) {
            return kContinue;
        }

        // Remember the camera position on the first frame so parallax starts from the
        // sprites' authored world positions instead of relying on a hardcoded camera value.
        if (!mHasReferenceCamera) {
            mReferenceCamera = windowManager.GetWorldCenter();
            mHasReferenceCamera = true;
        }

        std::vector<EntityID> backgroundSprites;
        std::vector<EntityID> foregroundSprites;
        std::vector<EntityID> collectibleBananas;
        std::vector<EntityID> onTopSprites;
        std::vector<EntityID> signSprites;
        std::vector<EntityID> screenSprites;

        for (const Entity& entity : entities) {
            EntityID id = entity.GetID();
            if (!entities.IsValid(id) || !entities.template HasComponent<SpriteComponent>(id)) {
                continue;
            }

            const auto& spriteComponent = entities.template GetComponent<SpriteComponent>(id);

            if (!spriteComponent.visible) {
                continue;
            }
            if (!spriteComponent.worldSpace) {
                screenSprites.push_back(id);
            } else if (spriteComponent.onTop) {
                onTopSprites.push_back(id);
            } else if (spriteComponent.layer < 10) {
                // Low layers are fixed background passes, such as the outside scenery and floor.
                backgroundSprites.push_back(id);
            } else if (spriteComponent.isParallaxSign) {
                signSprites.push_back(id);
            } else if (spriteComponent.isCollectibleBanana) {
                collectibleBananas.push_back(id);
            } else {
                foregroundSprites.push_back(id);
            }
        }

        // Keep background layers in their authored order.
        std::stable_sort(backgroundSprites.begin(), backgroundSprites.end(),
            [&entities](EntityID a, EntityID b) {
                return entities.template GetComponent<SpriteComponent>(a).layer <
                       entities.template GetComponent<SpriteComponent>(b).layer;
            });

        auto depthOf = [&entities](EntityID id) {
            const auto& sprite = entities.template GetComponent<SpriteComponent>(id);
            if (!entities.template HasComponent<LocationComponent>(id)) {
                return 0.0f;
            }

            const auto& loc = entities.template GetComponent<LocationComponent>(id).loc;
            return loc.y + sprite.bounds.topLeft.y + sprite.bounds.height;
        };

        // Sort all foreground world sprites together, even if their layers differ.
        // The layer is only a tie-breaker when two sprites have the same bottom edge.
        std::stable_sort(foregroundSprites.begin(), foregroundSprites.end(),
            [&entities, &depthOf](EntityID a, EntityID b) {
                float depthA = depthOf(a);
                float depthB = depthOf(b);

                if (depthA != depthB) {
                    return depthA < depthB;
                }

                return entities.template GetComponent<SpriteComponent>(a).layer <
                       entities.template GetComponent<SpriteComponent>(b).layer;
            });

        // Screen-space sprites are drawn last, in their layer order.
        std::stable_sort(screenSprites.begin(), screenSprites.end(),
            [&entities](EntityID a, EntityID b) {
                return entities.template GetComponent<SpriteComponent>(a).layer <
                       entities.template GetComponent<SpriteComponent>(b).layer;
            });

        window->clear();

        sf::VertexArray vertices(sf::PrimitiveType::Triangles);  // Corners waiting to be drawn.
        std::string batchShader;  // The shader the waiting corners use, "" for none.

        auto appendSprite = [&](EntityID id) {
            const auto& spriteComponent = entities.template GetComponent<SpriteComponent>(id);

            Point2D basePosition(0.0f, 0.0f);

            if (entities.template HasComponent<LocationComponent>(id)) {
                basePosition = entities.template GetComponent<LocationComponent>(id).loc;
            }

            Point2D drawPosition(basePosition.x + spriteComponent.bounds.topLeft.x,
                                 basePosition.y + spriteComponent.bounds.topLeft.y);

            if (spriteComponent.worldSpace) {
                Point2D cameraCenter = windowManager.GetWorldCenter();

                drawPosition.x +=
                    (cameraCenter.x - mReferenceCamera.x) *
                    (1.0f - spriteComponent.parallaxFactor);

                if (!spriteComponent.parallaxXOnly) {
                    drawPosition.y +=
                        (cameraCenter.y - mReferenceCamera.y) *
                        (1.0f - spriteComponent.parallaxFactor);
                }

                drawPosition = windowManager.WorldToWindow(drawPosition);
            }

            sf::Sprite sprite = spriteManager.GetSprite(spriteComponent.textureID);

            sf::IntRect sourceRect = sprite.getTextureRect();

            if (sourceRect.size.x <= 0 || sourceRect.size.y <= 0) {
                return;
            }

            float scaleX = spriteComponent.bounds.width / static_cast<float>(sourceRect.size.x);

            float scaleY =
                spriteComponent.bounds.height / static_cast<float>(sourceRect.size.y);

            if (spriteComponent.worldSpace) {
                const float worldScale = windowManager.GetWorldScale();

                if (worldScale <= 0.0f) {
                    return;
                }

                scaleX /= worldScale;
                scaleY /= worldScale;
            }

            float screenRight = drawPosition.x + static_cast<float>(sourceRect.size.x) * scaleX;
            float screenLeft = drawPosition.x;
            float screenTop = drawPosition.y;
            float screenBottom =
                drawPosition.y + static_cast<float>(sourceRect.size.y) * scaleY;

            // calculate the sprite center
            float centerX = (screenLeft + screenRight) / 2.0f;
            float centerY = (screenTop + screenBottom) / 2.0f;

            // convert degrees to radians
            float angle = spriteComponent.rotation * 3.14159265f / 180.0f;

            float cosAngle = std::cos(angle);
            float sinAngle = std::sin(angle);

            // rotate a point around the sprite center
            auto rotatePoint = [&](float x, float y) -> sf::Vector2f {
                float dx = x - centerX;
                float dy = y - centerY;

                return {
                    centerX + dx * cosAngle - dy * sinAngle,
                    centerY + dx * sinAngle + dy * cosAngle
                };
            };

            sf::Vector2f topLeftPosition = rotatePoint(screenLeft, screenTop);
            sf::Vector2f topRightPosition = rotatePoint(screenRight, screenTop);
            sf::Vector2f bottomLeftPosition = rotatePoint(screenLeft, screenBottom);
            sf::Vector2f bottomRightPosition = rotatePoint(screenRight, screenBottom);

            float sheetLeft = sourceRect.position.x;
            float sheetRight = sourceRect.position.x + sourceRect.size.x;
            float sheetTop = sourceRect.position.y;
            float sheetBottom = sourceRect.position.y + sourceRect.size.y;

            // One draw call can use only one shader, so draw the waiting batch when the shader
            // changes. Drawing in order keeps the layers right.
            if (spriteComponent.shaderName != batchShader) {
                DrawBatch(*window, vertices, spriteManager.GetTexture(),
                          scene->GetShaderManager().GetShader(batchShader));
                batchShader = spriteComponent.shaderName;
            }

            sf::Vertex topLeft;
            topLeft.position = topLeftPosition;
            topLeft.texCoords = {sheetLeft, sheetTop};
            vertices.append(topLeft);

            sf::Vertex topRight;
            topRight.position = topRightPosition;
            topRight.texCoords = {sheetRight, sheetTop};
            vertices.append(topRight);

            sf::Vertex bottomLeft;
            bottomLeft.position = bottomLeftPosition;
            bottomLeft.texCoords = {sheetLeft, sheetBottom};
            vertices.append(bottomLeft);

            sf::Vertex bottomRight;
            bottomRight.position = bottomRightPosition;
            bottomRight.texCoords = {sheetRight, sheetBottom};
            vertices.append(bottomRight);

            vertices.append(topRight);
            vertices.append(bottomLeft);
        };

        for (EntityID id : backgroundSprites) {
            appendSprite(id);
        }

        // draw furniture and player first
        for (EntityID id : foregroundSprites) {
            appendSprite(id);
        }

        // draw collectible bananas above furniture
        for (EntityID id : collectibleBananas) {
            appendSprite(id);
        }

        // On-top sprites (an employee's chase mark) go above everything in the store.
        for (EntityID id : onTopSprites) {
            appendSprite(id);
        }

        // draw signs above shelves and bananas
        for (EntityID id : signSprites) {
            appendSprite(id);
        }

        for (EntityID id : screenSprites) {
            appendSprite(id);
        }

        // Draw the last batch.
        DrawBatch(*window, vertices, spriteManager.GetTexture(),
                  scene->GetShaderManager().GetShader(batchShader));

        return kContinue;
    }

private:
    bool mHasReferenceCamera = false;
    Point2D mReferenceCamera{0.0f, 0.0f};

    // Draws the waiting corners with the atlas and shader (nullptr for none), then clears them.
    // Every sprite shader must name its texture "picture".
    static void DrawBatch(sf::RenderWindow& window, sf::VertexArray& vertices,
                          const sf::Texture& sheet, sf::Shader* shader) {
        sf::RenderStates states;
        states.texture = &sheet;

        if (shader != nullptr) {
            shader->setUniform("picture", sf::Shader::CurrentTexture);
            states.shader = shader;
        }

        window.draw(vertices, states);
        vertices.clear();
    }
};

}  // namespace ECSEngine
