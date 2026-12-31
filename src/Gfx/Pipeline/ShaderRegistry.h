/*
 * @file ShaderRegistry.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Core/Data/IndexedVector.h>
#include <Gfx/Backend/Vulkan/Context.h>
#include <Gfx/Resources/Shader.h>
#include <filesystem>
#include <unordered_map>
#include <string>

namespace aeo::gfx {
    class ShaderRegistry {
    public:
        explicit ShaderRegistry(VkContext& ctx);
        ~ShaderRegistry();

        ShaderRegistry(const ShaderRegistry&)            = delete;
        ShaderRegistry& operator=(const ShaderRegistry&) = delete;
        ShaderRegistry(ShaderRegistry&&) noexcept;
        ShaderRegistry& operator=(ShaderRegistry&&) noexcept;

        [[nodiscard]] size_t         Count() const noexcept { return shaders_.Size(); }
        [[nodiscard]] ShaderHandle   Load(const std::filesystem::path& shaderFile);
        [[nodiscard]] VkShaderModule Module(const std::filesystem::path& name) { return shaders_[shaderMap_[name].id]; }

    private:
        void Destroy() noexcept;

        VkContext*                                    ctx_ = nullptr;
        aeo::IndexedVector<ShaderID, VkShaderModule>  shaders_;
        std::unordered_map<std::string, ShaderHandle> shaderMap_ = {};
    };
} // namespace aeo::gfx
