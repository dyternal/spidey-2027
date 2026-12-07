#pragma once

#include <stdint.h>
#include <windows.h>

typedef uint32_t VkFlags;
typedef uint32_t VkBool32;
typedef uint64_t VkDeviceSize;
typedef int32_t  VkResult;

#define VK_TRUE  1
#define VK_FALSE 0
#define VK_SUCCESS 0
#define VK_SUBOPTIMAL_KHR 1000001003
#define VK_ERROR_OUT_OF_DATE_KHR -1000001004
#define VK_WHOLE_SIZE (~0ULL)
#define VK_NULL_HANDLE 0

typedef void* VkInstance;
typedef void* VkPhysicalDevice;
typedef void* VkDevice;
typedef void* VkQueue;
typedef void* VkCommandBuffer;

typedef uint64_t VkSurfaceKHR;
typedef uint64_t VkSwapchainKHR;
typedef uint64_t VkImage;
typedef uint64_t VkImageView;
typedef uint64_t VkDeviceMemory;
typedef uint64_t VkBuffer;
typedef uint64_t VkRenderPass;
typedef uint64_t VkFramebuffer;
typedef uint64_t VkShaderModule;
typedef uint64_t VkPipelineLayout;
typedef uint64_t VkPipeline;
typedef uint64_t VkDescriptorSetLayout;
typedef uint64_t VkDescriptorPool;
typedef uint64_t VkDescriptorSet;
typedef uint64_t VkSampler;
typedef uint64_t VkCommandPool;
typedef uint64_t VkSemaphore;
typedef uint64_t VkFence;

enum {
	VK_STRUCTURE_TYPE_APPLICATION_INFO = 0,
	VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO = 1,
	VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO = 2,
	VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO = 3,
	VK_STRUCTURE_TYPE_SUBMIT_INFO = 4,
	VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO = 5,
	VK_STRUCTURE_TYPE_FENCE_CREATE_INFO = 8,
	VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO = 9,
	VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO = 12,
	VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO = 14,
	VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO = 15,
	VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO = 16,
	VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO = 18,
	VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO = 19,
	VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO = 20,
	VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO = 22,
	VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO = 23,
	VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO = 24,
	VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO = 25,
	VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO = 26,
	VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO = 27,
	VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO = 28,
	VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO = 30,
	VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO = 31,
	VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO = 32,
	VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO = 33,
	VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO = 34,
	VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET = 35,
	VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO = 37,
	VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO = 38,
	VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO = 39,
	VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO = 40,
	VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO = 42,
	VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO = 43,
	VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER = 45,
	VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR = 1000009000,
	VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR = 1000001000,
	VK_STRUCTURE_TYPE_PRESENT_INFO_KHR = 1000001001,
};

enum {
	VK_FORMAT_R8G8B8A8_UNORM = 37,
	VK_FORMAT_B8G8R8A8_UNORM = 44,
	VK_FORMAT_R32G32_SFLOAT = 103,
	VK_FORMAT_R32G32B32A32_SFLOAT = 109,
	VK_FORMAT_D16_UNORM = 124,
	VK_FORMAT_D32_SFLOAT = 126,
};

enum {
	VK_IMAGE_LAYOUT_UNDEFINED = 0,
	VK_IMAGE_LAYOUT_GENERAL = 1,
	VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL = 2,
	VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL = 3,
	VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL = 5,
	VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL = 6,
	VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL = 7,
	VK_IMAGE_LAYOUT_PRESENT_SRC_KHR = 1000001002,
};

enum {
	VK_QUEUE_GRAPHICS_BIT = 0x1,
	VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT = 0x1,
	VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT = 0x2,
	VK_MEMORY_PROPERTY_HOST_COHERENT_BIT = 0x4,
	VK_BUFFER_USAGE_TRANSFER_SRC_BIT = 0x1,
	VK_BUFFER_USAGE_VERTEX_BUFFER_BIT = 0x80,
	VK_IMAGE_USAGE_TRANSFER_DST_BIT = 0x2,
	VK_IMAGE_USAGE_SAMPLED_BIT = 0x4,
	VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT = 0x10,
	VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT = 0x20,
	VK_IMAGE_ASPECT_COLOR_BIT = 0x1,
	VK_IMAGE_ASPECT_DEPTH_BIT = 0x2,
	VK_SHADER_STAGE_VERTEX_BIT = 0x1,
	VK_SHADER_STAGE_FRAGMENT_BIT = 0x10,
	VK_SHADER_STAGE_ALL_GRAPHICS = 0x1F,
	VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER = 1,
	VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT = 0x2,
	VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT = 0x1,
	VK_FENCE_CREATE_SIGNALED_BIT = 0x1,
	VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT = 0x1,
	VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT = 0x80,
	VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT = 0x400,
	VK_PIPELINE_STAGE_TRANSFER_BIT = 0x1000,
	VK_ACCESS_TRANSFER_WRITE_BIT = 0x1000,
	VK_ACCESS_SHADER_READ_BIT = 0x20,
	VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT = 0x100,
	VK_COMPARE_OP_NEVER = 0,
	VK_COMPARE_OP_LESS = 1,
	VK_COMPARE_OP_EQUAL = 2,
	VK_COMPARE_OP_LESS_OR_EQUAL = 3,
	VK_COMPARE_OP_GREATER = 4,
	VK_COMPARE_OP_NOT_EQUAL = 5,
	VK_COMPARE_OP_GREATER_OR_EQUAL = 6,
	VK_COMPARE_OP_ALWAYS = 7,
	VK_BLEND_FACTOR_ZERO = 0,
	VK_BLEND_FACTOR_ONE = 1,
	VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR = 4,
	VK_BLEND_FACTOR_SRC_ALPHA = 6,
	VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA = 7,
	VK_BLEND_OP_ADD = 0,
	VK_FILTER_NEAREST = 0,
	VK_FILTER_LINEAR = 1,
	VK_SAMPLER_ADDRESS_MODE_REPEAT = 0,
	VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE = 2,
	VK_PRESENT_MODE_IMMEDIATE_KHR = 0,
	VK_PRESENT_MODE_MAILBOX_KHR = 1,
	VK_PRESENT_MODE_FIFO_KHR = 2,
	VK_DYNAMIC_STATE_VIEWPORT = 0,
	VK_DYNAMIC_STATE_SCISSOR = 1,
};

struct VkApplicationInfo { int sType; const void* pNext; const char* pApplicationName; uint32_t applicationVersion; const char* pEngineName; uint32_t engineVersion; uint32_t apiVersion; };
struct VkInstanceCreateInfo { int sType; const void* pNext; VkFlags flags; const VkApplicationInfo* pApplicationInfo; uint32_t enabledLayerCount; const char* const* ppEnabledLayerNames; uint32_t enabledExtensionCount; const char* const* ppEnabledExtensionNames; };
struct VkWin32SurfaceCreateInfoKHR { int sType; const void* pNext; VkFlags flags; HINSTANCE hinstance; HWND hwnd; };
struct VkExtent2D { uint32_t width; uint32_t height; };
struct VkExtent3D { uint32_t width; uint32_t height; uint32_t depth; };
struct VkOffset2D { int32_t x; int32_t y; };
struct VkOffset3D { int32_t x; int32_t y; int32_t z; };
struct VkRect2D { VkOffset2D offset; VkExtent2D extent; };
struct VkViewport { float x, y, width, height, minDepth, maxDepth; };
struct VkQueueFamilyProperties { VkFlags queueFlags; uint32_t queueCount; uint32_t timestampValidBits; VkExtent3D minImageTransferGranularity; };
struct VkDeviceQueueCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t queueFamilyIndex; uint32_t queueCount; const float* pQueuePriorities; };
struct VkDeviceCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t queueCreateInfoCount; const VkDeviceQueueCreateInfo* pQueueCreateInfos; uint32_t enabledLayerCount; const char* const* ppEnabledLayerNames; uint32_t enabledExtensionCount; const char* const* ppEnabledExtensionNames; const void* pEnabledFeatures; };
struct VkMemoryType { VkFlags propertyFlags; uint32_t heapIndex; };
struct VkMemoryHeap { VkDeviceSize size; VkFlags flags; };
struct VkPhysicalDeviceMemoryProperties { uint32_t memoryTypeCount; VkMemoryType memoryTypes[32]; uint32_t memoryHeapCount; VkMemoryHeap memoryHeaps[16]; };
struct VkFormatProperties { VkFlags linearTilingFeatures; VkFlags optimalTilingFeatures; VkFlags bufferFeatures; };
struct VkSurfaceCapabilitiesKHR { uint32_t minImageCount, maxImageCount; VkExtent2D currentExtent, minImageExtent, maxImageExtent; uint32_t maxImageArrayLayers; VkFlags supportedTransforms; int currentTransform; VkFlags supportedCompositeAlpha, supportedUsageFlags; };
struct VkSurfaceFormatKHR { int format; int colorSpace; };
struct VkSwapchainCreateInfoKHR { int sType; const void* pNext; VkFlags flags; VkSurfaceKHR surface; uint32_t minImageCount; int imageFormat; int imageColorSpace; VkExtent2D imageExtent; uint32_t imageArrayLayers; VkFlags imageUsage; int imageSharingMode; uint32_t queueFamilyIndexCount; const uint32_t* pQueueFamilyIndices; int preTransform; int compositeAlpha; int presentMode; VkBool32 clipped; VkSwapchainKHR oldSwapchain; };
struct VkComponentMapping { int r, g, b, a; };
struct VkImageSubresourceRange { VkFlags aspectMask; uint32_t baseMipLevel, levelCount, baseArrayLayer, layerCount; };
struct VkImageViewCreateInfo { int sType; const void* pNext; VkFlags flags; VkImage image; int viewType; int format; VkComponentMapping components; VkImageSubresourceRange subresourceRange; };
struct VkImageCreateInfo { int sType; const void* pNext; VkFlags flags; int imageType; int format; VkExtent3D extent; uint32_t mipLevels, arrayLayers; int samples, tiling; VkFlags usage; int sharingMode; uint32_t queueFamilyIndexCount; const uint32_t* pQueueFamilyIndices; int initialLayout; };
struct VkBufferCreateInfo { int sType; const void* pNext; VkFlags flags; VkDeviceSize size; VkFlags usage; int sharingMode; uint32_t queueFamilyIndexCount; const uint32_t* pQueueFamilyIndices; };
struct VkMemoryRequirements { VkDeviceSize size; VkDeviceSize alignment; uint32_t memoryTypeBits; };
struct VkMemoryAllocateInfo { int sType; const void* pNext; VkDeviceSize allocationSize; uint32_t memoryTypeIndex; };
struct VkAttachmentDescription { VkFlags flags; int format; int samples; int loadOp, storeOp, stencilLoadOp, stencilStoreOp, initialLayout, finalLayout; };
struct VkAttachmentReference { uint32_t attachment; int layout; };
struct VkSubpassDescription { VkFlags flags; int pipelineBindPoint; uint32_t inputAttachmentCount; const VkAttachmentReference* pInputAttachments; uint32_t colorAttachmentCount; const VkAttachmentReference* pColorAttachments; const VkAttachmentReference* pResolveAttachments; const VkAttachmentReference* pDepthStencilAttachment; uint32_t preserveAttachmentCount; const uint32_t* pPreserveAttachments; };
struct VkSubpassDependency { uint32_t srcSubpass, dstSubpass; VkFlags srcStageMask, dstStageMask, srcAccessMask, dstAccessMask, dependencyFlags; };
struct VkRenderPassCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t attachmentCount; const VkAttachmentDescription* pAttachments; uint32_t subpassCount; const VkSubpassDescription* pSubpasses; uint32_t dependencyCount; const VkSubpassDependency* pDependencies; };
struct VkFramebufferCreateInfo { int sType; const void* pNext; VkFlags flags; VkRenderPass renderPass; uint32_t attachmentCount; const VkImageView* pAttachments; uint32_t width, height, layers; };
struct VkShaderModuleCreateInfo { int sType; const void* pNext; VkFlags flags; size_t codeSize; const uint32_t* pCode; };
struct VkDescriptorSetLayoutBinding { uint32_t binding; int descriptorType; uint32_t descriptorCount; VkFlags stageFlags; const VkSampler* pImmutableSamplers; };
struct VkDescriptorSetLayoutCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t bindingCount; const VkDescriptorSetLayoutBinding* pBindings; };
struct VkDescriptorPoolSize { int type; uint32_t descriptorCount; };
struct VkDescriptorPoolCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t maxSets; uint32_t poolSizeCount; const VkDescriptorPoolSize* pPoolSizes; };
struct VkDescriptorSetAllocateInfo { int sType; const void* pNext; VkDescriptorPool descriptorPool; uint32_t descriptorSetCount; const VkDescriptorSetLayout* pSetLayouts; };
struct VkDescriptorImageInfo { VkSampler sampler; VkImageView imageView; int imageLayout; };
struct VkWriteDescriptorSet { int sType; const void* pNext; VkDescriptorSet dstSet; uint32_t dstBinding, dstArrayElement, descriptorCount; int descriptorType; const VkDescriptorImageInfo* pImageInfo; const void* pBufferInfo; const void* pTexelBufferView; };
struct VkPushConstantRange { VkFlags stageFlags; uint32_t offset, size; };
struct VkPipelineLayoutCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t setLayoutCount; const VkDescriptorSetLayout* pSetLayouts; uint32_t pushConstantRangeCount; const VkPushConstantRange* pPushConstantRanges; };
struct VkPipelineShaderStageCreateInfo { int sType; const void* pNext; VkFlags flags; int stage; VkShaderModule module; const char* pName; const void* pSpecializationInfo; };
struct VkVertexInputBindingDescription { uint32_t binding, stride; int inputRate; };
struct VkVertexInputAttributeDescription { uint32_t location, binding; int format; uint32_t offset; };
struct VkPipelineVertexInputStateCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t vertexBindingDescriptionCount; const VkVertexInputBindingDescription* pVertexBindingDescriptions; uint32_t vertexAttributeDescriptionCount; const VkVertexInputAttributeDescription* pVertexAttributeDescriptions; };
struct VkPipelineInputAssemblyStateCreateInfo { int sType; const void* pNext; VkFlags flags; int topology; VkBool32 primitiveRestartEnable; };
struct VkPipelineViewportStateCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t viewportCount; const VkViewport* pViewports; uint32_t scissorCount; const VkRect2D* pScissors; };
struct VkPipelineRasterizationStateCreateInfo { int sType; const void* pNext; VkFlags flags; VkBool32 depthClampEnable, rasterizerDiscardEnable; int polygonMode; VkFlags cullMode; int frontFace; VkBool32 depthBiasEnable; float depthBiasConstantFactor, depthBiasClamp, depthBiasSlopeFactor, lineWidth; };
struct VkPipelineMultisampleStateCreateInfo { int sType; const void* pNext; VkFlags flags; int rasterizationSamples; VkBool32 sampleShadingEnable; float minSampleShading; const uint32_t* pSampleMask; VkBool32 alphaToCoverageEnable, alphaToOneEnable; };
struct VkStencilOpState { int failOp, passOp, depthFailOp, compareOp; uint32_t compareMask, writeMask, reference; };
struct VkPipelineDepthStencilStateCreateInfo { int sType; const void* pNext; VkFlags flags; VkBool32 depthTestEnable, depthWriteEnable; int depthCompareOp; VkBool32 depthBoundsTestEnable, stencilTestEnable; VkStencilOpState front, back; float minDepthBounds, maxDepthBounds; };
struct VkPipelineColorBlendAttachmentState { VkBool32 blendEnable; int srcColorBlendFactor, dstColorBlendFactor, colorBlendOp, srcAlphaBlendFactor, dstAlphaBlendFactor, alphaBlendOp; VkFlags colorWriteMask; };
struct VkPipelineColorBlendStateCreateInfo { int sType; const void* pNext; VkFlags flags; VkBool32 logicOpEnable; int logicOp; uint32_t attachmentCount; const VkPipelineColorBlendAttachmentState* pAttachments; float blendConstants[4]; };
struct VkPipelineDynamicStateCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t dynamicStateCount; const int* pDynamicStates; };
struct VkGraphicsPipelineCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t stageCount; const VkPipelineShaderStageCreateInfo* pStages; const VkPipelineVertexInputStateCreateInfo* pVertexInputState; const VkPipelineInputAssemblyStateCreateInfo* pInputAssemblyState; const void* pTessellationState; const VkPipelineViewportStateCreateInfo* pViewportState; const VkPipelineRasterizationStateCreateInfo* pRasterizationState; const VkPipelineMultisampleStateCreateInfo* pMultisampleState; const VkPipelineDepthStencilStateCreateInfo* pDepthStencilState; const VkPipelineColorBlendStateCreateInfo* pColorBlendState; const VkPipelineDynamicStateCreateInfo* pDynamicState; VkPipelineLayout layout; VkRenderPass renderPass; uint32_t subpass; VkPipeline basePipelineHandle; int32_t basePipelineIndex; };
struct VkSamplerCreateInfo { int sType; const void* pNext; VkFlags flags; int magFilter, minFilter, mipmapMode, addressModeU, addressModeV, addressModeW; float mipLodBias; VkBool32 anisotropyEnable; float maxAnisotropy; VkBool32 compareEnable; int compareOp; float minLod, maxLod; int borderColor; VkBool32 unnormalizedCoordinates; };
struct VkCommandPoolCreateInfo { int sType; const void* pNext; VkFlags flags; uint32_t queueFamilyIndex; };
struct VkCommandBufferAllocateInfo { int sType; const void* pNext; VkCommandPool commandPool; int level; uint32_t commandBufferCount; };
struct VkCommandBufferBeginInfo { int sType; const void* pNext; VkFlags flags; const void* pInheritanceInfo; };
union VkClearColorValue { float float32[4]; int32_t int32[4]; uint32_t uint32[4]; };
struct VkClearDepthStencilValue { float depth; uint32_t stencil; };
union VkClearValue { VkClearColorValue color; VkClearDepthStencilValue depthStencil; };
struct VkRenderPassBeginInfo { int sType; const void* pNext; VkRenderPass renderPass; VkFramebuffer framebuffer; VkRect2D renderArea; uint32_t clearValueCount; const VkClearValue* pClearValues; };
struct VkSemaphoreCreateInfo { int sType; const void* pNext; VkFlags flags; };
struct VkFenceCreateInfo { int sType; const void* pNext; VkFlags flags; };
struct VkSubmitInfo { int sType; const void* pNext; uint32_t waitSemaphoreCount; const VkSemaphore* pWaitSemaphores; const VkFlags* pWaitDstStageMask; uint32_t commandBufferCount; const VkCommandBuffer* pCommandBuffers; uint32_t signalSemaphoreCount; const VkSemaphore* pSignalSemaphores; };
struct VkPresentInfoKHR { int sType; const void* pNext; uint32_t waitSemaphoreCount; const VkSemaphore* pWaitSemaphores; uint32_t swapchainCount; const VkSwapchainKHR* pSwapchains; const uint32_t* pImageIndices; VkResult* pResults; };
struct VkImageSubresourceLayers { VkFlags aspectMask; uint32_t mipLevel, baseArrayLayer, layerCount; };
struct VkBufferImageCopy { VkDeviceSize bufferOffset; uint32_t bufferRowLength, bufferImageHeight; VkImageSubresourceLayers imageSubresource; VkOffset3D imageOffset; VkExtent3D imageExtent; };
struct VkImageMemoryBarrier { int sType; const void* pNext; VkFlags srcAccessMask, dstAccessMask; int oldLayout, newLayout; uint32_t srcQueueFamilyIndex, dstQueueFamilyIndex; VkImage image; VkImageSubresourceRange subresourceRange; };
