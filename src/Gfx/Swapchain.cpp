/**
 * @file Swapchain.cpp
 * @copyright Copyright (c) 2026 snytex. All rights reserved.
 *
 * @note This file is part of a proprietary game engine. Unauthorized copying,
 * modification, distribution, or use of this file, via any medium, is strictly
 * prohibited.
 */

#include <Utils/Logger.h>
#include <Utils/VulkanCheck.h>
#include <Gfx/Swapchain.h>
#include <GLFW/glfw3.h>
#include <algorithm>
#include <utility>

namespace vaeron::gfx {
    Swapchain::Swapchain(VkContext& ctx, const SwapchainDesc& desc) : ctx_(&ctx), desc_(desc) {
        Create(VK_NULL_HANDLE);
        CreateImageViews();
        CreateSemaphores();
    }

    Swapchain::~Swapchain() {
        VkDevice device = ctx_->Device();

        vkDeviceWaitIdle(device);
        DestroySemaphores();
        DestroyImageViews();
        Destroy();
    }

    // VkSwapchainKHR           swapchain_ = VK_NULL_HANDLE;
    // VkFormat                 format_    = VK_FORMAT_UNDEFINED;
    // VkExtent2D               extent_    = {};
    // std::vector<VkSemaphore> renderFinished_;
    // std::vector<VkImage>     images_;
    // std::vector<VkImageView> imageViews_;

    Swapchain::Swapchain(Swapchain&& o) noexcept :
        swapchain_     (std::exchange(o.swapchain_, VK_NULL_HANDLE)),
        format_        (std::exchange(o.format_, {})),
        extent_        (std::exchange(o.extent_, {})),
        renderFinished_(std::exchange(o.renderFinished_, {})),
        images_        (std::exchange(o.images_, {})),
        imageViews_    (std::exchange(o.imageViews_, {})) {
        o.renderFinished_.clear();
        o.images_.clear();
        o.imageViews_.clear();
    }

    Swapchain& Swapchain::operator=(Swapchain&& o) noexcept {
        if (this != &o) {
            std::swap(swapchain_, o.swapchain_);
            std::swap(format_, o.format_);
            std::swap(extent_, o.extent_);
            std::swap(renderFinished_, o.renderFinished_);
            std::swap(images_, o.images_);
            std::swap(imageViews_, o.imageViews_);

            o.renderFinished_.clear();
            o.images_.clear();
            o.imageViews_.clear();
        }
        return *this;
    }

    void Swapchain::Create(VkSwapchainKHR oldSwapchain) {
        VkPhysicalDevice physicalDevice = ctx_->PhysicalDevice();
        VkSurfaceKHR     surface        = ctx_->Surface();
        VkDevice         device         = ctx_->Device();

        VkSurfaceCapabilitiesKHR surfaceCapabilities;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);

        VkSurfaceFormatKHR surfaceFormat = ChooseSurfaceFormat();
        VkPresentModeKHR   presentMode   = ChoosePresentMode();
        VkExtent2D         extent        = ChooseExtent(surfaceCapabilities);

        // choose our image count based on what the capabilities allow; take the
        // closest one to what we want
        uint32_t imageCount = std::max(desc_.minImageCount, surfaceCapabilities.minImageCount);
        if (surfaceCapabilities.maxImageCount > 0)
            imageCount = std::min(imageCount, surfaceCapabilities.maxImageCount);

        VkSwapchainCreateInfoKHR swapchainCreateInfo{};
        swapchainCreateInfo.sType            = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        swapchainCreateInfo.surface          = surface;
        swapchainCreateInfo.minImageCount    = imageCount;
        swapchainCreateInfo.imageFormat      = surfaceFormat.format;
        swapchainCreateInfo.imageColorSpace  = surfaceFormat.colorSpace;
        swapchainCreateInfo.imageExtent      = extent;
        swapchainCreateInfo.imageArrayLayers = 1;
        swapchainCreateInfo.imageUsage       = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        swapchainCreateInfo.preTransform     = surfaceCapabilities.currentTransform;
        swapchainCreateInfo.compositeAlpha   = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        swapchainCreateInfo.presentMode      = presentMode;
        swapchainCreateInfo.clipped          = VK_TRUE;
        swapchainCreateInfo.oldSwapchain     = oldSwapchain;

        const QueueFamilies& families  = ctx_->Families();
        uint32_t             indices[] = {families.graphics, families.present};
        if (families.graphics != families.present) {
            swapchainCreateInfo.imageSharingMode      = VK_SHARING_MODE_CONCURRENT;
            swapchainCreateInfo.queueFamilyIndexCount = 2;
            swapchainCreateInfo.pQueueFamilyIndices   = indices;
        } else {
            swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        }

        VK_CHECK(vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain_));
        logger::Get(logger::Channel::Vulkan).info("Swapchain created at {}", fmt::ptr(swapchain_));

        format_ = surfaceFormat.format;
        extent_ = extent;

        uint32_t swapchainImageCount = 0;
        vkGetSwapchainImagesKHR(device, swapchain_, &swapchainImageCount, nullptr);
        images_.resize(swapchainImageCount);
        vkGetSwapchainImagesKHR(device, swapchain_, &swapchainImageCount, images_.data());
    }

    void Swapchain::Recreate(const VkExtent2D extent) {
        VkDevice device = ctx_->Device();

        VkSwapchainKHR oldSwapchain = swapchain_;
        desc_.extent                = extent;

        for (auto& imageView : imageViews_) {
            vkDestroyImageView(device, imageView, nullptr);
        }
        imageViews_.clear();

        for (auto& semaphore : renderFinished_) {
            vkDestroySemaphore(device, semaphore, nullptr);
        }
        renderFinished_.clear();

        Create(oldSwapchain);
        CreateImageViews();
        CreateSemaphores();

        if (oldSwapchain != VK_NULL_HANDLE)
            vkDestroySwapchainKHR(device, oldSwapchain, nullptr);
    }

    void Swapchain::CreateSemaphores() {
        VkDevice device = ctx_->Device();

        size_t imageCount = images_.size();
        renderFinished_.resize(imageCount);
        for (size_t i = 0; i < imageCount; ++i) {
            VkSemaphoreCreateInfo semaphoreInfo{};
            semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

            VK_CHECK(vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinished_.at(i)));
        }
    }

    VkSurfaceFormatKHR Swapchain::ChooseSurfaceFormat() const {
        VkPhysicalDevice physicalDevice = ctx_->PhysicalDevice();
        VkSurfaceKHR     surface        = ctx_->Surface();

        uint32_t surfaceFormatCount = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr);
        std::vector<VkSurfaceFormatKHR> surfaceFormats(surfaceFormatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, surfaceFormats.data());

        if (surfaceFormatCount == 0 || surfaceFormats.size() == 0)
            logger::Get(logger::Channel::Vulkan).error("Could not find any supported surface format");

        for (const auto& surfaceFormat : surfaceFormats) {
            if (surfaceFormat.format == desc_.preferredFormat && surfaceFormat.colorSpace == desc_.preferredColorSpace)
                return surfaceFormat;
        }
        return surfaceFormats.at(0);
    }

    VkPresentModeKHR Swapchain::ChoosePresentMode() const {
        VkPhysicalDevice physicalDevice = ctx_->PhysicalDevice();
        VkSurfaceKHR     surface        = ctx_->Surface();

        uint32_t presentModeCount = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, nullptr);
        std::vector<VkPresentModeKHR> presentModes(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &presentModeCount, presentModes.data());

        if (presentModeCount == 0 || presentModes.size() == 0)
            logger::Get(logger::Channel::Vulkan).error("Could not find any supported present mode");

        for (const auto& presentMode : presentModes) {
            if (presentMode == desc_.preferredPresentMode)
                return presentMode;
        }
        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D Swapchain::ChooseExtent(const VkSurfaceCapabilitiesKHR& surfaceCapabilities) const {
        // normal case: the surface decides what size to use
        if (surfaceCapabilities.currentExtent.width != UINT32_MAX)
            return surfaceCapabilities.currentExtent;

        // special case: surfac leaves it to us

        return {
            std::clamp(
                desc_.extent.width,
                surfaceCapabilities.minImageExtent.width,
                surfaceCapabilities.maxImageExtent.width
            ),
            std::clamp(
                desc_.extent.height,
                surfaceCapabilities.minImageExtent.height,
                surfaceCapabilities.maxImageExtent.height
            )
        };
    }

    void Swapchain::DestroySemaphores() noexcept {
        VkDevice device = ctx_->Device();

        for (auto& semaphore : renderFinished_) {
            vkDestroySemaphore(device, semaphore, nullptr);
        }
    }

    void Swapchain::DestroyImageViews() noexcept {
        VkDevice device = ctx_->Device();

        for (auto& imageView : imageViews_)
            vkDestroyImageView(device, imageView, nullptr);

        logger::Get(logger::Channel::Vulkan).info("{} image view(s) destroyed", ImageCount());
        imageViews_.clear();
    }

    void Swapchain::Destroy() noexcept {
        VkDevice device = ctx_->Device();

        vkDestroySwapchainKHR(device, swapchain_, nullptr);

        logger::Get(logger::Channel::Vulkan).info("Swapchain destroyed");
    }

    void Swapchain::CreateImageViews() {
        VkDevice device = ctx_->Device();

        size_t imageCount = images_.size();
        imageViews_.resize(imageCount);

        for (size_t i = 0; i < imageCount; ++i) {
            VkImageViewCreateInfo imageViewCreateInfo{};
            imageViewCreateInfo.sType                           = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            imageViewCreateInfo.viewType                        = VK_IMAGE_VIEW_TYPE_2D;
            imageViewCreateInfo.image                           = images_.at(i);
            imageViewCreateInfo.format                          = format_;
            imageViewCreateInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
            imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
            imageViewCreateInfo.subresourceRange.layerCount     = 1;
            imageViewCreateInfo.subresourceRange.baseMipLevel   = 0;
            imageViewCreateInfo.subresourceRange.levelCount     = 1;

            VK_CHECK(vkCreateImageView(device, &imageViewCreateInfo, nullptr, &imageViews_.at(i)));
            logger::Get(logger::Channel::Vulkan).info("Image view {} created at {}", i, fmt::ptr(imageViews_.at(i)));
        }
        logger::Get(logger::Channel::Vulkan).info("All image views created");
    }
} // namespace vaeron::gfx
