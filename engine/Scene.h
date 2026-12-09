#pragma once

#include "EntityManager.h"
#include "ShaderManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

template <typename... Components>
class EngineView;

/**
 * @brief What a scene reports after one frame; the engine pops it on kSceneDone.
 */
enum tSceneReturn { kSceneContinue, kSceneDone };

/**
 * @brief What the engine and systems may see of one scene: its entities, window view, shaders
 * and systems. ECSScene implements it, the same split as EngineView and ECSEngine.
 */
template <typename... Components>
class SceneView {
public:
    virtual ~SceneView() = default;

    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual SystemManager<Components...>& GetSystemManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;
    /** @brief Runs every system of this scene once; kSceneDone if a system asked to exit. */
    virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine) = 0;
    
};

/**
 * @brief One screen of the game, such as the menu or the play screen.
 *
 * It owns its entities, systems and window view (camera). Sprites, sounds and the frame time
 * are shared and come from the engine.
 */
template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    ~ECSScene() override = default;
    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }
    [[nodiscard]] tSceneReturn DoOneFrame(EngineView<Components...>* engine) override {
        if (!mSystemManager.Run(engine, this)) return kSceneDone;
        return kSceneContinue;
    }

private:
    // Private, so scenes are only created through the engine's MakeScene. The scene borrows the
    // engine's window and keeps its own camera.
    template <typename... T>
    friend class ECSEngine;
    ECSScene(WindowManager& windowManager) : mWindowManager(windowManager.GetWindow()) {}
    EntityManager<Components...> mEntityManager;
    SystemManager<Components...> mSystemManager;
    ShaderManager mShaderManager;
    WindowManager mWindowManager;
};

}  // namespace ECSEngine