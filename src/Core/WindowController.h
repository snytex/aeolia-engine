/*
 * @file WindowController.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

struct GLFWwindow;

namespace vaeron::core {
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
} // namespace vaeron::core
