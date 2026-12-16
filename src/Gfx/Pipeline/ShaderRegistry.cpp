/*
 * @file ShaderRegistry.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Utils/VulkanCheck.h>
#include <Gfx/Pipeline/ShaderRegistry.h>
#include <File/File.h>

namespace aeo::gfx {
    ShaderRegistry::ShaderRegistry(VkContext& ctx) : ctx_(&ctx) {
        for (const auto& shaderFile : file::IterateDirectory(AEOLIA_SHADER_DIR, {"spv"})) {
            std::ignore = Load(shaderFile.name);
        }

        logger::Get(logger::Channel::ShaderRegistry).info("Loaded {} shader(s)", shaders_.size());
    }

    ShaderRegistry::~ShaderRegistry() {
        Destroy();
    }

    ShaderRegistry::ShaderRegistry(ShaderRegistry&& o) noexcept {}

    ShaderHandle ShaderRegistry::Load(const std::filesystem::path& shaderFile) {
        VkDevice device = ctx_->Device();

        std::string name = shaderFile.string();
        if (auto it = shaderMap_.find(name); it != shaderMap_.end())
            return it->second;

        const std::vector<uint32_t> shaderData = file::ReadSpirv(std::filesystem::path(AEOLIA_SHADER_DIR) / name);

        VkShaderModuleCreateInfo moduleInfo{};
        moduleInfo.sType    = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        moduleInfo.codeSize = shaderData.size() * sizeof(uint32_t);
        moduleInfo.pCode    = shaderData.data();

        // Create shader module and add it to the vector
        VkShaderModule module{};
        VK_CHECK(vkCreateShaderModule(device, &moduleInfo, nullptr, &module));
        logger::Get(logger::Channel::ShaderRegistry).debug("Shader loaded: {}", name);
        shaders_.push_back(module);

        // Map the files' name to the right handle
        ShaderID     id = static_cast<ShaderID>(shaders_.size() - 1);
        ShaderHandle handle{id};
        shaderMap_.emplace(name, handle);

        return ShaderHandle{id};
    }

    uint32_t ShaderRegistry::GetID(ShaderHandle h) {
        return static_cast<uint32_t>(h.id);
    }

    void ShaderRegistry::Destroy() noexcept {
        VkDevice device = ctx_->Device();

        const size_t shaderCount = Count();

        for (size_t i = 0; i < shaderCount; ++i) {
            vkDestroyShaderModule(device, shaders_.at(i), nullptr);
        }

        logger::Get(logger::Channel::ShaderRegistry).info("{} shaders destroyed", shaderCount);
    }
} // namespace aeo::gfx
