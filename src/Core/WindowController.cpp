/**
 * @file WindowController.cpp
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#include <Core/WindowController.h>
#include <Core/Input/InputManager.h>

namespace aeo::core {
    void WindowController::Update(GLFWwindow* window, InputManager& input) {
        if (input.IsPressed(core::Action::ToggleFullscreen)) {
        }
    }
} // namespace aeo::core
