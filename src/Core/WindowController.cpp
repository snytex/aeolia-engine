/*
 * @file WindowController.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Core/WindowController.h>
#include <Core/Input/InputManager.h>

namespace vaeron::core {
    void WindowController::Update(GLFWwindow* window, InputManager& input) {
        if (input.IsPressed(core::Action::ToggleFullscreen)) {
        }
    }
} // namespace vaeron::core
