
#pragma once

#include <algorithm>
#include <random>
#include <string>

#include "CameraComponent.h"
#include "CameraFollowerComponent.h"
#include "CameraShakeComponent.h"
#include "Entity.h"
#include "EntityManager.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("CameraSystem");
        return name;
    }

    tSystemReturn Run(
        EngineView<Components...>* /*engine*/,
        SceneView<Components...>* scene
    ) override {

        auto& entities = scene->GetEntityManager();
        auto& windowManager = scene->GetWindowManager();

        CameraComponent* camera = nullptr;
        CameraShake* shake = nullptr;

        EntityID targetID = 0;
        bool foundFollower = false;

        // find camera and player
        for (const Entity& entity : entities) {
            const EntityID id = entity.GetID();

            if (!entities.IsValid(id)) {
                continue;
            }

            if (entities.template HasComponent<CameraComponent>(id)) {
                camera = &entities.template GetComponent<CameraComponent>(id);

                if (entities.template HasComponent<CameraShake>(id)) {
                    shake = &entities.template GetComponent<CameraShake>(id);
                }
            }

            if (entities.template HasComponent<CameraFollower>(id)) {
                targetID =
                    entities.template GetComponent<CameraFollower>(id).entityID;

                foundFollower = true;
            }
        }

        // check that the camera and player exist
        if (camera == nullptr ||
            !foundFollower ||
            !entities.IsValid(targetID) ||
            !entities.template HasComponent<LocationComponent>(targetID)) {
            return kContinue;
        }

        if (camera->worldUnitsPerPixel <= 0.0f ||
            camera->worldWidth <= 0.0f ||
            camera->worldHeight <= 0.0f) {
            return kContinue;
        }

        // check if player has camera shake
        if (entities.template HasComponent<CameraShake>(targetID)) {
            shake = &entities.template GetComponent<CameraShake>(targetID);
        }

        auto window = windowManager.GetWindow();

        if (!window || !window->isOpen()) {
            return kContinue;
        }

        const float windowWidth =
            static_cast<float>(window->getSize().x);

        const float windowHeight =
            static_cast<float>(window->getSize().y);

        if (windowWidth <= 0.0f || windowHeight <= 0.0f) {
            return kContinue;
        }

        // set camera zoom
        windowManager.SetWorldScale(camera->worldUnitsPerPixel);

        // get player's world position
        const Point2D playerPosition =
            entities.template GetComponent<LocationComponent>(targetID).loc;

        // calculate half of the visible world dimensions
        const float halfWidth =
            WindowManager::kVirtualWidth * camera->worldUnitsPerPixel / 2.0f;

        const float halfHeight =
            WindowManager::kVirtualHeight * camera->worldUnitsPerPixel / 2.0f;

        // follow player horizontally
        float desiredX = playerPosition.x;

        // follow player vertically
        float desiredY = playerPosition.y;

        // clamp horizontal camera position to store boundaries
        if (camera->worldWidth <= halfWidth * 2.0f) {
            // store is narrower than the screen
            desiredX = camera->worldWidth / 2.0f;
        } else {
            desiredX = std::clamp(
                desiredX,
                halfWidth,
                camera->worldWidth - halfWidth
            );
        }

        // clamp vertical camera position to store boundaries
        if (camera->worldHeight <= halfHeight * 2.0f) {
            // store is shorter than the screen
            desiredY = camera->worldHeight / 2.0f;
        } else {
            desiredY = std::clamp(
                desiredY,
                halfHeight,
                camera->worldHeight - halfHeight
            );
        }

        // update camera position
        camera->position.x = desiredX;
        camera->position.y = desiredY;

        Point2D cameraCenter = camera->position;

        // apply camera shake
        if (shake != nullptr && shake->frameLimit > 0) {
            static std::mt19937 generator(std::random_device{}());
            static std::uniform_real_distribution<float> distribution(-1.0f, 1.0f);

            cameraCenter.x += shake->offset.x * distribution(generator);
            cameraCenter.y += shake->offset.y * distribution(generator);

            --shake->frameLimit;
        }

        // update window camera
        windowManager.SetWorldCenter(cameraCenter);

        return kContinue;
    }
};

} // namespace ECSEngine
