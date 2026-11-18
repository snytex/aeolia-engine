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
#include <array>

struct GLFWwindow;

namespace vaeron::core {

    class InputManager {
    public:
        explicit InputManager(GLFWwindow* window);

        InputManager(const InputManager&)                = delete;
        InputManager& operator=(const InputManager&)     = delete;
        InputManager(InputManager&&) noexcept            = delete;
        InputManager& operator=(InputManager&&) noexcept = delete;

        [[nodiscard]] glm::vec2 MouseDelta() const noexcept { return glm::vec2(delta_); }

        bool IsDown(Action action) const;
        bool IsPressed(Action action) const;
        bool IsReleased(Action action) const;

        void OnKey(int key, int state);
        void Update();

    private:
        ;
        [[nodiscard]] glm::dvec2 CursorPos() const;

        GLFWwindow* window_ = nullptr;

        glm::dvec2 lastMouse_  = {};
        glm::dvec2 delta_      = {};
        bool       firstMouse_ = true;

        static constexpr size_t kKeyCount    = GLFW_KEY_LAST + 1;
        static constexpr size_t kActionCount = static_cast<size_t>(Action::Count);

        std::array<int, kActionCount> bindings_ = {};
        std::array<bool, kKeyCount>   current_  = {};
        std::array<bool, kKeyCount>   previous_ = {};
    };
} // namespace vaeron::core
