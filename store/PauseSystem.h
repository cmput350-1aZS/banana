#pragma once

#include <iostream>
#include <memory>
#include <string>

#include "ECSEngine.h"
#include "Keyboard.h"
#include <SFML/Graphics/RenderWindow.hpp>

// Draws the pause screen. A placeholder box stands in until the pause pictures arrive.
template <typename... Components>
class PauseScreenSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("PauseScreenSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& windowManager = scene->GetWindowManager();
        windowManager.GetWindow()->clear();

        // A 400 x 200 banana-yellow box in the middle of the 1024 x 768 window
        windowManager.DebugDrawRect(ECSEngine::Rect{{312, 284}, 400, 200}, 255, 220, 0);

        bool EscIsDown = engine->GetKeys()[ECSEngine::Key::Escape];

        if (EscIsDown && !mEscWasDown) {
            return ECSEngine::kExit;
        }

        mEscWasDown = EscIsDown;

        return ECSEngine::kContinue;
    }

private:
    bool mEscWasDown = true;  // Esc is still held on the first pause frame; that is not a new press
};

template <typename... Components>
class PauseSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("PauseSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* /*scene*/) override {
        bool EscIsDown = engine->GetKeys()[ECSEngine::Key::Escape];

        if (EscIsDown && !mEscWasDown) {
            std::cout << "pause\n";
            auto scene = engine->MakeScene();
            scene->GetSystemManager().AddSystem(
                std::make_unique<PauseScreenSystem<Components...>>());
            engine->AddScene(scene);
        }

        mEscWasDown = EscIsDown;

        return ECSEngine::kContinue;
    }

private:
    bool mEscWasDown = false;
};
