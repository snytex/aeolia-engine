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
#include <limits>

namespace aeo::gfx {
    enum class ShaderID : uint32_t {
    };
    inline constexpr ShaderID kShaderIDMax = static_cast<ShaderID>(std::numeric_limits<uint32_t>::max());

    struct ShaderHandle {
        ShaderID           id = kShaderIDMax;
        [[nodiscard]] bool IsValid() const noexcept { return id != kShaderIDMax; }
    };

    class ShaderRegistry {
    public:
        explicit ShaderRegistry(VkContext& ctx);
        ~ShaderRegistry();

        ShaderRegistry(const ShaderRegistry&)            = delete;
        ShaderRegistry& operator=(const ShaderRegistry&) = delete;
        ShaderRegistry(ShaderRegistry&&) noexcept;
        ShaderRegistry& operator=(ShaderRegistry&&) noexcept;

        [[nodiscard]] VkShaderModule Get(ShaderHandle h) { return shaders_.at(GetID(h)); }
        [[nodiscard]] size_t         Count() const noexcept { return shaders_.size(); }
        [[nodiscard]] ShaderHandle   Load(const std::filesystem::path& shaderFile);
        [[nodiscard]] VkShaderModule Module(const std::filesystem::path& name) { return Get(Load(name)); }

    private:
        uint32_t GetID(ShaderHandle h); // helper for ShaderID -> uint32_t
        void     Destroy() noexcept;

        VkContext*                                    ctx_       = nullptr;
        std::vector<VkShaderModule>                   shaders_   = {};
        std::unordered_map<std::string, ShaderHandle> shaderMap_ = {};
    };
} // namespace aeo::gfx
