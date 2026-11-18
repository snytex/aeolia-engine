/*
 * @file InputManager.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/Input/InputManager.h>
#include <GLFW/glfw3.h>
#include <glm/vec2.hpp>
#include <cassert>
#include <spdlog/spdlog.h>

namespace vaeron::core {
    InputManager::InputManager(GLFWwindow* window) : window_(window) {
        bindings_.fill(GLFW_KEY_UNKNOWN);
        for (auto [action, key] : keybindMap)
            bindings_.at(static_cast<size_t>(action)) = key;
    }

    void InputManager::OnKey(int key, int state) {
        if (key < 0 || key >= static_cast<int>(kKeyCount))
            return;

        if (state == GLFW_PRESS)
            current_.at(key) = true;
        else if (state == GLFW_RELEASE)
            current_.at(key) = false;
    }

    void InputManager::Update() {
        if (firstMouse_) {
            lastMouse_  = CursorPos();
            firstMouse_ = false;
        }

        glm::dvec2 thisMouse = CursorPos();
        delta_               = thisMouse - lastMouse_;
        lastMouse_           = thisMouse;

        previous_ = current_;
    }

    bool InputManager::IsDown(Action action) const {
        const auto key = bindings_.at(static_cast<size_t>(action));
        return current_.at(key);
    }

    bool InputManager::IsPressed(Action action) const {
        const auto key = bindings_.at(static_cast<size_t>(action));
        return !previous_.at(key) && current_.at(key);
    }

    bool InputManager::IsReleased(Action action) const {
        const auto key = bindings_.at(static_cast<size_t>(action));
        return previous_.at(key) && !current_.at(key);
    }

    glm::dvec2 InputManager::CursorPos() const {
        glm::dvec2 pos = {};
        glfwGetCursorPos(window_, &pos.x, &pos.y);

        return pos;
    }
} // namespace vaeron::core
