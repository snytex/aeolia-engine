/*
 * @file Camera.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Math/GLM.h>

namespace aeo::scene {
    enum class CameraID : uint32_t {
    };

    enum class Direction {
        Forward,
        Backward,
        Left,
        Right,
        Up,
        Down,
    };

    class Camera {
    public:
        explicit Camera();

        [[nodiscard]] glm::vec3 Position() const noexcept { return position_; }
        [[nodiscard]] glm::mat4 View() const;
        [[nodiscard]] glm::mat4 Projection(float aspect) const;
        [[nodiscard]] float     Fov() const noexcept { return fov_; }
        [[nodiscard]] float     NearPlane() const noexcept { return near_; }
        [[nodiscard]] float     FarPlane() const noexcept { return far_; }
        [[nodiscard]] bool      Active() const noexcept { return active_; }
        void                    Move(Direction direction, float delta);
        void                    Rotate(const float deltaX, const float deltaY);
        void                    SetSpeed(const float speed) { speed_ = speed; }

    private:
        void UpdateVectors();

        glm::vec3 position_ = {0.0f, 5.0f, 5.0f};
        glm::vec3 front_    = {0.0f, 0.0f, -1.0f};
        glm::vec3 right_    = {1.0f, 0.0f, 0.0f};
        glm::vec3 up_       = {0.0f, 1.0f, 0.0f};

        bool  active_      = false;
        float sensitivity_ = 0.1f;
        float speed_       = 10.0f;
        float yaw_         = -90.0f;
        float pitch_       = 0.0f;
        float fov_         = 75.0f;
        float near_        = 0.1f;
        float far_         = 1000.0f;
    };
} // namespace aeo::scene
