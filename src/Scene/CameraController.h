/*
 * @file CameraController.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Input/InputManager.h>
#include <Scene/Camera.h>

struct GLFWwindow;

namespace vaeron::scene {
    class CameraController {
    public:
        CameraController(core::InputManager& input, Camera& camera);

        CameraController(const CameraController&)                = delete;
        CameraController& operator=(const CameraController&)     = delete;
        CameraController(CameraController&&) noexcept            = delete;
        CameraController& operator=(CameraController&&) noexcept = delete;

        void Update(GLFWwindow* window, float delta);
        void ToggleCursor(GLFWwindow* window);

    private:
        core::InputManager& input_;
        Camera&             camera_;
    };
} // namespace vaeron::scene
