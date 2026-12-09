#pragma once

#include <initializer_list>
#include <string>

#include "Scene.h"

// Counts the seconds this scene has run and sends them to the animated shaders as "time".
// Only the scene's own frames count, so the blinking stops while the game is paused.
template <typename... Components>
class ShaderClockSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("ShaderClockSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* engine,
                                 ECSEngine::SceneView<Components...>* scene) override {
        mSeconds += engine->GetFrameTime();
        // Only shaders that declare "time": SFML prints an error for a uniform a shader lacks.
        for (const char* name : {"hit", "outline"}) {
            if (sf::Shader* shader = scene->GetShaderManager().GetShader(name)) {
                shader->setUniform("time", mSeconds);
            }
        }
        return ECSEngine::kContinue;
    }

private:
    float mSeconds = 0.0f;
};
