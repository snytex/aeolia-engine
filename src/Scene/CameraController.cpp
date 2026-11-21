/*
 * @file CameraController.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Scene/CameraController.h>
#include <imgui.h>
#include <spdlog/spdlog.h>

namespace vaeron::scene {

    void CameraController::Update(GLFWwindow* window, core::InputManager& input, Camera& camera, float delta) {
        if (input.IsPressed(core::Action::ToggleCursor))
            ToggleCursor(window);

        const bool disabled = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
        if (!disabled)
            return;

        if (input.IsDown(core::Action::MoveForward))
            camera.Move(scene::Direction::Forward, delta);
        if (input.IsDown(core::Action::MoveBackward))
            camera.Move(scene::Direction::Backward, delta);
        if (input.IsDown(core::Action::MoveLeft))
            camera.Move(scene::Direction::Left, delta);
        if (input.IsDown(core::Action::MoveRight))
            camera.Move(scene::Direction::Right, delta);
        if (input.IsDown(core::Action::MoveUp))
            camera.Move(scene::Direction::Up, delta);
        if (input.IsDown(core::Action::MoveDown))
            camera.Move(scene::Direction::Down, delta);
        if (input.IsDown(core::Action::ReduceSpeed))
            camera.SetSpeed(3.0f);

        if (input.IsReleased(core::Action::ReduceSpeed))
            camera.SetSpeed(10.0f);

        const glm::vec2 mouse = input.MouseDelta();
        camera.Rotate(mouse.x, mouse.y);
    }

    void CameraController::ToggleCursor(GLFWwindow* window) {
        const bool disabled = glfwGetInputMode(window, GLFW_CURSOR) == GLFW_CURSOR_DISABLED;
        glfwSetInputMode(window, GLFW_CURSOR, disabled ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
    }
} // namespace vaeron::scene
