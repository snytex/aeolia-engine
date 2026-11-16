/*
 * @file CameraController.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Scene/CameraController.h>

namespace vaeron::scene {
    CameraController::CameraController(core::InputManager& input, Camera& camera) : input_(input), camera_(camera) {}

    void CameraController::Update(float delta) {
        if (input_.IsActionDown(core::Action::MoveForward))
            camera_.Move(scene::Direction::Forward, delta);
        if (input_.IsActionDown(core::Action::MoveBackward))
            camera_.Move(scene::Direction::Backward, delta);
        if (input_.IsActionDown(core::Action::MoveLeft))
            camera_.Move(scene::Direction::Left, delta);
        if (input_.IsActionDown(core::Action::MoveRight))
            camera_.Move(scene::Direction::Right, delta);
        if (input_.IsActionDown(core::Action::MoveUp))
            camera_.Move(scene::Direction::Up, delta);
        if (input_.IsActionDown(core::Action::MoveDown))
            camera_.Move(scene::Direction::Down, delta);

        const glm::vec2 mouse = input_.MouseDelta();
        camera_.Rotate(mouse.x, mouse.y);
    }
} // namespace vaeron::scene
