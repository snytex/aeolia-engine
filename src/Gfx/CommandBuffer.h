#pragma once

#include "VulkanContext.h"
#include <vector>

namespace vaeron::gfx
{
  static constexpr uint32_t kFramesInFlight = 2;

  class CommandBuffer
  {
  public:
    explicit CommandBuffer(VkContext& context);
    ~CommandBuffer();

    CommandBuffer(const CommandBuffer&) = delete;
    CommandBuffer& operator=(const CommandBuffer&) = delete;

    CommandBuffer(const CommandBuffer&&) = delete;
    CommandBuffer& operator=(const CommandBuffer&&) = delete;

    [[nodiscard]] std::vector<VkCommandBuffer>
    GetCommandBuffers() const noexcept
    {
      return this->m_commandBuffers;
    }
    [[nodiscard]] VkCommandPool GetCommandPool() const noexcept
    {
      return this->m_commandPool;
    }

  private:
    void CreateCommandPool();
    void AllocateCommandBuffers();

    std::vector<VkCommandBuffer> m_commandBuffers;
    VkCommandPool m_commandPool;

    VkContext& m_context;
  };
} // namespace vaeron::gfx
