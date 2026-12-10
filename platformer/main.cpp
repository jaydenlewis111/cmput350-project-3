// Usage: platformer [-path dir] [-level 1-3] [-script file] [-frames N] [-debug]

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "Assets.h"
#include "Game.h"
#include "Scenes.h"

namespace {
using Starhopper::Engine;

bool FileExists(const std::string& path) { return static_cast<bool>(std::ifstream(path)); }

std::string FindResourcePath(const std::string& requested, const std::string& exePath) {
    std::vector<std::string> candidates;
    if (!requested.empty()) {
        candidates.push_back(requested.back() == '/' ? requested : requested + "/");
    }
    std::string exeDir = exePath;
    const auto slash = exeDir.find_last_of('/');
    exeDir = slash == std::string::npos ? std::string(".") : exeDir.substr(0, slash);
    for (const std::string& c : {std::string("assets/"), std::string("../assets/"),
                                 std::string("../../assets/"), exeDir + "/assets/",
                                 exeDir + "/../assets/", exeDir + "/../../assets/"}) {
        candidates.push_back(c);
    }
    for (const std::string& c : candidates) {
        if (FileExists(c + "levels/level1.txt")) return c;
    }
    return candidates.front();
}

struct ScriptCommand {
    unsigned long frame;
    std::string command;
    std::string argument;
};

const std::map<std::string, sf::Keyboard::Key>& KeyNames() {
    using K = sf::Keyboard::Key;
    static const std::map<std::string, K> names = {
        {"Left", K::Left},   {"Right", K::Right},   {"Up", K::Up}, {"Down", K::Down},
        {"Space", K::Space}, {"Enter", K::Enter},   {"Escape", K::Escape},
        {"A", K::A},         {"D", K::D},           {"W", K::W},   {"S", K::S},
        {"P", K::P},         {"Z", K::Z},           {"F9", K::F9}};
    return names;
}

std::vector<ScriptCommand> LoadScript(const std::string& path) {
    std::vector<ScriptCommand> commands;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream ss(line);
        ScriptCommand cmd{0, "", ""};
        if (ss >> cmd.frame >> cmd.command) {
            ss >> cmd.argument;
            commands.push_back(cmd);
        }
    }
    if (commands.empty()) std::cerr << "Script " << path << " is empty or missing\n";
    return commands;
}
}

int main(int argc, char* argv[]) {
    std::string requestedPath, scriptPath;
    int startLevel = 0;
    unsigned long frameLimit = 0;
    bool debugKeys = false;
    for (int i = 1; i < argc; ++i) {
        const std::string flag = argv[i];
        const bool hasValue = i + 1 < argc;
        if (flag == "-debug") debugKeys = true;
        else if (flag == "-path" && hasValue) requestedPath = argv[++i];
        else if (flag == "-level" && hasValue) startLevel = std::atoi(argv[++i]);
        else if (flag == "-script" && hasValue) scriptPath = argv[++i];
        else if (flag == "-frames" && hasValue) frameLimit = std::strtoul(argv[++i], nullptr, 10);
        else {
            std::cerr << "Unknown option " << flag << "\nUsage: " << argv[0]
                      << " [-path resource_dir] [-level 1-3] [-script file] [-frames N] [-debug]\n";
        }
    }
    const std::string resourcePath = FindResourcePath(requestedPath, argv[0]);
    std::cout << "Using resource path: " << resourcePath << "\n";

    Engine engine(Starhopper::kWindowWidth, Starhopper::kWindowHeight, "Starhopper");

    auto ctx = std::make_shared<Starhopper::GameContext>();
    ctx->engine = &engine;
    ctx->resourcePath = resourcePath;
    ctx->debugKeys = debugKeys;
    Starhopper::LoadAssets(engine, resourcePath, ctx->assets);

    engine.AddScene(Starhopper::MakeMenuScene(ctx));
    if (startLevel >= 1 && startLevel <= Starhopper::kLevelCount) {
        ctx->startLevel = startLevel - 1;
        Starhopper::StartNewGame(ctx);
    }

    if (!scriptPath.empty()) {
        auto commands = std::make_shared<std::vector<ScriptCommand>>(LoadScript(scriptPath));
        auto pendingRelease = std::make_shared<std::vector<sf::Keyboard::Key>>();
        engine.SetFrameHook([commands, pendingRelease](Engine& e) {
            auto& input = e.GetInputManager();
            for (sf::Keyboard::Key key : *pendingRelease) input.SimulateRelease(key);
            pendingRelease->clear();
            for (const ScriptCommand& cmd : *commands) {
                if (cmd.frame != e.GetFrameCount()) continue;
                const auto key = KeyNames().find(cmd.argument);
                if (cmd.command == "press" && key != KeyNames().end()) {
                    input.SimulatePress(key->second);
                } else if (cmd.command == "release" && key != KeyNames().end()) {
                    input.SimulateRelease(key->second);
                } else if (cmd.command == "tap" && key != KeyNames().end()) {
                    input.SimulatePress(key->second);
                    pendingRelease->push_back(key->second);
                } else if (cmd.command == "shot") {
                    e.RequestScreenshot(cmd.argument);
                } else if (cmd.command == "quit") {
                    e.Quit();
                }
            }
        });
    }
    engine.SetFrameLimit(frameLimit);
    engine.Run();
    return 0;
}
