/*
 * @file InputManager.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Input/InputBindings.h>
#include <glm/vec2.hpp>

struct GLFWwindow;

namespace vaeron::core {
    class InputManager {
    public:
        explicit InputManager(GLFWwindow* window);

        InputManager(const InputManager&)                = delete;
        InputManager& operator=(const InputManager&)     = delete;
        InputManager(InputManager&&) noexcept            = delete;
        InputManager& operator=(InputManager&&) noexcept = delete;

        [[nodiscard]] bool      IsActionDown(Action action) const;
        [[nodiscard]] glm::vec2 MouseDelta() const noexcept { return glm::vec2(delta_); }
        void                    Update();

    private:
        [[nodiscard]] glm::dvec2 CursorPos() const;

        GLFWwindow* window_     = nullptr;
        glm::dvec2  lastMouse_  = {};
        glm::dvec2  delta_      = {};
        bool        firstMouse_ = true;
    };
} // namespace vaeron::core
