#include "GLOBALS.h"

#if VULKAN == 1
#include "vulkan/vulkan.h"
inline VkPipelineMultisampleStateCreateInfo createMultiSamplingCreateInfo(VkBool32 p_sampleShadingEnable = VK_FALSE, VkSampleCountFlagBits p_rasterizationSamples = VK_SAMPLE_COUNT_1_BIT) {
    VkPipelineMultisampleStateCreateInfo multisampling{};

    multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampling.sampleShadingEnable = p_sampleShadingEnable;
    multisampling.rasterizationSamples = p_rasterizationSamples;

    return multisampling;
}
#endif