/**
 * @file Swapchain.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Gfx/Swapchain.h>

namespace vaeron::gfx {
    Swapchain::Swapchain() {}
    Swapchain::~Swapchain() {}

    Swapchain::Swapchain(Swapchain&& o) noexcept : swapchain_(o.swapchain_) {}
    Swapchain& Swapchain::operator=(Swapchain&& o) noexcept {}

    void Swapchain::CreateSwapchain() {
        VkSwapchainCreateInfoKHR swapchainCreateInfo{};
    }
} // namespace vaeron::gfx
