/*
 * @file ShaderRegistry.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <filesystem>
#include <vector>
#include <unordered_map>
#include <string>

namespace vaeron::gfx {
    struct ShaderHandle {
        uint32_t           id = UINT32_MAX;
        [[nodiscard]] bool IsValid() const noexcept { return id != UINT32_MAX; }
    };

    class ShaderRegistry {
    public:
        explicit ShaderRegistry(VkContext& ctx);
        ~ShaderRegistry();

        ShaderRegistry(const ShaderRegistry&)            = delete;
        ShaderRegistry& operator=(const ShaderRegistry&) = delete;
        ShaderRegistry(ShaderRegistry&&) noexcept;
        ShaderRegistry& operator=(ShaderRegistry&&) noexcept;

        [[nodiscard]] VkShaderModule FromId(ShaderHandle h) const { return shaders_.at(h.id); }
        [[nodiscard]] size_t         Count() const noexcept { return shaders_.size(); }
        [[nodiscard]] ShaderHandle   Load(const std::filesystem::path& shaderFile);
        [[nodiscard]] VkShaderModule Module(const std::filesystem::path& name) { return FromId(Load(name)); }

    private:
        void Destroy() noexcept;

        VkContext*                                    ctx_       = nullptr;
        std::vector<VkShaderModule>                   shaders_   = {};
        std::unordered_map<std::string, ShaderHandle> shaderMap_ = {};
    };
} // namespace vaeron::gfx
