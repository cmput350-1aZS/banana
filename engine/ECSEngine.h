#pragma once

#include <algorithm>
#include <memory>
#include <vector>

#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "EntityManager.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SoundManager.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"
#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/Window.hpp>

namespace ECSEngine {

/**
 * @brief What a system may see of the engine: the shared managers, the frame time and the scene
 * stack. Systems get an EngineView*, so they cannot run the engine loop.
 */
template <typename... Components>
class EngineView {
public:
    virtual SoundManager& GetSoundManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;

    /** @brief Seconds the previous frame took; 0 until the first frame is timed. */
    virtual float GetFrameTime() = 0;

    virtual const std::bitset<sf::Keyboard::ScancodeCount>& GetKeys() = 0;

    /** @brief True while collision boxes should be drawn (the D key toggles it). */
    virtual bool GetDebug() = 0;

    /** @brief The top scene, the one the engine runs this frame. The stack must not be empty. */
    virtual std::shared_ptr<SceneView<Components...>> GetScene() = 0;

    /**
     * @brief Creates an empty scene that shares the engine's window.
     *
     * It is not on the stack until it is passed to AddScene.
     */
    virtual std::shared_ptr<SceneView<Components...>> MakeScene() = 0;

    /** @brief Queues a scene; it goes on the stack at the end of the current frame. */
    virtual void AddScene(std::shared_ptr<SceneView<Components...>> scene) = 0;

    /**
     * @brief Pops the top scene right away.
     *
     * Run() already pops a scene that returns kSceneDone, so do not also call this for it.
     */
    virtual void PopScene() = 0;
};

/**
 * @brief Owns the shared managers and the scene stack, and runs the game loop.
 *
 * Each frame it handles events, times the frame, then runs the top scene once. A scene that
 * reports it is finished is popped.
 */
template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    ECSEngine(unsigned int width, unsigned int height, const std::string& name);
    ~ECSEngine();

    /** @brief Runs the game loop until the window closes or no scenes are left. */
    void Run();

    SoundManager& GetSoundManager() override { return mSoundManager; }

    SpriteManager& GetSpriteManager() override { return mSpriteManager; }

    WindowManager& GetWindowManager() override { return mWindowManager; }

    float GetFrameTime() override { return mFrameTime; }

    const std::bitset<sf::Keyboard::ScancodeCount>& GetKeys() override { return mKeys; }


    bool GetDebug() override { return debug; }

    std::shared_ptr<SceneView<Components...>> GetScene() override { return mScenes.back(); }

    std::shared_ptr<SceneView<Components...>> MakeScene() override {
        // new, not make_shared, because the ECSScene constructor is private.
        auto ptr = new ECSScene<Components...>(mWindowManager);
        return std::shared_ptr<ECSScene<Components...>>(ptr);
    }

    void AddScene(std::shared_ptr<SceneView<Components...>> scene) override {
        mNewScenes.push_back(scene);
    }

    void PopScene() override { mScenes.pop_back(); }

private:
    /** @brief Handles window and keyboard events. Returns false once the window is closed. */
    bool ProcessEvents();

    // The scene stack; the last element is the top scene, the one that runs.
    std::vector<std::shared_ptr<SceneView<Components...>>> mScenes;
    // Scenes added during a frame; Run() moves them onto mScenes after the pop.
    std::vector<std::shared_ptr<SceneView<Components...>>> mNewScenes;

    SpriteManager mSpriteManager;
    SoundManager mSoundManager;
    WindowManager mWindowManager;

    float mFrameTime = 0.0f;  // Seconds the previous frame took.
    sf::Clock mClock;         // Restarted every frame.

    // Unused debugging flags (pause and step).
    bool running, step;
    int debug = 0;

    std::bitset<sf::Keyboard::ScancodeCount> mKeys;
};

template <typename... Components>
ECSEngine<Components...>::ECSEngine(unsigned int width, unsigned int height,
                                    const std::string& name)
    : mWindowManager(width, height, name) {}

template <typename... Components>
ECSEngine<Components...>::~ECSEngine() {}

template <typename... Components>
void ECSEngine<Components...>::Run() {
    mWindowManager.GetWindow()->setFramerateLimit(60);

    // Restart so loading time is not counted in frame 1.
    mClock.restart();

    // Scenes added before Run() go on the stack first, so frame 1 has a top scene.
    mScenes.insert(mScenes.end(), mNewScenes.begin(), mNewScenes.end());
    mNewScenes.clear();

    while (ProcessEvents() && !mScenes.empty()) {
        // Capped at 1/30 s so a long stall cannot cause a huge step.
        mFrameTime = std::min(mClock.restart().asSeconds(), 1.0f / 30.0f);

        // Hold our own copy: the scene is popped from the stack below.
        auto scene = GetScene();
        auto result = scene->DoOneFrame(this);
        if (result == kSceneDone) {
            PopScene();
        }

        // Added after the pop, so the pop removes the finished scene, never a new one.
        mScenes.insert(mScenes.end(), mNewScenes.begin(), mNewScenes.end());
        mNewScenes.clear();

        mWindowManager.GetWindow()->display();
    }
}

template <typename... Components>
bool ECSEngine<Components...>::ProcessEvents() {
    auto window = mWindowManager.GetWindow();

    while (auto event = window->pollEvent()) {
        if (event->template is<sf::Event::Closed>()) {
            return false;
        }

        // update the viewport when the window changes size
        auto resized = event->template getIf<sf::Event::Resized>();
        if (resized) {
            mWindowManager.UpdateViewport();
        }
        auto pressed = event->template getIf<sf::Event::KeyPressed>();
        if (pressed) {
            if (pressed->scancode == sf::Keyboard::Scan::D) {
                debug = !debug;
            }

            mKeys.set(static_cast<size_t>(pressed->scancode), true);
        }

        auto released = event->template getIf<sf::Event::KeyReleased>();
        if (released) {
            mKeys.set(static_cast<size_t>(released->scancode), false);
        }
    }
    return true;
}

}  // namespace ECSEngine
