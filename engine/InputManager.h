#pragma once

#include <bitset>
#include <cstddef>
#include <initializer_list>

#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>

namespace ECSEngine {
class InputManager {
public:
    using Key = sf::Keyboard::Key;

    void BeginFrame() {
        mPressed.reset();
        mReleased.reset();
    }

    void HandleEvent(const sf::Event& event) {
        if (const auto* pressed = event.getIf<sf::Event::KeyPressed>()) {
            SimulatePress(pressed->code);
        } else if (const auto* released = event.getIf<sf::Event::KeyReleased>()) {
            SimulateRelease(released->code);
        } else if (event.is<sf::Event::FocusLost>()) {
            mDown.reset();
        }
    }

    bool IsDown(Key key) const { return Test(mDown, key); }
    bool WasPressed(Key key) const { return Test(mPressed, key); }
    bool WasReleased(Key key) const { return Test(mReleased, key); }

    bool IsAnyDown(std::initializer_list<Key> keys) const {
        for (Key k : keys)
            if (IsDown(k)) return true;
        return false;
    }
    bool WasAnyPressed(std::initializer_list<Key> keys) const {
        for (Key k : keys)
            if (WasPressed(k)) return true;
        return false;
    }
    bool WasAnyReleased(std::initializer_list<Key> keys) const {
        for (Key k : keys)
            if (WasReleased(k)) return true;
        return false;
    }

    void SimulatePress(Key key) {
        std::size_t i;
        if (!Index(key, i)) return;
        if (!mDown[i]) mPressed[i] = true;
        mDown[i] = true;
    }
    void SimulateRelease(Key key) {
        std::size_t i;
        if (!Index(key, i)) return;
        if (mDown[i]) mReleased[i] = true;
        mDown[i] = false;
    }

private:
    using Bits = std::bitset<sf::Keyboard::KeyCount>;

    static bool Index(Key key, std::size_t& out) {
        const int code = static_cast<int>(key);
        if (code < 0 || static_cast<unsigned>(code) >= sf::Keyboard::KeyCount) return false;
        out = static_cast<std::size_t>(code);
        return true;
    }
    static bool Test(const Bits& bits, Key key) {
        std::size_t i;
        return Index(key, i) && bits[i];
    }

    Bits mDown, mPressed, mReleased;
};
}
