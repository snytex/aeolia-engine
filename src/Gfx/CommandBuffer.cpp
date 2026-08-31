#include "CommandBuffer.h"
#include "Core/VulkanCheck.h"

namespace vaeron::gfx
{
  CommandBuffer::CommandBuffer(VkContext& context) : m_context(context)
  {
    CreateCommandPool();
    AllocateCommandBuffers();
  }

  CommandBuffer::~CommandBuffer()
  {
  }

  void CommandBuffer::CreateCommandPool()
  {
    VkCommandPoolCreateInfo ci{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    ci.queueFamilyIndex = m_context.GetFamilies().at(GRAPHICS_FAMILY);
    ci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    VK_CHECK(vkCreateCommandPool(m_context.GetDevice(), &ci, nullptr,
                                 &m_commandPool));
    spdlog::info("Command Pool created at {}", fmt::ptr(m_commandPool));
  }

  void CommandBuffer::AllocateCommandBuffers()
  {
    m_commandBuffers.resize(kFramesInFlight);

    VkCommandBufferAllocateInfo ai{
        VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
    ai.commandPool = m_commandPool;
    ai.commandBufferCount = static_cast<uint32_t>(m_commandBuffers.size());
    ai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;

    VK_CHECK(vkAllocateCommandBuffers(m_context.GetDevice(), &ai,
                                      m_commandBuffers.data()));
    for (uint32_t i = 0; i < kFramesInFlight; ++i)
    {
      spdlog::info("Command buffer {} created at {}", i,
                   fmt::ptr(m_commandBuffers[i]));
    }
  }
} // namespace vaeron::gfx
