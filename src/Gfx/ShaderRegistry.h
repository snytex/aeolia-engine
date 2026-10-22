/**
 * @file ShaderRegistry.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <volk.h>
#include <map>

namespace vaeron::gfx
{
  class ShaderRegistry
  {
  public:
    explicit ShaderRegistry() = default;
    virtual ~ShaderRegistry() = default;

    ShaderRegistry(const ShaderRegistry&) = delete;
    ShaderRegistry& operator=(const ShaderRegistry&) = delete;

    ShaderRegistry(const ShaderRegistry&&) = delete;
    ShaderRegistry& operator=(const ShaderRegistry&&) = delete;

    void Load(const char* file);
    VkShaderModule Get(uint32_t id) const;
    void Clear();

  private:
    VkDevice m_device;

    uint32_t nextId = 1;
    std::map<int, VkShaderModule> m_registryTable;
  };
} // namespace vaeron::gfx
