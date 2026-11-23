/*
 * @file InputBindings.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <unordered_map>
#include <GLFW/glfw3.h>

namespace vaeron::core {
    enum class Action {
        // Window
        ToggleFullscreen,

        // --- Camera ---
        MoveForward,
        MoveBackward,
        MoveLeft,
        MoveRight,
        MoveUp,
        MoveDown,
        ReduceSpeed,
        ToggleCursor, // TODO: move to window
        Count,
    };

    inline const std::unordered_map<Action, int> keybindMap = {
        {Action::ToggleFullscreen, GLFW_KEY_F11},

        {Action::MoveForward, GLFW_KEY_W},
        {Action::MoveBackward, GLFW_KEY_S},
        {Action::MoveLeft, GLFW_KEY_A},
        {Action::MoveRight, GLFW_KEY_D},
        {Action::MoveUp, GLFW_KEY_SPACE},
        {Action::MoveDown, GLFW_KEY_LEFT_SHIFT},
        {Action::ReduceSpeed, GLFW_KEY_LEFT_CONTROL},
        {Action::ToggleCursor, GLFW_KEY_ESCAPE},
    };
} // namespace vaeron::core
