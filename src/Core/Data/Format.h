/*
 * @file Format.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Math/GLM.h>
#include <string>
#include <format>

// clang-format off

namespace aeo {
    struct String {
    public:
        [[nodiscard]] static std::string FormatVec2(const glm::vec2& value)  {
            return std::format("({}, {})", value.x, value.y);
        }

        [[nodiscard]] static std::string FormatVec3(const glm::vec3& value)  {
            return std::format("({}, {}, {})", value.x, value.y, value.z);
        }

        [[nodiscard]] static std::string FormatVec4(const glm::vec4& value)  {
            return std::format("({}, {}, {}, {})", value.x, value.y, value.z, value.w);
        }

        [[nodiscard]] static std::string FormatMat2(const glm::mat2& value)  {
            return std::format("[{}, {}]",
                FormatVec2(value[0]),
                FormatVec2(value[1]));
        }
        
        [[nodiscard]] static std::string FormatMat3(const glm::mat3& value)  {
            return std::format("[{}, {}, {}]",
                FormatVec3(value[0]),
                FormatVec3(value[1]),
                FormatVec3(value[2]));
        }

        [[nodiscard]] static std::string FormatMat4(const glm::mat4& value)  {
            return std::format("[{}, {}, {}, {}]",
                FormatVec3(value[0]),
                FormatVec3(value[1]),
                FormatVec3(value[2]),
                FormatVec3(value[3]));
        }
    };
} // namespace aeo
