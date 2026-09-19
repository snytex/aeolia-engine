/**
 * @file Interpolation.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

using f32 = float;
using f64 = double;

#include <cmath>
#include <algorithm>
#include <glm/common.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/vec3.hpp>

namespace vaeron::math
{
  inline f32 Lerp(f32 start, f32 end, f32 t)
  {
    return start + t * (end - start);
  }

  inline f32 InterpTo(f32 current, f32 target, f32 deltaTime, f32 interpSpeed)
  {
    if (interpSpeed <= 0.0f)
    {
      return target;
    }

    const f32 distance = target - current;
    if (distance * distance < 9.99999993922529e-9f)
    {
      return target;
    }

    const f32 alpha = std::clamp(deltaTime * interpSpeed, 0.0f, 1.0f);

    return current + distance * alpha;
  }

  inline glm::vec3 InterpTo(const glm::vec3& current, const glm::vec3& target,
                            f32 deltaTime, f32 interpSpeed)
  {
    glm::vec3 result;
    result.x = InterpTo(current.x, target.x, deltaTime, interpSpeed);
    result.y = InterpTo(current.y, target.y, deltaTime, interpSpeed);
    result.z = InterpTo(current.z, target.z, deltaTime, interpSpeed);
    return result;
  }

  inline glm::quat Slerp(const glm::quat& start, const glm::quat& end,
                         f32 factor)
  {
    f32 cosom =
        start.x * end.x + start.y * end.y + start.z * end.z + start.w * end.w;
    glm::quat adjustedEnd = end;

    if (cosom < 0.0f)
    {
      cosom = -cosom;
      adjustedEnd.x = -adjustedEnd.x;
      adjustedEnd.y = -adjustedEnd.y;
      adjustedEnd.z = -adjustedEnd.z;
      adjustedEnd.w = -adjustedEnd.w;
    }

    f32 sclp;
    f32 sclq;
    if ((1.0f - cosom) > 0.0001f)
    {
      f32 omega = std::acos(cosom);
      f32 sinom = std::sin(omega);
      sclp = std::sin((1.0f - factor) * omega) / sinom;
      sclq = std::sin(factor * omega) / sinom;
    }
    else
    {
      sclp = 1.0f - factor;
      sclq = factor;
    }

    glm::quat result;
    result.x = sclp * start.x + sclq * adjustedEnd.x;
    result.y = sclp * start.y + sclq * adjustedEnd.y;
    result.z = sclp * start.z + sclq * adjustedEnd.z;
    result.w = sclp * start.w + sclq * adjustedEnd.w;
    return result;
  }
} // namespace vaeron::math
