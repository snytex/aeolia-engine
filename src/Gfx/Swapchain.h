/**
 * @file Swapchain.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once
#include <volk.h>

namespace vaeron::gfx {
    class Swapchain {
    public:
        explicit Swapchain();
        ~Swapchain();

        Swapchain(const Swapchain&) noexcept            = delete;
        Swapchain& operator=(const Swapchain&) noexcept = delete;
        Swapchain(Swapchain&& other) noexcept;
        Swapchain& operator=(Swapchain&& other) noexcept;

        [[nodiscard]] VkSwapchainKHR Handle() const noexcept { return swapchain_; }

    private:
        void CreateSwapchain();

        VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    };
} // namespace vaeron::gfx
