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

namespace vaeron::core {
    InputManager::InputManager(GLFWwindow* window) : window_(window) {}

    bool InputManager::IsActionDown(Action action) const {
        int key = keybindMap.at(action);
        return glfwGetKey(window_, key) == GLFW_PRESS;
    }

    glm::dvec2 InputManager::CursorPos() const {
        glm::dvec2 pos = {};
        glfwGetCursorPos(window_, &pos.x, &pos.y);

        return pos;
    }

    void InputManager::Update() {
        if (firstMouse_) {
            lastMouse_  = CursorPos();
            firstMouse_ = false;
        }

        glm::dvec2 thisMouse = CursorPos();
        delta_               = thisMouse - lastMouse_;
        lastMouse_           = thisMouse;
    }
} // namespace vaeron::core
