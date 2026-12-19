#include "FontRendererVulkan.h"

#include "BoronGui.h"
#include "BGE_ASSERTS.h"

#include "Vulkan/VulkanHelpers.h"
#include "Vulkan/Helpers/Multisampling.h"

#include "Shaders/Vulkan/TextVertexShader.h"
#include "Shaders/Vulkan/TextFragmentShader.h"
#include "FontLoaderVulkan.h"

#if VULKAN == 1
bool Borongui::FontRendererVulkan::IInit() {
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
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device;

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
    if (!UploadText(p_fontDrawingStruct.text->getTextLayout())) {
        CreateError("Failed to UploadText");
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

	return true;
}

bool Borongui::FontRendererVulkan::ReSize(const GPUVector2& p_newSize) {
	return true;
}

bool Borongui::FontRendererVulkan::createPipeline() {
	CreateInfo("Initing VulkanPipeline for text");

	VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device;
	VkRenderPass renderPass = BoronGui::getBackend()->getBoronGuiNeeds().renderPass;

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

    auto bindingDescription = Vertex2d::getBindingDescription();
    auto attributeDescriptions = FontVertex::getAttributeDescriptions();

    VkPipelineVertexInputStateCreateInfo vertexInputInfo{};

    vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputInfo.vertexBindingDescriptionCount = 0;
    vertexInputInfo.pVertexBindingDescriptions = nullptr;

    vertexInputInfo.vertexAttributeDescriptionCount = 0;
    vertexInputInfo.pVertexAttributeDescriptions = nullptr;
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
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device;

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
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device;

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

bool Borongui::FontRendererVulkan::createDescriptorSet(VkImageView p_fontImageView, VkSampler p_fontSampler) {
    VkDevice device = BoronGui::getBackend()->getBoronGuiNeeds().device;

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
    return true;
}

/* My notes :D
VkBuffer	Fonttien vertex-data
VkDeviceMemory	Vertex-bufferin muisti
VkBuffer	Index-data
VkDeviceMemory	Index-bufferin muisti
*/
#endif