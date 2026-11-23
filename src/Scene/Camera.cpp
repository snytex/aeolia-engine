/*
 * @file Camera.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Scene/Camera.h>
#include <cmath>

namespace vaeron::scene {
    Camera::Camera() {}

    glm::mat4 Camera::View() const {
        return glm::lookAt(position_, position_ + front_, up_);
    }

    glm::mat4 Camera::Projection(float aspect) const {
        glm::mat4 proj = glm::perspective(glm::radians(fov_), aspect, near_, far_);
        proj[1][1] *= -1; // y flip

        return proj;
    }

    void Camera::Move(Direction direction, float delta) {
        const glm::vec3 trueUp = glm::vec3(0.0f, 1.0f, 0.0f);
        switch (direction) {
            case Direction::Forward:
                position_ += front_ * speed_ * delta;
                break;

            case Direction::Backward:
                position_ -= front_ * speed_ * delta;
                break;

            case Direction::Left:
                position_ -= right_ * speed_ * delta;
                break;

            case Direction::Right:
                position_ += right_ * speed_ * delta;
                break;

            case Direction::Up:
                position_ += trueUp * speed_ * delta;
                break;

            case Direction::Down:
                position_ -= trueUp * speed_ * delta;
        }
    }

    void Camera::Rotate(const float deltaX, const float deltaY) {
        yaw_ += deltaX * sensitivity_;
        pitch_ -= deltaY * sensitivity_;
        pitch_ = std::clamp(pitch_, -89.0f, 89.0f);

        UpdateVectors();
    }

    void Camera::UpdateVectors() {
        const float yaw   = glm::radians(yaw_);
        const float pitch = glm::radians(pitch_);

        front_.x = std::cos(yaw) * std::cos(pitch);
        front_.y = std::sin(pitch);
        front_.z = std::sin(yaw) * std::cos(pitch);
        front_   = glm::normalize(front_);

        right_ = glm::normalize(glm::cross(front_, glm::vec3(0.0f, 1.0f, 0.0f)));
        up_    = glm::normalize(glm::cross(right_, front_));
    }
} // namespace vaeron::scene
