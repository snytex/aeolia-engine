/**
 * @file ShaderRegistry.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include "Gfx/ShaderRegistry.h"
#include "Core/VulkanCheck.h"
#include "Utils/Logger.h"

#include <cstdio>
#include <vector>

namespace vaeron::gfx
{
  void ShaderRegistry::Load(const char* file)
  {
    // Open the requested file
    FILE* f = fopen(file, "rb");
    if (f == nullptr)
    {
      vaeron::logger::Get("ShaderRegistry")
          ->error("Could not load file at: {}", file);
      return;
    }

    // Seek to the end to tell the file size
    fseek(f, 0L, SEEK_END);
    const size_t fsize = ftell(f);

    // Rewind back to the beginning
    rewind(f);

    std::vector<char> code;
    code.resize(fsize);

    // Store the SPIR-V binary data
    fread(code.data(), sizeof(char), fsize, f);
    fclose(f);

    // build shader module
    VkShaderModuleCreateInfo moduleInfo{
        VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    moduleInfo.codeSize = fsize;
    moduleInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    VkShaderModule module = VK_NULL_HANDLE;
    VK_CHECK(vkCreateShaderModule(m_device, &moduleInfo, nullptr, &module));

    // insert by ID
    m_registryTable.insert({nextId, module});
    ++nextId;
  }

  VkShaderModule ShaderRegistry::Get(uint32_t id) const
  {
    auto it = m_registryTable.find(id);
    if (it == m_registryTable.end())
    {
      vaeron::logger::Get("ShaderRegistry")
          ->error("Could not find requested shader ID: {}", id);
      return {};
    }

    return m_registryTable.at(id);
  }

  void ShaderRegistry::Clear()
  {
    for (auto& entry : m_registryTable)
    {
      VkShaderModule& shader = entry.second;
      vkDestroyShaderModule(m_device, shader, nullptr);

      entry.second = VK_NULL_HANDLE;
    }

    nextId = 1;
    m_registryTable.clear();
  }
} // namespace vaeron::gfx
