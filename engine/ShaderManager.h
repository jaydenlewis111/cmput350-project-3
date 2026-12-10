#pragma once

#include <string>
#include <unordered_map>

#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {
// RegisterShader(path, name) loads <path>.frag and optional <path>.vert.
class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    ShaderManager(const ShaderManager&) = delete;
    ShaderManager& operator=(const ShaderManager&) = delete;

    bool RegisterShader(const std::string& shaderPath, const std::string& shaderName);
    // Valid for the manager's (scene's) lifetime; nullptr if missing or unsupported.
    sf::Shader* GetShader(const std::string& shaderName);

    void SetStandardUniforms(float time);

    template <typename T>
    void SetUniform(const std::string& shaderName, const std::string& uniform, const T& value) {
        auto it = mShaders.find(shaderName);
        if (it == mShaders.end() || !it->second.loaded) return;
        if (it->second.source.find(uniform) == std::string::npos) return;
        it->second.shader.setUniform(uniform, value);
    }

private:
    struct Entry {
        sf::Shader shader;
        std::string source;
        bool loaded = false;
    };
    std::unordered_map<std::string, Entry> mShaders;
};
}
