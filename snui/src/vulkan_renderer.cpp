#include "snui/snui_vulkan.h"

#include "snui_spv.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

namespace snui {

    namespace {

        void check(VkResult result, const char* what) {
            if (result != VK_SUCCESS)
                throw std::runtime_error(
                    std::string("snui: ") + what + " failed (VkResult " + std::to_string(static_cast<int>(result)) + ")"
                );
        }

        bool isSrgb(VkFormat format) {
            switch (format) {
                case VK_FORMAT_R8G8B8A8_SRGB:
                case VK_FORMAT_B8G8R8A8_SRGB:
                case VK_FORMAT_A8B8G8R8_SRGB_PACK32:
                case VK_FORMAT_R8G8B8_SRGB:
                case VK_FORMAT_B8G8R8_SRGB:
                    return true;
                default:
                    return false;
            }
        }

        struct PushConstants {
            float         scale[2];
            float         translate[2];
            std::uint32_t srgbTarget;
        };

        struct Buffer {
            VkBuffer       buffer   = VK_NULL_HANDLE;
            VkDeviceMemory memory   = VK_NULL_HANDLE;
            void*          mapped   = nullptr;
            VkDeviceSize   capacity = 0;
        };

    } // namespace

    struct VulkanRenderer::Impl {
        Context*              context        = nullptr;
        VkPhysicalDevice      physicalDevice = VK_NULL_HANDLE;
        VkDevice              device         = VK_NULL_HANDLE;
        VkFormat              colorFormat    = VK_FORMAT_UNDEFINED;
        VkFormat              depthFormat    = VK_FORMAT_UNDEFINED;
        VkFormat              stencilFormat  = VK_FORMAT_UNDEFINED;
        VkSampleCountFlagBits samples        = VK_SAMPLE_COUNT_1_BIT;

        VkImage               atlasImage     = VK_NULL_HANDLE;
        VkDeviceMemory        atlasMemory    = VK_NULL_HANDLE;
        VkImageView           atlasView      = VK_NULL_HANDLE;
        VkSampler             sampler        = VK_NULL_HANDLE;
        VkDescriptorSetLayout setLayout      = VK_NULL_HANDLE;
        VkDescriptorPool      descriptorPool = VK_NULL_HANDLE;
        VkDescriptorSet       descriptorSet  = VK_NULL_HANDLE;
        VkPipelineLayout      pipelineLayout = VK_NULL_HANDLE;
        VkPipeline            pipeline       = VK_NULL_HANDLE;

        struct Frame {
            Buffer vertices;
            Buffer indices;
        };
        std::vector<Frame> frames;
        std::size_t        frameIndex = 0;

        std::uint32_t findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags flags) const;
        void          createBuffer(Buffer& out, VkDeviceSize size, VkBufferUsageFlags usage) const;
        void          destroyBuffer(Buffer& b) const;
        void          ensureCapacity(Buffer& b, VkDeviceSize size, VkBufferUsageFlags usage) const;
        void          createAtlas(VkQueue queue, std::uint32_t queueFamily);
        void          createDescriptors();
        void          createPipeline();
        void          destroy();
    };

    std::uint32_t VulkanRenderer::Impl::findMemoryType(std::uint32_t typeBits, VkMemoryPropertyFlags flags) const {
        VkPhysicalDeviceMemoryProperties props;
        vkGetPhysicalDeviceMemoryProperties(physicalDevice, &props);
        for (std::uint32_t i = 0; i < props.memoryTypeCount; ++i)
            if ((typeBits & (1u << i)) && (props.memoryTypes[i].propertyFlags & flags) == flags)
                return i;
        throw std::runtime_error("snui: no suitable Vulkan memory type");
    }

    void VulkanRenderer::Impl::createBuffer(Buffer& out, VkDeviceSize size, VkBufferUsageFlags usage) const {
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size        = size;
        info.usage       = usage;
        info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
        check(vkCreateBuffer(device, &info, nullptr, &out.buffer), "vkCreateBuffer");

        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(device, out.buffer, &req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize  = req.size;
        alloc.memoryTypeIndex = findMemoryType(
            req.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );
        check(vkAllocateMemory(device, &alloc, nullptr, &out.memory), "vkAllocateMemory");
        check(vkBindBufferMemory(device, out.buffer, out.memory, 0), "vkBindBufferMemory");
        check(vkMapMemory(device, out.memory, 0, VK_WHOLE_SIZE, 0, &out.mapped), "vkMapMemory");
        out.capacity = size;
    }

    void VulkanRenderer::Impl::destroyBuffer(Buffer& b) const {
        if (b.buffer)
            vkDestroyBuffer(device, b.buffer, nullptr);
        if (b.memory)
            vkFreeMemory(device, b.memory, nullptr); // implicitly unmaps
        b = {};
    }

    // A slot's buffers were last used `framesInFlight` frames ago, so they can be
    // replaced right away when they are too small.
    void VulkanRenderer::Impl::ensureCapacity(Buffer& b, VkDeviceSize size, VkBufferUsageFlags usage) const {
        if (b.capacity >= size)
            return;
        destroyBuffer(b);
        createBuffer(b, std::max<VkDeviceSize>(size + size / 2, 64 * 1024), usage);
    }

    void VulkanRenderer::Impl::createAtlas(VkQueue queue, std::uint32_t queueFamily) {
        FontAtlas    atlas = context->fontAtlas();
        auto         width = static_cast<std::uint32_t>(atlas.width), height = static_cast<std::uint32_t>(atlas.height);
        VkDeviceSize byteSize = static_cast<VkDeviceSize>(width) * height;

        VkImageCreateInfo imageInfo{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        imageInfo.imageType     = VK_IMAGE_TYPE_2D;
        imageInfo.format        = VK_FORMAT_R8_UNORM;
        imageInfo.extent        = {width, height, 1};
        imageInfo.mipLevels     = 1;
        imageInfo.arrayLayers   = 1;
        imageInfo.samples       = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.tiling        = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.usage         = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        imageInfo.sharingMode   = VK_SHARING_MODE_EXCLUSIVE;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        check(vkCreateImage(device, &imageInfo, nullptr, &atlasImage), "vkCreateImage");

        VkMemoryRequirements req;
        vkGetImageMemoryRequirements(device, atlasImage, &req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize  = req.size;
        alloc.memoryTypeIndex = findMemoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        check(vkAllocateMemory(device, &alloc, nullptr, &atlasMemory), "vkAllocateMemory");
        check(vkBindImageMemory(device, atlasImage, atlasMemory, 0), "vkBindImageMemory");

        VkImageViewCreateInfo viewInfo{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        viewInfo.image            = atlasImage;
        viewInfo.viewType         = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format           = VK_FORMAT_R8_UNORM;
        viewInfo.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        check(vkCreateImageView(device, &viewInfo, nullptr, &atlasView), "vkCreateImageView");

        VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        samplerInfo.magFilter    = VK_FILTER_LINEAR;
        samplerInfo.minFilter    = VK_FILTER_LINEAR;
        samplerInfo.mipmapMode   = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        check(vkCreateSampler(device, &samplerInfo, nullptr, &sampler), "vkCreateSampler");

        // One-off upload through a staging buffer.
        Buffer        staging;
        VkCommandPool pool = VK_NULL_HANDLE;
        try {
            createBuffer(staging, byteSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            std::memcpy(staging.mapped, atlas.pixels, static_cast<std::size_t>(byteSize));

            VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
            poolInfo.flags            = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
            poolInfo.queueFamilyIndex = queueFamily;
            check(vkCreateCommandPool(device, &poolInfo, nullptr, &pool), "vkCreateCommandPool");

            VkCommandBufferAllocateInfo cmdInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
            cmdInfo.commandPool        = pool;
            cmdInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
            cmdInfo.commandBufferCount = 1;
            VkCommandBuffer cmd;
            check(vkAllocateCommandBuffers(device, &cmdInfo, &cmd), "vkAllocateCommandBuffers");

            VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");

            VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
            barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image                                             = atlasImage;
            barrier.subresourceRange                                  = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
            barrier.oldLayout                                         = VK_IMAGE_LAYOUT_UNDEFINED;
            barrier.newLayout                                         = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            barrier.srcAccessMask                                     = 0;
            barrier.dstAccessMask                                     = VK_ACCESS_TRANSFER_WRITE_BIT;
            vkCmdPipelineBarrier(
                cmd,
                VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                0,
                0,
                nullptr,
                0,
                nullptr,
                1,
                &barrier
            );

            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            region.imageExtent      = {width, height, 1};
            vkCmdCopyBufferToImage(cmd, staging.buffer, atlasImage, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

            barrier.oldLayout     = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            barrier.newLayout     = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(
                cmd,
                VK_PIPELINE_STAGE_TRANSFER_BIT,
                VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                0,
                0,
                nullptr,
                0,
                nullptr,
                1,
                &barrier
            );
            check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");

            VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            submit.commandBufferCount = 1;
            submit.pCommandBuffers    = &cmd;
            check(vkQueueSubmit(queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit");
            check(vkQueueWaitIdle(queue), "vkQueueWaitIdle");
        } catch (...) {
            if (pool)
                vkDestroyCommandPool(device, pool, nullptr);
            destroyBuffer(staging);
            throw;
        }
        vkDestroyCommandPool(device, pool, nullptr);
        destroyBuffer(staging);
    }

    void VulkanRenderer::Impl::createDescriptors() {
        VkDescriptorSetLayoutBinding binding{};
        binding.binding         = 0;
        binding.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        binding.descriptorCount = 1;
        binding.stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo layoutInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings    = &binding;
        check(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &setLayout), "vkCreateDescriptorSetLayout");

        VkDescriptorPoolSize       poolSize{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.maxSets       = 1;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes    = &poolSize;
        check(vkCreateDescriptorPool(device, &poolInfo, nullptr, &descriptorPool), "vkCreateDescriptorPool");

        VkDescriptorSetAllocateInfo allocInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocInfo.descriptorPool     = descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts        = &setLayout;
        check(vkAllocateDescriptorSets(device, &allocInfo, &descriptorSet), "vkAllocateDescriptorSets");

        VkDescriptorImageInfo imageInfo{sampler, atlasView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkWriteDescriptorSet  write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet          = descriptorSet;
        write.dstBinding      = 0;
        write.descriptorCount = 1;
        write.descriptorType  = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo      = &imageInfo;
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);

        VkPushConstantRange        range{VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(PushConstants)};
        VkPipelineLayoutCreateInfo pipelineLayoutInfo{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        pipelineLayoutInfo.setLayoutCount         = 1;
        pipelineLayoutInfo.pSetLayouts            = &setLayout;
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges    = &range;
        check(vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &pipelineLayout), "vkCreatePipelineLayout");
    }

    void VulkanRenderer::Impl::createPipeline() {
        VkShaderModule           vert = VK_NULL_HANDLE, frag = VK_NULL_HANDLE;
        VkShaderModuleCreateInfo moduleInfo{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        moduleInfo.codeSize = sizeof(detail::kVertexShader);
        moduleInfo.pCode    = detail::kVertexShader;
        check(vkCreateShaderModule(device, &moduleInfo, nullptr, &vert), "vkCreateShaderModule");
        moduleInfo.codeSize = sizeof(detail::kFragmentShader);
        moduleInfo.pCode    = detail::kFragmentShader;
        VkResult result     = vkCreateShaderModule(device, &moduleInfo, nullptr, &frag);
        if (result != VK_SUCCESS) {
            vkDestroyShaderModule(device, vert, nullptr);
            check(result, "vkCreateShaderModule");
        }

        VkPipelineShaderStageCreateInfo stages[2] = {};
        stages[0].sType = stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage                   = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module                  = vert;
        stages[0].pName                   = "main";
        stages[1].stage                   = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module                  = frag;
        stages[1].pName                   = "main";

        VkVertexInputBindingDescription   binding{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
        VkVertexInputAttributeDescription attributes[3] = {
            {0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, x)},
            {1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, u)},
            {2, 0, VK_FORMAT_R8G8B8A8_UNORM, offsetof(Vertex, color)},
        };
        VkPipelineVertexInputStateCreateInfo vertexInput{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vertexInput.vertexBindingDescriptionCount   = 1;
        vertexInput.pVertexBindingDescriptions      = &binding;
        vertexInput.vertexAttributeDescriptionCount = 3;
        vertexInput.pVertexAttributeDescriptions    = attributes;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{
            VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO
        };
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.viewportCount = 1;
        viewport.scissorCount  = 1;

        VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        raster.polygonMode = VK_POLYGON_MODE_FILL;
        raster.cullMode    = VK_CULL_MODE_NONE;
        raster.frontFace   = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        raster.lineWidth   = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        multisample.rasterizationSamples = samples;

        VkPipelineDepthStencilStateCreateInfo depthStencil{
            VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO
        }; // everything disabled

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.blendEnable         = VK_TRUE;
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.colorBlendOp        = VK_BLEND_OP_ADD;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.alphaBlendOp        = VK_BLEND_OP_ADD;
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        blend.attachmentCount = 1;
        blend.pAttachments    = &blendAttachment;

        VkDynamicState                   dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = 2;
        dynamic.pDynamicStates    = dynamicStates;

        VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        rendering.colorAttachmentCount    = 1;
        rendering.pColorAttachmentFormats = &colorFormat;
        rendering.depthAttachmentFormat   = depthFormat;
        rendering.stencilAttachmentFormat = stencilFormat;

        VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        info.pNext               = &rendering;
        info.stageCount          = 2;
        info.pStages             = stages;
        info.pVertexInputState   = &vertexInput;
        info.pInputAssemblyState = &inputAssembly;
        info.pViewportState      = &viewport;
        info.pRasterizationState = &raster;
        info.pMultisampleState   = &multisample;
        info.pDepthStencilState  = &depthStencil;
        info.pColorBlendState    = &blend;
        info.pDynamicState       = &dynamic;
        info.layout              = pipelineLayout;
        result                   = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &info, nullptr, &pipeline);

        vkDestroyShaderModule(device, vert, nullptr);
        vkDestroyShaderModule(device, frag, nullptr);
        check(result, "vkCreateGraphicsPipelines");
    }

    void VulkanRenderer::Impl::destroy() {
        for (Frame& f : frames) {
            destroyBuffer(f.vertices);
            destroyBuffer(f.indices);
        }
        if (pipeline)
            vkDestroyPipeline(device, pipeline, nullptr);
        if (pipelineLayout)
            vkDestroyPipelineLayout(device, pipelineLayout, nullptr);
        if (descriptorPool)
            vkDestroyDescriptorPool(device, descriptorPool, nullptr);
        if (setLayout)
            vkDestroyDescriptorSetLayout(device, setLayout, nullptr);
        if (sampler)
            vkDestroySampler(device, sampler, nullptr);
        if (atlasView)
            vkDestroyImageView(device, atlasView, nullptr);
        if (atlasImage)
            vkDestroyImage(device, atlasImage, nullptr);
        if (atlasMemory)
            vkFreeMemory(device, atlasMemory, nullptr);
    }

    VulkanRenderer::VulkanRenderer(const VulkanInitInfo& info, Context& context) : impl_(std::make_unique<Impl>()) {
        Impl& m = *impl_;
        if (!info.physicalDevice || !info.device || !info.queue || info.colorFormat == VK_FORMAT_UNDEFINED)
            throw std::runtime_error("snui: incomplete VulkanInitInfo");
        m.context        = &context;
        m.physicalDevice = info.physicalDevice;
        m.device         = info.device;
        m.colorFormat    = info.colorFormat;
        m.depthFormat    = info.depthFormat;
        m.stencilFormat  = info.stencilFormat;
        m.samples        = info.samples;
        m.frames.resize(std::max<std::uint32_t>(1, info.framesInFlight));
        try {
            m.createAtlas(info.queue, info.queueFamily);
            m.createDescriptors();
            m.createPipeline();
        } catch (...) {
            m.destroy();
            throw;
        }
    }

    VulkanRenderer::~VulkanRenderer() {
        impl_->destroy();
    }

    void VulkanRenderer::setFormats(VkFormat colorFormat, VkFormat depthFormat, VkFormat stencilFormat) {
        Impl& m         = *impl_;
        m.colorFormat   = colorFormat;
        m.depthFormat   = depthFormat;
        m.stencilFormat = stencilFormat;
        if (m.pipeline)
            vkDestroyPipeline(m.device, m.pipeline, nullptr);
        m.pipeline = VK_NULL_HANDLE;
        m.createPipeline();
    }

    void VulkanRenderer::render(VkCommandBuffer cmd) {
        Impl&    m    = *impl_;
        DrawData data = m.context->drawData();
        if (data.indexCount == 0 || data.displaySize.x <= 0 || data.displaySize.y <= 0)
            return;

        Impl::Frame& frame = m.frames[m.frameIndex];
        m.frameIndex       = (m.frameIndex + 1) % m.frames.size();

        VkDeviceSize vertexBytes = data.vertexCount * sizeof(Vertex);
        VkDeviceSize indexBytes  = data.indexCount * sizeof(std::uint32_t);
        m.ensureCapacity(frame.vertices, vertexBytes, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
        m.ensureCapacity(frame.indices, indexBytes, VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
        std::memcpy(frame.vertices.mapped, data.vertices, static_cast<std::size_t>(vertexBytes));
        std::memcpy(frame.indices.mapped, data.indices, static_cast<std::size_t>(indexBytes));

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m.pipeline);
        vkCmdBindDescriptorSets(
            cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m.pipelineLayout,
            0,
            1,
            &m.descriptorSet,
            0,
            nullptr
        );
        VkDeviceSize offset = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &frame.vertices.buffer, &offset);
        vkCmdBindIndexBuffer(cmd, frame.indices.buffer, 0, VK_INDEX_TYPE_UINT32);

        VkViewport viewport{0, 0, data.displaySize.x, data.displaySize.y, 0.0f, 1.0f};
        vkCmdSetViewport(cmd, 0, 1, &viewport);

        PushConstants pc{};
        pc.scale[0]     = 2.0f / data.displaySize.x;
        pc.scale[1]     = 2.0f / data.displaySize.y;
        pc.translate[0] = pc.translate[1] = -1.0f;
        pc.srgbTarget                     = isSrgb(m.colorFormat) ? 1 : 0;
        vkCmdPushConstants(cmd, m.pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(pc), &pc);

        for (std::size_t i = 0; i < data.commandCount; ++i) {
            const DrawCmd& draw = data.commands[i];
            float          x0   = std::clamp(draw.clip.x, 0.0f, data.displaySize.x);
            float          y0   = std::clamp(draw.clip.y, 0.0f, data.displaySize.y);
            float          x1   = std::clamp(draw.clip.x + draw.clip.w, 0.0f, data.displaySize.x);
            float          y1   = std::clamp(draw.clip.y + draw.clip.h, 0.0f, data.displaySize.y);
            if (x1 <= x0 || y1 <= y0 || draw.indexCount == 0)
                continue;

            VkRect2D scissor;
            scissor.offset = {static_cast<std::int32_t>(x0), static_cast<std::int32_t>(y0)};
            scissor.extent = {
                static_cast<std::uint32_t>(std::ceil(x1) - std::floor(x0)),
                static_cast<std::uint32_t>(std::ceil(y1) - std::floor(y0))
            };
            vkCmdSetScissor(cmd, 0, 1, &scissor);
            vkCmdDrawIndexed(cmd, draw.indexCount, 1, draw.firstIndex, 0, 0);
        }
    }

} // namespace snui
