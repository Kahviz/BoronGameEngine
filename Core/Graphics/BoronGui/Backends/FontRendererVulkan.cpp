#include "FontRendererVulkan.h"

#include "BoronGui.h"
#include "BGE_ASSERTS.h"

#include "Vulkan/VulkanHelpers.h"
#include "Vulkan/Helpers/Multisampling.h"

#include "Shaders/Vulkan/TextVertexShader.h"
#include "Shaders/Vulkan/TextFragmentShader.h"
#include "FontLoaderVulkan.h"

bool Borongui::FontRendererVulkan::IInit() {
    if (BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice == VK_NULL_HANDLE) {
        CreateError("vulkan device cannot be nullptr");
    }

    if (!createDescriptorSetLayout()) {
        CreateError("createDescriptorSetLayout failed");
        return false;
    }

    if (!createPipeline()) {
        CreateError("createPipeline failed");
        return false;
    }

    if (!createDescriptorPool()) {
        CreateError("createDescriptorPool failed");
        return false;
    }

    CreateSuccess("FontRendering for Vulkan initing was succesful");
	return true;
}

bool Borongui::FontRendererVulkan::Destroy() {
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice;

	if (m_vertShaderModule != VK_NULL_HANDLE) {
		vkDestroyShaderModule(device, m_vertShaderModule, nullptr);
        m_vertShaderModule = VK_NULL_HANDLE;
	}

	if (m_fragShaderModule != VK_NULL_HANDLE) {
        vkDestroyShaderModule(device, m_fragShaderModule, nullptr);
        m_fragShaderModule = VK_NULL_HANDLE;
	}

	if (m_graphicsPipeline != VK_NULL_HANDLE) {
		vkDestroyPipeline(device, m_graphicsPipeline, nullptr);
        m_graphicsPipeline = VK_NULL_HANDLE;
	}

	if (m_pipelineLayout != VK_NULL_HANDLE) {
		vkDestroyPipelineLayout(device, m_pipelineLayout, nullptr);
        m_pipelineLayout = VK_NULL_HANDLE;
	}

	if (m_descriptorPool != VK_NULL_HANDLE) {
		vkDestroyDescriptorPool(device, m_descriptorPool, nullptr);
        m_descriptorPool = VK_NULL_HANDLE;
	}

    if (m_descriptorSetLayout != VK_NULL_HANDLE) {
        vkDestroyDescriptorSetLayout(device, m_descriptorSetLayout, nullptr);
        m_descriptorSetLayout = VK_NULL_HANDLE;
    }
   
	return true;
}

bool Borongui::FontRendererVulkan::DrawText(const Borongui::FontDrawingStruct& p_fontDrawingStruct) {
    Borongui::BoronGuiNeedsStruct boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();
    
    if (!UploadText(p_fontDrawingStruct.text->getTextLayout())) {
        CreateError("Failed to UploadText");
        return false;
    }

    auto* fontLoader = dynamic_cast<FontLoaderVulkan*>(p_fontDrawingStruct.fontLoader);

    if (!fontLoader) {
        CreateError("Failed to cast fontLoader to FontLoaderVulkan");
        return false;
    }

    if (!createDescriptorSet(fontLoader->getImageView(), fontLoader->getSampler())) {
        CreateError("Failed to createDescriptorSet");
        return false;
    }

    if (m_currentIndexCount != 0) {
        Bind(boronGuiNeeds.vulkan.commandBuffer);
        BindBuffers(boronGuiNeeds.vulkan.commandBuffer);
        Draw(boronGuiNeeds.vulkan.commandBuffer);
    }

	return true;
}

bool Borongui::FontRendererVulkan::ReSize(const GPUVector2& p_newSize) {
	return true;
}

void Borongui::FontRendererVulkan::UploadTextToBatch(const FontDrawingStruct& p_fontDrawingStruct) {
    auto* fontLoader = dynamic_cast<FontLoaderVulkan*>(p_fontDrawingStruct.fontLoader);
    if (!fontLoader) {
        CreateError("Failed to cast fontLoader to FontLoaderVulkan");
        return;
    }

    if (!createDescriptorSet(fontLoader->getImageView(), fontLoader->getSampler())) {
        CreateError("Failed to createDescriptorSet");
        return;
    }

    const Borongui::TextLayout& layout = p_fontDrawingStruct.text->getTextLayout();
    const std::vector<FontVertex>& verts = layout.getVertices();
    const std::vector<uint32_t>& indicies = layout.getIndices();
    
    const uint32_t baseVertex = static_cast<uint32_t>(m_batchVertices.size());

    m_batchVertices.insert(m_batchVertices.end(), verts.begin(), verts.end());

    for (uint32_t index : indicies) {
        m_batchIndices.push_back(index + baseVertex);
    }
}

void Borongui::FontRendererVulkan::DrawBatch() {
    if (m_batchIndices.empty() || m_batchVertices.empty()) {
        return;
    }

    Borongui::BoronGuiNeedsStruct needs = BoronGui::getBackend()->getBoronGuiNeeds();
    VkCommandBuffer commandBuffer = needs.vulkan.commandBuffer;

    m_viewportPushConstant.viewportSize = {
        static_cast<float>(screen_width),
        static_cast<float>(screen_height)
    };

    UploadBatch();

    Bind(commandBuffer);
    BindBuffers(commandBuffer);
    m_currentIndexCount = static_cast<uint32_t>(m_batchIndices.size());
    Draw(commandBuffer);

    m_batchVertices.clear();
    m_batchIndices.clear();
}

void Borongui::FontRendererVulkan::UploadBatch() {
    Borongui::BoronGuiNeedsStruct needs = BoronGui::getBackend()->getBoronGuiNeeds();

    const VkDeviceSize vertexSize = m_batchVertices.size() * sizeof(FontVertex);
    const VkDeviceSize indexSize = m_batchIndices.size() * sizeof(uint32_t);

    if (!m_vertexBuffer.isCreated() || !m_indexBuffer.isCreated()) {
        m_vertexBuffer.Create(needs.device.vkDevice, needs.vulkan.physicalDevice, vertexSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        m_indexBuffer.Create(needs.device.vkDevice, needs.vulkan.physicalDevice, indexSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        m_vertexCapacity = vertexSize;
        m_indexCapacity = indexSize;
    }
    else {
        if (vertexSize > m_vertexCapacity) {
            m_vertexCapacity = vertexSize * 2;
            m_vertexBuffer.Resize(m_vertexCapacity, needs.vulkan.commandPool, needs.vulkan.graphicsQueue);
        }
        if (indexSize > m_indexCapacity) {
            m_indexCapacity = indexSize * 2;
            m_indexBuffer.Resize(m_indexCapacity, needs.vulkan.commandPool, needs.vulkan.graphicsQueue);
        }
    }

    m_vertexBuffer.UploadData(m_batchVertices.data(), vertexSize);
    m_indexBuffer.UploadData(m_batchIndices.data(), indexSize);
}

bool Borongui::FontRendererVulkan::createPipeline() {
	CreateInfo("Initing VulkanPipeline for text");

	VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice;
	VkRenderPass renderPass = BoronGui::getBackend()->getBoronGuiNeeds().vulkan.renderPass;

	auto vertShaderCode = ReadShader(TextVertexShader);
	auto fragShaderCode = ReadShader(TextFragmentShader);

	m_vertShaderModule = CreateShaderModule(device, vertShaderCode);
	m_fragShaderModule = CreateShaderModule(device, fragShaderCode);

    VkPipelineShaderStageCreateInfo vertShaderStageInfo{};

    vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
    vertShaderStageInfo.module = m_vertShaderModule;
    vertShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo fragShaderStageInfo{};

    fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    fragShaderStageInfo.module = m_fragShaderModule;
    fragShaderStageInfo.pName = "main";

    VkPipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

    auto bindingDescription = FontVertex::getBindingDescription();
    auto attributeDescriptions = FontVertex::getAttributeDescriptions();

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};

    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

    VkPipelineInputAssemblyStateCreateInfo inputAssembly{};

    inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    inputAssembly.primitiveRestartEnable = VK_FALSE;

    VkPipelineViewportStateCreateInfo viewportState{};

    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.scissorCount = 1;

    VkPipelineRasterizationStateCreateInfo rasterizer{};

    rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizer.depthClampEnable = VK_FALSE;
    rasterizer.rasterizerDiscardEnable = VK_FALSE;
    rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
    rasterizer.lineWidth = 1.0f;
    rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rasterizer.depthBiasEnable = VK_FALSE;
    rasterizer.cullMode = VK_CULL_MODE_NONE;

    VkPipelineMultisampleStateCreateInfo multisampling = createMultiSamplingCreateInfo(); //TODO: make for every component a func like this in the arcitecture update

    VkPipelineDepthStencilStateCreateInfo depthStencil{};

    depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencil.depthTestEnable = VK_FALSE;
    depthStencil.depthWriteEnable = VK_FALSE;
    depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
    depthStencil.depthBoundsTestEnable = VK_FALSE;
    depthStencil.stencilTestEnable = VK_FALSE;

    VkPipelineColorBlendAttachmentState colorBlendAttachment{};

    colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    colorBlendAttachment.blendEnable = VK_TRUE;
    colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;

    VkPipelineColorBlendStateCreateInfo colorBlending{};

    colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlending.logicOpEnable = VK_FALSE;
    colorBlending.attachmentCount = 1;
    colorBlending.pAttachments = &colorBlendAttachment;


    //PushConstant
    VkPushConstantRange viewportPushConstant = CreatePushConstantRange(VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(ViewportPushConstant));

    std::vector<VkPushConstantRange> pushConstants{};

    pushConstants.push_back(viewportPushConstant);

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};

    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &m_descriptorSetLayout;
    pipelineLayoutInfo.pPushConstantRanges = pushConstants.data();
    pipelineLayoutInfo.pushConstantRangeCount = static_cast<uint32_t>(pushConstants.size());

    if (!BGE_ASSERT_VKRESULT(vkCreatePipelineLayout(device, &pipelineLayoutInfo, nullptr, &m_pipelineLayout), "Failed to create pipeline layout")) {
        return false;
    }

    VkPipelineDynamicStateCreateInfo dynamicState{};

    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;

    VkDynamicState dynamicStates[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
    };

    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkGraphicsPipelineCreateInfo pipelineInfo{};

    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = shaderStages;
    pipelineInfo.pVertexInputState = &vertexInputInfo;
    pipelineInfo.pInputAssemblyState = &inputAssembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &rasterizer;
    pipelineInfo.pMultisampleState = &multisampling;
    pipelineInfo.pDepthStencilState = &depthStencil;
    pipelineInfo.pColorBlendState = &colorBlending;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = m_pipelineLayout;
    pipelineInfo.renderPass = renderPass;
    pipelineInfo.subpass = 0;

    if (!BGE_ASSERT_VKRESULT(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_graphicsPipeline), "Failed to create graphics pipeline")) {
        return false;
    }

    return true;
}

bool Borongui::FontRendererVulkan::createDescriptorPool() {
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice;

    std::array<VkDescriptorPoolSize, 1> poolSizes{};

    poolSizes[0].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSizes[0].descriptorCount = 1;

    VkDescriptorPoolCreateInfo poolInfo{};

    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
    poolInfo.pPoolSizes = poolSizes.data();
    poolInfo.maxSets = 1;

    if (!BGE_ASSERT_VKRESULT(vkCreateDescriptorPool(device, &poolInfo, nullptr, &m_descriptorPool), "Failed to create descriptor pool")) {
        return false;
    }

    return true;
}

bool Borongui::FontRendererVulkan::createDescriptorSetLayout() {
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice;

    VkDescriptorSetLayoutBinding samplerLayoutBinding{};

    samplerLayoutBinding.binding = 0;
    samplerLayoutBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    samplerLayoutBinding.descriptorCount = 1;
    samplerLayoutBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    samplerLayoutBinding.pImmutableSamplers = nullptr;

    VkDescriptorSetLayoutCreateInfo layoutInfo{};

    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &samplerLayoutBinding;

    if (!BGE_ASSERT_VKRESULT(vkCreateDescriptorSetLayout(device, &layoutInfo, nullptr, &m_descriptorSetLayout), "Failed to createDescriptorSetLayout")) {
        return false;
    }

    return true;
}

bool Borongui::FontRendererVulkan::createBuffers(const Borongui::TextLayout& p_textLayout) {
    Borongui::BoronGuiNeedsStruct boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    const VkDeviceSize vertexSize = p_textLayout.getVertices().size() * sizeof(FontVertex);
    const VkDeviceSize indexSize = p_textLayout.getIndices().size() * sizeof(uint32_t);

    if (!m_vertexBuffer.Create(boronGuiNeeds.device.vkDevice, boronGuiNeeds.vulkan.physicalDevice, vertexSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
        CreateError("Failed to create vertexBuffer");
    }
    if (!m_indexBuffer.Create(boronGuiNeeds.device.vkDevice, boronGuiNeeds.vulkan.physicalDevice, indexSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)) {
        CreateError("Failed to create indexBuffer");
    }

    return true;
}

bool Borongui::FontRendererVulkan::createDescriptorSet(VkImageView p_fontImageView, VkSampler p_fontSampler) {
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device.vkDevice;

    if (m_currentImageView == p_fontImageView && m_currentSampler == p_fontSampler) {
        return true;
    }

    if (!m_descriptorSetAllocated) {
        VkDescriptorSetAllocateInfo allocInfo{};

        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;

        allocInfo.descriptorPool = m_descriptorPool;
        allocInfo.descriptorSetCount = 1;
        allocInfo.pSetLayouts = &m_descriptorSetLayout;

        if (!BGE_ASSERT_VKRESULT(vkAllocateDescriptorSets(device, &allocInfo, &m_descriptorSet), "Failed to allocate descriptor set")) {
            return false;
        }

        m_descriptorSetAllocated = true;
    }

    VkDescriptorImageInfo imageInfo{};

    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

    imageInfo.imageView = p_fontImageView;
    imageInfo.sampler = p_fontSampler;

    VkWriteDescriptorSet descriptorWrite{};

    descriptorWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;

    descriptorWrite.dstSet = m_descriptorSet;
    descriptorWrite.dstBinding = 0;
    descriptorWrite.dstArrayElement = 0;
    descriptorWrite.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;

    descriptorWrite.descriptorCount = 1;
    descriptorWrite.pImageInfo = &imageInfo;

    vkUpdateDescriptorSets(device, 1, &descriptorWrite, 0, nullptr);

    m_currentImageView = p_fontImageView;
    m_currentSampler = p_fontSampler;

    return true;
}

bool Borongui::FontRendererVulkan::UploadText(const Borongui::TextLayout& p_textLayout) {
    if (p_textLayout.getVertices().empty() || p_textLayout.getIndices().empty()) {
        m_currentIndexCount = 0;
        return true;
    }

    Borongui::BoronGuiNeedsStruct boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    m_viewportPushConstant.viewportSize = {
         static_cast<float>(screen_width),
         static_cast<float>(screen_height)
    };

    m_currentIndexCount = static_cast<uint32_t>(p_textLayout.getIndices().size());

    const VkDeviceSize vertexSize = p_textLayout.getVertices().size() * sizeof(FontVertex);
    const VkDeviceSize indexSize = p_textLayout.getIndices().size() * sizeof(uint32_t);

    static VkDeviceSize lastVertexSize = 0;
    static VkDeviceSize lastIndexSize = 0;

    const bool buffersCreated = m_vertexBuffer.isCreated() && m_indexBuffer.isCreated();

    if (!buffersCreated) [[unlikely]] {
        createBuffers(p_textLayout);
    }
    else if (lastVertexSize != vertexSize || lastIndexSize != indexSize) [[unlikely]] {
        m_vertexBuffer.Resize(vertexSize, boronGuiNeeds.vulkan.commandPool, boronGuiNeeds.vulkan.graphicsQueue);

        m_indexBuffer.Resize(indexSize, boronGuiNeeds.vulkan.commandPool, boronGuiNeeds.vulkan.graphicsQueue);
    }

    m_vertexBuffer.UploadData(p_textLayout.getVertices().data(), vertexSize);
    m_indexBuffer.UploadData(p_textLayout.getIndices().data(), indexSize);

    lastVertexSize = vertexSize;
    lastIndexSize = indexSize;

    return true;
}

void Borongui::FontRendererVulkan::Bind(VkCommandBuffer p_commandBuffer) {
    Borongui::BoronGuiNeedsStruct boronGuiNeeds = BoronGui::getBackend()->getBoronGuiNeeds();

    vkCmdBindPipeline(p_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_graphicsPipeline);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = (float)boronGuiNeeds.vulkan.swapchainExtent.width;
    viewport.height = (float)boronGuiNeeds.vulkan.swapchainExtent.height;
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(p_commandBuffer, 0, 1, &viewport);

    VkRect2D scissor{};

    scissor.offset = { 0, 0 };
    scissor.extent = boronGuiNeeds.vulkan.swapchainExtent;
    vkCmdSetScissor(p_commandBuffer, 0, 1, &scissor);

    vkCmdBindDescriptorSets(p_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout, 0, 1, &m_descriptorSet, 0, nullptr);
    vkCmdPushConstants(p_commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(ViewportPushConstant), &m_viewportPushConstant);
}

void Borongui::FontRendererVulkan::BindBuffers(VkCommandBuffer p_commandBuffer) {
    VkBuffer vertexBuffer = m_vertexBuffer.getBuffer();
    VkDeviceSize offset = 0;

    vkCmdBindVertexBuffers(p_commandBuffer, 0, 1, &vertexBuffer, &offset);
    vkCmdBindIndexBuffer(p_commandBuffer, m_indexBuffer.getBuffer(), 0, VK_INDEX_TYPE_UINT32);
}

void Borongui::FontRendererVulkan::Draw(VkCommandBuffer p_commandBuffer) {
    vkCmdDrawIndexed(p_commandBuffer, m_currentIndexCount, 1, 0, 0, 0);
}