#include "ShaderManager.h"

#include <fstream>
#include <iostream>
#include <sstream>

namespace ECSEngine {
namespace {
bool ReadFile(const std::string& path, std::string& out) {
    std::ifstream in(path);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    out = ss.str();
    return true;
}
}

bool ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName) {
    auto [it, inserted] = mShaders.try_emplace(shaderName);
    Entry& entry = it->second;
    if (!inserted && entry.loaded) return true;

    if (!sf::Shader::isAvailable()) {
        std::cerr << "ShaderManager: shaders are not supported, '" << shaderName
                  << "' disabled\n";
        return false;
    }

    std::string vertex, fragment;
    const bool hasVertex = ReadFile(shaderPath + ".vert", vertex);
    if (!ReadFile(shaderPath + ".frag", fragment)) {
        std::cerr << "ShaderManager: missing fragment shader " << shaderPath << ".frag\n";
        return false;
    }

    bool ok;
    if (hasVertex) {
        ok = entry.shader.loadFromMemory(vertex, fragment);
    } else {
        ok = entry.shader.loadFromMemory(fragment, sf::Shader::Type::Fragment);
    }
    if (!ok) {
        std::cerr << "ShaderManager: failed to compile shader '" << shaderName << "'\n";
        return false;
    }
    entry.source = vertex + "\n" + fragment;
    entry.loaded = true;
    return true;
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    if (it == mShaders.end() || !it->second.loaded) return nullptr;
    return &it->second.shader;
}

void ShaderManager::SetStandardUniforms(float time) {
    for (auto& [name, entry] : mShaders) {
        if (!entry.loaded) continue;
        if (entry.source.find("uTime") != std::string::npos) entry.shader.setUniform("uTime", time);
        if (entry.source.find("uTexture") != std::string::npos)
            entry.shader.setUniform("uTexture", sf::Shader::CurrentTexture);
    }
}
}
