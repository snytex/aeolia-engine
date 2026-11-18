/*
 * @file Swapchain.h
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#pragma once

#include <Gfx/Core/VulkanContext.h>
#include <volk.h>

namespace vaeron::gfx {
    struct SwapchainDesc {
        VkExtent2D       extent;
        VkFormat         preferredFormat      = VK_FORMAT_B8G8R8A8_SRGB;
        VkColorSpaceKHR  preferredColorSpace  = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
        VkPresentModeKHR preferredPresentMode = VK_PRESENT_MODE_MAILBOX_KHR;
        uint32_t         minImageCount        = 3;
    };

    class Swapchain {
    public:
        Swapchain(VkContext& ctx, const SwapchainDesc& desc);
        ~Swapchain();

        Swapchain(const Swapchain&)            = delete;
        Swapchain& operator=(const Swapchain&) = delete;
        Swapchain(Swapchain&& o) noexcept;
        Swapchain& operator=(Swapchain&& o) noexcept;

        [[nodiscard]] VkSwapchainKHR Handle() const noexcept { return swapchain_; }
        [[nodiscard]] VkFormat       Format() const noexcept { return format_; }
        [[nodiscard]] VkExtent2D     Extent() const noexcept { return extent_; }
        [[nodiscard]] uint32_t       MinImageCount() const noexcept { return desc_.minImageCount; }
        [[nodiscard]] uint32_t       ImageCount() const noexcept { return static_cast<uint32_t>(images_.size()); }
        [[nodiscard]] VkImage        Image(uint32_t i) const noexcept { return images_.at(i); }
        [[nodiscard]] VkImageView    ImageView(uint32_t i) const noexcept { return imageViews_.at(i); }
        [[nodiscard]] VkSemaphore    RenderFinished(uint32_t i) const noexcept { return renderFinished_.at(i); }

        void Recreate(const VkExtent2D extent);

    private:
        void Create(VkSwapchainKHR oldSwapchain);
        void CreateSemaphores();
        void DestroySemaphores() noexcept;
        void DestroyImageViews() noexcept;
        void Destroy() noexcept;

        [[nodiscard]] VkSurfaceFormatKHR ChooseSurfaceFormat() const;
        [[nodiscard]] VkPresentModeKHR   ChoosePresentMode() const;
        [[nodiscard]] VkExtent2D         ChooseExtent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities) const;
        void                             CreateImageViews();

        const VkContext* ctx_ = nullptr;
        SwapchainDesc    desc_;

        VkSwapchainKHR           swapchain_ = VK_NULL_HANDLE;
        VkFormat                 format_    = VK_FORMAT_UNDEFINED;
        VkExtent2D               extent_    = {};
        std::vector<VkSemaphore> renderFinished_;
        std::vector<VkImage>     images_;
        std::vector<VkImageView> imageViews_;
        bool                     initialCreate_ = true;
    };
} // namespace vaeron::gfx
