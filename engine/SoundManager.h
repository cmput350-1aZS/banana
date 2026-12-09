#pragma once

#include <unordered_map>

#include <SFML/Audio.hpp>

namespace ECSEngine {

// Loads sound files and keeps a playable sf::Sound for each, by name.
class SoundManager {
public:
    SoundManager() = default;
    ~SoundManager() = default;
    void RegisterSound(const std::string& soundPath, const std::string& soundName);
    sf::Sound& GetSound(const std::string& soundName);

private:
    std::unordered_map<std::string, sf::SoundBuffer> mSoundBuffers;
    std::unordered_map<std::string, sf::Sound> mSounds;
};

}  // namespace ECSEngine
