#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

// Loads fragment shaders from files and stores them by name.
class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    // Loads the fragment shader at shaderPath and stores it under shaderName. Asserts if the file
    // can't be loaded (release builds just return). If shaderName is already registered, the
    // first shader is kept.
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName);
    // Returns the shader stored under shaderName, or nullptr if there is none. The manager owns
    // it, so do not delete it.
    sf::Shader* GetShader(const std::string& shaderName);

private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
