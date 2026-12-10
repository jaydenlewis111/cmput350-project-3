#pragma once

#include <array>
#include <optional>
#include <string>
#include <unordered_map>

#include <SFML/Audio.hpp>

namespace ECSEngine {
class SoundManager {
public:
    SoundManager();
    ~SoundManager() = default;
    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    void RegisterSound(const std::string& soundPath, const std::string& soundName);
    sf::Sound& GetSound(const std::string& soundName);

    void PlaySound(const std::string& soundName, float volume = 100.f, float pitch = 1.f);

    void SetMasterVolume(float volume) { mMasterVolume = volume; }

private:
    static constexpr std::size_t kVoiceCount = 16;

    sf::SoundBuffer mSilentBuffer;
    std::unordered_map<std::string, sf::SoundBuffer> mBuffers;
    std::unordered_map<std::string, sf::Sound> mDedicated;
    std::array<std::optional<sf::Sound>, kVoiceCount> mVoices;
    std::size_t mNextVoice = 0;
    float mMasterVolume = 60.f;
};
}
