/**
 * @file WindowController.h
 * @copyright Copyright (c) 2026 snytex.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

struct GLFWwindow;

namespace aeo::core {
    class InputManager;

    class WindowController {
    public:
        WindowController() = default;

        WindowController(const WindowController&)                = delete;
        WindowController& operator=(const WindowController&)     = delete;
        WindowController(WindowController&&) noexcept            = delete;
        WindowController& operator=(WindowController&&) noexcept = delete;

        void Update(GLFWwindow* window, InputManager& input);
    };
} // namespace aeo::core
