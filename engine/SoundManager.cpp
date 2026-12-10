#include "SoundManager.h"

#include <iostream>

namespace ECSEngine {
SoundManager::SoundManager() = default;

void SoundManager::RegisterSound(const std::string& soundPath, const std::string& soundName) {
    sf::SoundBuffer buffer;
    if (!buffer.loadFromFile(soundPath)) {
        std::cerr << "SoundManager: unable to load " << soundPath << "\n";
        return;
    }
    mDedicated.erase(soundName);
    mBuffers.insert_or_assign(soundName, std::move(buffer));
}

sf::Sound& SoundManager::GetSound(const std::string& soundName) {
    auto voice = mDedicated.find(soundName);
    if (voice != mDedicated.end()) return voice->second;

    auto buffer = mBuffers.find(soundName);
    const sf::SoundBuffer& source = buffer != mBuffers.end() ? buffer->second : mSilentBuffer;
    return mDedicated.emplace(soundName, sf::Sound(source)).first->second;
}

void SoundManager::PlaySound(const std::string& soundName, float volume, float pitch) {
    auto buffer = mBuffers.find(soundName);
    if (buffer == mBuffers.end()) return;

    std::size_t chosen = mNextVoice;
    for (std::size_t i = 0; i < kVoiceCount; ++i) {
        std::size_t index = (mNextVoice + i) % kVoiceCount;
        if (!mVoices[index] || mVoices[index]->getStatus() != sf::Sound::Status::Playing) {
            chosen = index;
            break;
        }
    }
    mNextVoice = (chosen + 1) % kVoiceCount;

    std::optional<sf::Sound>& voice = mVoices[chosen];
    if (voice) {
        voice->stop();
        voice->setBuffer(buffer->second);
    } else {
        voice.emplace(buffer->second);
    }
    voice->setVolume(volume * mMasterVolume / 100.f);
    voice->setPitch(pitch);
    voice->play();
}
}
