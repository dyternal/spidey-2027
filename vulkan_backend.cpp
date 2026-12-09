#define DIRECTDRAW_VERSION 0x0700
#include "vulkan_backend.h"
#include "DXsound.h"
#include "spv_shaders.h"
#include <ddraw.h>
#include "SpideyUI.h"
#include <cstring>
#include <cstdio>

constexpr VkResult VK_NOT_READY = (VkResult)1;
constexpr VkResult VK_TIMEOUT   = (VkResult)2;

extern void InstallSpideyWndProc(HWND hWnd);
static void PatchDirectInputCoopLevel();

// Vulkan function pointers (loaded dynamically from vulkan-1.dll)
#define VK_FN(name) static PFN_##name pfn_##name = nullptr

typedef void* (__stdcall *PFN_vkGetInstanceProcAddr)(VkInstance, const char*);
typedef void* (__stdcall *PFN_vkGetDeviceProcAddr)(VkDevice, const char*);
typedef VkResult (__stdcall *PFN_vkCreateInstance)(const VkInstanceCreateInfo*, const void*, VkInstance*);
typedef void (__stdcall *PFN_vkDestroyInstance)(VkInstance, const void*);
typedef VkResult (__stdcall *PFN_vkEnumeratePhysicalDevices)(VkInstance, uint32_t*, VkPhysicalDevice*);
typedef void (__stdcall *PFN_vkGetPhysicalDeviceQueueFamilyProperties)(VkPhysicalDevice, uint32_t*, VkQueueFamilyProperties*);
typedef void (__stdcall *PFN_vkGetPhysicalDeviceMemoryProperties)(VkPhysicalDevice, VkPhysicalDeviceMemoryProperties*);
typedef void (__stdcall *PFN_vkGetPhysicalDeviceFormatProperties)(VkPhysicalDevice, int, VkFormatProperties*);
typedef VkResult (__stdcall *PFN_vkCreateDevice)(VkPhysicalDevice, const VkDeviceCreateInfo*, const void*, VkDevice*);
typedef void (__stdcall *PFN_vkDestroyDevice)(VkDevice, const void*);
typedef void (__stdcall *PFN_vkGetDeviceQueue)(VkDevice, uint32_t, uint32_t, VkQueue*);
typedef VkResult (__stdcall *PFN_vkDeviceWaitIdle)(VkDevice);
typedef VkResult (__stdcall *PFN_vkCreateWin32SurfaceKHR)(VkInstance, const VkWin32SurfaceCreateInfoKHR*, const void*, VkSurfaceKHR*);
typedef void (__stdcall *PFN_vkDestroySurfaceKHR)(VkInstance, VkSurfaceKHR, const void*);
typedef VkResult (__stdcall *PFN_vkGetPhysicalDeviceSurfaceSupportKHR)(VkPhysicalDevice, uint32_t, VkSurfaceKHR, VkBool32*);
typedef VkResult (__stdcall *PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR)(VkPhysicalDevice, VkSurfaceKHR, VkSurfaceCapabilitiesKHR*);
typedef VkResult (__stdcall *PFN_vkGetPhysicalDeviceSurfaceFormatsKHR)(VkPhysicalDevice, VkSurfaceKHR, uint32_t*, VkSurfaceFormatKHR*);
typedef VkResult (__stdcall *PFN_vkGetPhysicalDeviceSurfacePresentModesKHR)(VkPhysicalDevice, VkSurfaceKHR, uint32_t*, int*);
typedef VkResult (__stdcall *PFN_vkCreateSwapchainKHR)(VkDevice, const VkSwapchainCreateInfoKHR*, const void*, VkSwapchainKHR*);
typedef void (__stdcall *PFN_vkDestroySwapchainKHR)(VkDevice, VkSwapchainKHR, const void*);
typedef VkResult (__stdcall *PFN_vkGetSwapchainImagesKHR)(VkDevice, VkSwapchainKHR, uint32_t*, VkImage*);
typedef VkResult (__stdcall *PFN_vkAcquireNextImageKHR)(VkDevice, VkSwapchainKHR, uint64_t, VkSemaphore, VkFence, uint32_t*);
typedef VkResult (__stdcall *PFN_vkQueuePresentKHR)(VkQueue, const VkPresentInfoKHR*);
typedef VkResult (__stdcall *PFN_vkCreateImage)(VkDevice, const VkImageCreateInfo*, const void*, VkImage*);
typedef void (__stdcall *PFN_vkDestroyImage)(VkDevice, VkImage, const void*);
typedef void (__stdcall *PFN_vkGetImageMemoryRequirements)(VkDevice, VkImage, VkMemoryRequirements*);
typedef VkResult (__stdcall *PFN_vkBindImageMemory)(VkDevice, VkImage, VkDeviceMemory, VkDeviceSize);
typedef VkResult (__stdcall *PFN_vkCreateImageView)(VkDevice, const VkImageViewCreateInfo*, const void*, VkImageView*);
typedef void (__stdcall *PFN_vkDestroyImageView)(VkDevice, VkImageView, const void*);
typedef VkResult (__stdcall *PFN_vkCreateBuffer)(VkDevice, const VkBufferCreateInfo*, const void*, VkBuffer*);
typedef void (__stdcall *PFN_vkDestroyBuffer)(VkDevice, VkBuffer, const void*);
typedef void (__stdcall *PFN_vkGetBufferMemoryRequirements)(VkDevice, VkBuffer, VkMemoryRequirements*);
typedef VkResult (__stdcall *PFN_vkBindBufferMemory)(VkDevice, VkBuffer, VkDeviceMemory, VkDeviceSize);
typedef VkResult (__stdcall *PFN_vkAllocateMemory)(VkDevice, const VkMemoryAllocateInfo*, const void*, VkDeviceMemory*);
typedef void (__stdcall *PFN_vkFreeMemory)(VkDevice, VkDeviceMemory, const void*);
typedef VkResult (__stdcall *PFN_vkMapMemory)(VkDevice, VkDeviceMemory, VkDeviceSize, VkDeviceSize, VkFlags, void**);
typedef void (__stdcall *PFN_vkUnmapMemory)(VkDevice, VkDeviceMemory);
typedef VkResult (__stdcall *PFN_vkCreateRenderPass)(VkDevice, const VkRenderPassCreateInfo*, const void*, VkRenderPass*);
typedef void (__stdcall *PFN_vkDestroyRenderPass)(VkDevice, VkRenderPass, const void*);
typedef VkResult (__stdcall *PFN_vkCreateFramebuffer)(VkDevice, const VkFramebufferCreateInfo*, const void*, VkFramebuffer*);
typedef void (__stdcall *PFN_vkDestroyFramebuffer)(VkDevice, VkFramebuffer, const void*);
typedef VkResult (__stdcall *PFN_vkCreateShaderModule)(VkDevice, const VkShaderModuleCreateInfo*, const void*, VkShaderModule*);
typedef void (__stdcall *PFN_vkDestroyShaderModule)(VkDevice, VkShaderModule, const void*);
typedef VkResult (__stdcall *PFN_vkCreateDescriptorSetLayout)(VkDevice, const VkDescriptorSetLayoutCreateInfo*, const void*, VkDescriptorSetLayout*);
typedef void (__stdcall *PFN_vkDestroyDescriptorSetLayout)(VkDevice, VkDescriptorSetLayout, const void*);
typedef VkResult (__stdcall *PFN_vkCreateDescriptorPool)(VkDevice, const VkDescriptorPoolCreateInfo*, const void*, VkDescriptorPool*);
typedef void (__stdcall *PFN_vkDestroyDescriptorPool)(VkDevice, VkDescriptorPool, const void*);
typedef VkResult (__stdcall *PFN_vkAllocateDescriptorSets)(VkDevice, const VkDescriptorSetAllocateInfo*, VkDescriptorSet*);
typedef void (__stdcall *PFN_vkUpdateDescriptorSets)(VkDevice, uint32_t, const VkWriteDescriptorSet*, uint32_t, const void*);
typedef VkResult (__stdcall *PFN_vkCreatePipelineLayout)(VkDevice, const VkPipelineLayoutCreateInfo*, const void*, VkPipelineLayout*);
typedef void (__stdcall *PFN_vkDestroyPipelineLayout)(VkDevice, VkPipelineLayout, const void*);
typedef VkResult (__stdcall *PFN_vkCreateGraphicsPipelines)(VkDevice, uint64_t, uint32_t, const VkGraphicsPipelineCreateInfo*, const void*, VkPipeline*);
typedef void (__stdcall *PFN_vkDestroyPipeline)(VkDevice, VkPipeline, const void*);
typedef VkResult (__stdcall *PFN_vkCreateSampler)(VkDevice, const VkSamplerCreateInfo*, const void*, VkSampler*);
typedef void (__stdcall *PFN_vkDestroySampler)(VkDevice, VkSampler, const void*);
typedef VkResult (__stdcall *PFN_vkCreateCommandPool)(VkDevice, const VkCommandPoolCreateInfo*, const void*, VkCommandPool*);
typedef void (__stdcall *PFN_vkDestroyCommandPool)(VkDevice, VkCommandPool, const void*);
typedef VkResult (__stdcall *PFN_vkAllocateCommandBuffers)(VkDevice, const VkCommandBufferAllocateInfo*, VkCommandBuffer*);
typedef void (__stdcall *PFN_vkFreeCommandBuffers)(VkDevice, VkCommandPool, uint32_t, const VkCommandBuffer*);
typedef VkResult (__stdcall *PFN_vkResetCommandBuffer)(VkCommandBuffer, VkFlags);
typedef VkResult (__stdcall *PFN_vkBeginCommandBuffer)(VkCommandBuffer, const VkCommandBufferBeginInfo*);
typedef VkResult (__stdcall *PFN_vkEndCommandBuffer)(VkCommandBuffer);
typedef void (__stdcall *PFN_vkCmdBeginRenderPass)(VkCommandBuffer, const VkRenderPassBeginInfo*, int);
typedef void (__stdcall *PFN_vkCmdEndRenderPass)(VkCommandBuffer);
typedef void (__stdcall *PFN_vkCmdBindPipeline)(VkCommandBuffer, int, VkPipeline);
typedef void (__stdcall *PFN_vkCmdSetViewport)(VkCommandBuffer, uint32_t, uint32_t, const VkViewport*);
typedef void (__stdcall *PFN_vkCmdSetScissor)(VkCommandBuffer, uint32_t, uint32_t, const VkRect2D*);
typedef void (__stdcall *PFN_vkCmdBindVertexBuffers)(VkCommandBuffer, uint32_t, uint32_t, const VkBuffer*, const VkDeviceSize*);
typedef void (__stdcall *PFN_vkCmdBindDescriptorSets)(VkCommandBuffer, int, VkPipelineLayout, uint32_t, uint32_t, const VkDescriptorSet*, uint32_t, const uint32_t*);
typedef void (__stdcall *PFN_vkCmdPushConstants)(VkCommandBuffer, VkPipelineLayout, VkFlags, uint32_t, uint32_t, const void*);
typedef void (__stdcall *PFN_vkCmdDraw)(VkCommandBuffer, uint32_t, uint32_t, uint32_t, uint32_t);
typedef void (__stdcall *PFN_vkCmdPipelineBarrier)(VkCommandBuffer, VkFlags, VkFlags, VkFlags, uint32_t, const void*, uint32_t, const void*, uint32_t, const VkImageMemoryBarrier*);
typedef void (__stdcall *PFN_vkCmdCopyBufferToImage)(VkCommandBuffer, VkBuffer, VkImage, int, uint32_t, const VkBufferImageCopy*);
typedef VkResult (__stdcall *PFN_vkCreateSemaphore)(VkDevice, const VkSemaphoreCreateInfo*, const void*, VkSemaphore*);
typedef void (__stdcall *PFN_vkDestroySemaphore)(VkDevice, VkSemaphore, const void*);
typedef VkResult (__stdcall *PFN_vkCreateFence)(VkDevice, const VkFenceCreateInfo*, const void*, VkFence*);
typedef void (__stdcall *PFN_vkDestroyFence)(VkDevice, VkFence, const void*);
typedef VkResult (__stdcall *PFN_vkWaitForFences)(VkDevice, uint32_t, const VkFence*, VkBool32, uint64_t);
typedef VkResult (__stdcall *PFN_vkResetFences)(VkDevice, uint32_t, const VkFence*);
typedef VkResult (__stdcall *PFN_vkQueueSubmit)(VkQueue, uint32_t, const VkSubmitInfo*, VkFence);
typedef VkResult (__stdcall *PFN_vkQueueWaitIdle)(VkQueue);

VK_FN(vkGetInstanceProcAddr);
VK_FN(vkGetDeviceProcAddr);
VK_FN(vkCreateInstance);
VK_FN(vkDestroyInstance);
VK_FN(vkEnumeratePhysicalDevices);
VK_FN(vkGetPhysicalDeviceQueueFamilyProperties);
VK_FN(vkGetPhysicalDeviceMemoryProperties);
VK_FN(vkGetPhysicalDeviceFormatProperties);
VK_FN(vkCreateDevice);
VK_FN(vkDestroyDevice);
VK_FN(vkGetDeviceQueue);
VK_FN(vkDeviceWaitIdle);
VK_FN(vkCreateWin32SurfaceKHR);
VK_FN(vkDestroySurfaceKHR);
VK_FN(vkGetPhysicalDeviceSurfaceSupportKHR);
VK_FN(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
VK_FN(vkGetPhysicalDeviceSurfaceFormatsKHR);
VK_FN(vkGetPhysicalDeviceSurfacePresentModesKHR);
VK_FN(vkCreateSwapchainKHR);
VK_FN(vkDestroySwapchainKHR);
VK_FN(vkGetSwapchainImagesKHR);
VK_FN(vkAcquireNextImageKHR);
VK_FN(vkQueuePresentKHR);
VK_FN(vkCreateImage);
VK_FN(vkDestroyImage);
VK_FN(vkGetImageMemoryRequirements);
VK_FN(vkBindImageMemory);
VK_FN(vkCreateImageView);
VK_FN(vkDestroyImageView);
VK_FN(vkCreateBuffer);
VK_FN(vkDestroyBuffer);
VK_FN(vkGetBufferMemoryRequirements);
VK_FN(vkBindBufferMemory);
VK_FN(vkAllocateMemory);
VK_FN(vkFreeMemory);
VK_FN(vkMapMemory);
VK_FN(vkUnmapMemory);
VK_FN(vkCreateRenderPass);
VK_FN(vkDestroyRenderPass);
VK_FN(vkCreateFramebuffer);
VK_FN(vkDestroyFramebuffer);
VK_FN(vkCreateShaderModule);
VK_FN(vkDestroyShaderModule);
VK_FN(vkCreateDescriptorSetLayout);
VK_FN(vkDestroyDescriptorSetLayout);
VK_FN(vkCreateDescriptorPool);
VK_FN(vkDestroyDescriptorPool);
VK_FN(vkAllocateDescriptorSets);
VK_FN(vkUpdateDescriptorSets);
VK_FN(vkCreatePipelineLayout);
VK_FN(vkDestroyPipelineLayout);
VK_FN(vkCreateGraphicsPipelines);
VK_FN(vkDestroyPipeline);
VK_FN(vkCreateSampler);
VK_FN(vkDestroySampler);
VK_FN(vkCreateCommandPool);
VK_FN(vkDestroyCommandPool);
VK_FN(vkAllocateCommandBuffers);
VK_FN(vkFreeCommandBuffers);
VK_FN(vkResetCommandBuffer);
VK_FN(vkBeginCommandBuffer);
VK_FN(vkEndCommandBuffer);
VK_FN(vkCmdBeginRenderPass);
VK_FN(vkCmdEndRenderPass);
VK_FN(vkCmdBindPipeline);
VK_FN(vkCmdSetViewport);
VK_FN(vkCmdSetScissor);
VK_FN(vkCmdBindVertexBuffers);
VK_FN(vkCmdBindDescriptorSets);
VK_FN(vkCmdPushConstants);
VK_FN(vkCmdDraw);
VK_FN(vkCmdPipelineBarrier);
VK_FN(vkCmdCopyBufferToImage);
VK_FN(vkCreateSemaphore);
VK_FN(vkDestroySemaphore);
VK_FN(vkCreateFence);
VK_FN(vkDestroyFence);
VK_FN(vkWaitForFences);
VK_FN(vkResetFences);
VK_FN(vkQueueSubmit);
VK_FN(vkQueueWaitIdle);

struct PushConsts
{
	f32 invScreen[2];
	f32 alphaTest;
	f32 pad;
};

static VulkanBackend g_vulkanBackend;

IRenderBackend* GetRenderBackend()
{
	return &g_vulkanBackend;
}

// 8x8 bitmap font for: space, '-', '0'-'9', 'A'-'Z'
static const u8* GetGlyph8x8(char c)
{
	static const u8 kSpace[8] = {0,0,0,0,0,0,0,0};
	static const u8 kDash[8]  = {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00};
	static const u8 kDigits[10][8] = {
		{0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00}, // 0
		{0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00}, // 1
		{0x3C,0x66,0x06,0x1C,0x30,0x60,0x7E,0x00}, // 2
		{0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00}, // 3
		{0x0C,0x1C,0x3C,0x6C,0x7E,0x0C,0x0C,0x00}, // 4
		{0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00}, // 5
		{0x3C,0x60,0x60,0x7C,0x66,0x66,0x3C,0x00}, // 6
		{0x7E,0x66,0x06,0x0C,0x18,0x18,0x18,0x00}, // 7
		{0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00}, // 8
		{0x3C,0x66,0x66,0x3E,0x06,0x06,0x3C,0x00}, // 9
	};
	static const u8 kLetters[26][8] = {
		{0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00}, // A
		{0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00}, // B
		{0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00}, // C
		{0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00}, // D
		{0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00}, // E
		{0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00}, // F
		{0x3C,0x66,0x60,0x6E,0x66,0x66,0x3E,0x00}, // G
		{0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00}, // H
		{0x3C,0x18,0x18,0x18,0x18,0x18,0x3C,0x00}, // I
		{0x1E,0x0C,0x0C,0x0C,0x6C,0x6C,0x38,0x00}, // J
		{0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00}, // K
		{0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00}, // L
		{0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00}, // M
		{0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00}, // N
		{0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // O
		{0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00}, // P
		{0x3C,0x66,0x66,0x66,0x6A,0x6C,0x36,0x00}, // Q
		{0x7C,0x66,0x66,0x7C,0x6C,0x66,0x66,0x00}, // R
		{0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00}, // S
		{0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00}, // T
		{0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00}, // U
		{0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00}, // V
		{0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00}, // W
		{0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00}, // X
		{0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00}, // Y
		{0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00}, // Z
	};
	if (c >= '0' && c <= '9') return kDigits[c - '0'];
	if (c >= 'A' && c <= 'Z') return kLetters[c - 'A'];
	if (c >= 'a' && c <= 'z') return kLetters[c - 'a'];
	if (c == '-') return kDash;
	return kSpace;
}

VulkanBackend::VulkanBackend()
	: m_hwnd(0), m_width(640), m_height(480), m_initialized(false), m_sceneRenderedThisFrame(false)
	, m_clearColor(0xFF000000), m_clearDepth(1.0f), m_clearZ(true), m_depthCompare(4), m_depthWrite(true)
	, m_vkModule(0), m_instance(0), m_physDevice(0), m_device(0), m_queue(0), m_queueFamily(0), m_surface(0)
	, m_swapchain(0), m_swapFormat(VK_FORMAT_B8G8R8A8_UNORM), m_depthFormat(VK_FORMAT_D32_SFLOAT)
	, m_depthImage(0), m_depthMem(0), m_depthView(0), m_renderPass(0), m_vsModule(0), m_fsModule(0)
	, m_descLayout(0), m_descPool(0), m_pipeLayout(0), m_cmdPool(0), m_frameIndex(0)
	, m_stagingBuf(0), m_stagingMem(0), m_stagingSize(0)
{
	m_swapExtent = {640, 480};
	memset(m_samplers, 0, sizeof(m_samplers));
	memset(m_cmdBufs, 0, sizeof(m_cmdBufs));
	memset(m_imgAvail, 0, sizeof(m_imgAvail));
	memset(m_renderDone, 0, sizeof(m_renderDone));
	memset(m_inFlight, 0, sizeof(m_inFlight));
	memset(m_vb, 0, sizeof(m_vb));
	memset(m_vbMem, 0, sizeof(m_vbMem));
	memset(m_vbMapped, 0, sizeof(m_vbMapped));
	memset(&m_whiteTex, 0, sizeof(m_whiteTex));
	memset(&m_fontTex, 0, sizeof(m_fontTex));
	memset(&m_movieTex, 0, sizeof(m_movieTex));
}

VulkanBackend::~VulkanBackend()
{
	Shutdown();
}

bool VulkanBackend::LoadVulkan()
{
	if (m_vkModule) return true;
	m_vkModule = LoadLibraryA("vulkan-1.dll");
	if (!m_vkModule) return false;
	pfn_vkGetInstanceProcAddr = (PFN_vkGetInstanceProcAddr)GetProcAddress(m_vkModule, "vkGetInstanceProcAddr");
	if (!pfn_vkGetInstanceProcAddr) return false;
	pfn_vkCreateInstance = (PFN_vkCreateInstance)pfn_vkGetInstanceProcAddr(0, "vkCreateInstance");
	return pfn_vkCreateInstance != nullptr;
}

#define LOAD_INST(fn) pfn_##fn = (PFN_##fn)pfn_vkGetInstanceProcAddr(m_instance, #fn)
#define LOAD_DEV(fn)  pfn_##fn = (PFN_##fn)pfn_vkGetDeviceProcAddr(m_device, #fn)

static void VkLog(const char* msg, int code = 0)
{
	char path[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, path);
	if (n > 0 && n < MAX_PATH - 20) strcat(path, "spidey_vk.log");
	else strcpy(path, "spidey_vk.log");
	FILE* f = fopen(path, "a");
	if (f) { fprintf(f, "%s (code=%d)\n", msg, code); fclose(f); }
}

extern volatile u32 g_dbgDrawPolyCalls;
extern volatile u32 g_dbgBadSlot;
extern volatile i32 g_dbgLastBadSlot;
static volatile u32 g_dbgSeenPolys = 0, g_dbgBadVcount = 0, g_dbgLastBadV = 0;
static volatile DWORD g_gameTid = 0;
static volatile DWORD g_lastFrameTick = 0;
static volatile u32 g_frameSeq = 0;
static volatile u32 g_lastV = 0, g_lastB = 0, g_lastClr = 0;
static volatile int g_lastZEn = 0, g_lastHud = 0;
static volatile f32 g_lastMinZ = 0, g_lastMaxZ = 0, g_lastMinR = 0, g_lastMaxR = 0;
static volatile const char* g_lastStage = "init";
static HANDLE g_watchdogThread = 0;

static DWORD WINAPI HangWatchdogProc(LPVOID)
{
	int aliveLogs = 0;
	for (;;)
	{
		Sleep(300);
		DWORD tid = g_gameTid;
		DWORD last = g_lastFrameTick;
		if (!tid || !last) continue;
		DWORD elapsed = GetTickCount() - last;
		if (elapsed > 500 || aliveLogs < 15)
		{
			aliveLogs++;
			HANDLE hTh = OpenThread(THREAD_GET_CONTEXT | THREAD_SUSPEND_RESUME | THREAD_QUERY_INFORMATION, FALSE, tid);
			if (hTh)
			{
				SuspendThread(hTh);
				CONTEXT ctx = {};
				ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
				if (GetThreadContext(hTh, &ctx))
				{
					u32* sp = (u32*)ctx.Esp;
					u32 s0 = sp[0], s1 = sp[1], s2 = sp[2], s3 = sp[3];
					char msg[320];
					sprintf(msg, "%s(%s) f=%u el=%u dp=%u badS=%u(%d) seen=%u badV=%u(%u) v=%u b=%u clr=%08X EIP=%08X",
						(elapsed > 500) ? "HANG" : "TICK",
						(const char*)g_lastStage, (u32)g_frameSeq, (u32)elapsed,
						(u32)g_dbgDrawPolyCalls, (u32)g_dbgBadSlot, (i32)g_dbgLastBadSlot,
						(u32)g_dbgSeenPolys, (u32)g_dbgBadVcount, (u32)g_dbgLastBadV,
						(u32)g_lastV, (u32)g_lastB, (u32)g_lastClr, ctx.Eip);
					VkLog(msg, 0);
				}
				ResumeThread(hTh);
				CloseHandle(hTh);
			}
		}
	}
	return 0;
}

bool VulkanBackend::Init(HWND hwnd, u32 width, u32 height)
{
	g_gameTid = GetCurrentThreadId();
	g_lastFrameTick = GetTickCount();
	if (!g_watchdogThread)
		g_watchdogThread = CreateThread(0, 0, HangWatchdogProc, 0, 0, 0);
	if (m_initialized)
	{
		Resize(width, height);
		return true;
	}
	if (!LoadVulkan()) { VkLog("LoadVulkan failed"); return false; }

	m_hwnd = hwnd;
	m_width = width ? width : 640;
	m_height = height ? height : 480;

	const char* instExts[] = { "VK_KHR_surface", "VK_KHR_win32_surface" };
	VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO, 0, "Spidey2027", 1, "SpideyVk", 1, (1 << 22) };
	VkInstanceCreateInfo ici = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, 0, 0, &app, 0, 0, 2, instExts };
	VkResult r = pfn_vkCreateInstance(&ici, 0, &m_instance);
	if (r != VK_SUCCESS) { VkLog("vkCreateInstance failed", r); return false; }

	LOAD_INST(vkDestroyInstance);
	LOAD_INST(vkEnumeratePhysicalDevices);
	LOAD_INST(vkGetPhysicalDeviceQueueFamilyProperties);
	LOAD_INST(vkGetPhysicalDeviceMemoryProperties);
	LOAD_INST(vkGetPhysicalDeviceFormatProperties);
	LOAD_INST(vkCreateDevice);
	LOAD_INST(vkGetDeviceProcAddr);
	LOAD_INST(vkCreateWin32SurfaceKHR);
	LOAD_INST(vkDestroySurfaceKHR);
	LOAD_INST(vkGetPhysicalDeviceSurfaceSupportKHR);
	LOAD_INST(vkGetPhysicalDeviceSurfaceCapabilitiesKHR);
	LOAD_INST(vkGetPhysicalDeviceSurfaceFormatsKHR);
	LOAD_INST(vkGetPhysicalDeviceSurfacePresentModesKHR);

	VkWin32SurfaceCreateInfoKHR sci = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR, 0, 0, GetModuleHandleA(0), hwnd };
	r = pfn_vkCreateWin32SurfaceKHR(m_instance, &sci, 0, &m_surface);
	if (r != VK_SUCCESS) { VkLog("vkCreateWin32SurfaceKHR failed", r); return false; }

	uint32_t gpuCount = 0;
	pfn_vkEnumeratePhysicalDevices(m_instance, &gpuCount, 0);
	if (gpuCount == 0) return false;
	std::vector<VkPhysicalDevice> gpus(gpuCount);
	pfn_vkEnumeratePhysicalDevices(m_instance, &gpuCount, gpus.data());

	for (uint32_t g = 0; g < gpuCount; g++)
	{
		uint32_t qCount = 0;
		pfn_vkGetPhysicalDeviceQueueFamilyProperties(gpus[g], &qCount, 0);
		std::vector<VkQueueFamilyProperties> qprops(qCount);
		pfn_vkGetPhysicalDeviceQueueFamilyProperties(gpus[g], &qCount, qprops.data());
		for (uint32_t q = 0; q < qCount; q++)
		{
			VkBool32 present = VK_FALSE;
			pfn_vkGetPhysicalDeviceSurfaceSupportKHR(gpus[g], q, m_surface, &present);
			if ((qprops[q].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present)
			{
				m_physDevice = gpus[g];
				m_queueFamily = q;
				break;
			}
		}
		if (m_physDevice) break;
	}
	if (!m_physDevice) return false;

	float prio = 1.0f;
	VkDeviceQueueCreateInfo dqci = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, 0, 0, m_queueFamily, 1, &prio };
	const char* devExts[] = { "VK_KHR_swapchain" };
	VkDeviceCreateInfo dci = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, 0, 0, 1, &dqci, 0, 0, 1, devExts, 0 };
	if (pfn_vkCreateDevice(m_physDevice, &dci, 0, &m_device) != VK_SUCCESS) return false;

	LOAD_DEV(vkDestroyDevice);
	LOAD_DEV(vkGetDeviceQueue);
	LOAD_DEV(vkDeviceWaitIdle);
	LOAD_DEV(vkCreateSwapchainKHR);
	LOAD_DEV(vkDestroySwapchainKHR);
	LOAD_DEV(vkGetSwapchainImagesKHR);
	LOAD_DEV(vkAcquireNextImageKHR);
	LOAD_DEV(vkQueuePresentKHR);
	LOAD_DEV(vkCreateImage);
	LOAD_DEV(vkDestroyImage);
	LOAD_DEV(vkGetImageMemoryRequirements);
	LOAD_DEV(vkBindImageMemory);
	LOAD_DEV(vkCreateImageView);
	LOAD_DEV(vkDestroyImageView);
	LOAD_DEV(vkCreateBuffer);
	LOAD_DEV(vkDestroyBuffer);
	LOAD_DEV(vkGetBufferMemoryRequirements);
	LOAD_DEV(vkBindBufferMemory);
	LOAD_DEV(vkAllocateMemory);
	LOAD_DEV(vkFreeMemory);
	LOAD_DEV(vkMapMemory);
	LOAD_DEV(vkUnmapMemory);
	LOAD_DEV(vkCreateRenderPass);
	LOAD_DEV(vkDestroyRenderPass);
	LOAD_DEV(vkCreateFramebuffer);
	LOAD_DEV(vkDestroyFramebuffer);
	LOAD_DEV(vkCreateShaderModule);
	LOAD_DEV(vkDestroyShaderModule);
	LOAD_DEV(vkCreateDescriptorSetLayout);
	LOAD_DEV(vkDestroyDescriptorSetLayout);
	LOAD_DEV(vkCreateDescriptorPool);
	LOAD_DEV(vkDestroyDescriptorPool);
	LOAD_DEV(vkAllocateDescriptorSets);
	LOAD_DEV(vkUpdateDescriptorSets);
	LOAD_DEV(vkCreatePipelineLayout);
	LOAD_DEV(vkDestroyPipelineLayout);
	LOAD_DEV(vkCreateGraphicsPipelines);
	LOAD_DEV(vkDestroyPipeline);
	LOAD_DEV(vkCreateSampler);
	LOAD_DEV(vkDestroySampler);
	LOAD_DEV(vkCreateCommandPool);
	LOAD_DEV(vkDestroyCommandPool);
	LOAD_DEV(vkAllocateCommandBuffers);
	LOAD_DEV(vkFreeCommandBuffers);
	LOAD_DEV(vkResetCommandBuffer);
	LOAD_DEV(vkBeginCommandBuffer);
	LOAD_DEV(vkEndCommandBuffer);
	LOAD_DEV(vkCmdBeginRenderPass);
	LOAD_DEV(vkCmdEndRenderPass);
	LOAD_DEV(vkCmdBindPipeline);
	LOAD_DEV(vkCmdSetViewport);
	LOAD_DEV(vkCmdSetScissor);
	LOAD_DEV(vkCmdBindVertexBuffers);
	LOAD_DEV(vkCmdBindDescriptorSets);
	LOAD_DEV(vkCmdPushConstants);
	LOAD_DEV(vkCmdDraw);
	LOAD_DEV(vkCmdPipelineBarrier);
	LOAD_DEV(vkCmdCopyBufferToImage);
	LOAD_DEV(vkCreateSemaphore);
	LOAD_DEV(vkDestroySemaphore);
	LOAD_DEV(vkCreateFence);
	LOAD_DEV(vkDestroyFence);
	LOAD_DEV(vkWaitForFences);
	LOAD_DEV(vkResetFences);
	LOAD_DEV(vkQueueSubmit);
	LOAD_DEV(vkQueueWaitIdle);

	pfn_vkGetDeviceQueue(m_device, m_queueFamily, 0, &m_queue);

	VkFormatProperties fp = {};
	pfn_vkGetPhysicalDeviceFormatProperties(m_physDevice, VK_FORMAT_D32_SFLOAT, &fp);
	m_depthFormat = (fp.optimalTilingFeatures & 0x200) ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_D16_UNORM;

	if (!CreateRenderPass()) { VkLog("CreateRenderPass failed"); return false; }
	if (!CreateSwapchain(m_width, m_height)) { VkLog("CreateSwapchain failed"); return false; }
	if (!CreateDescriptorAndPipelineLayout()) { VkLog("CreateDescriptorAndPipelineLayout failed"); return false; }
	if (!CreateShaders()) { VkLog("CreateShaders failed"); return false; }
	if (!CreateSyncAndCommandBuffers()) { VkLog("CreateSyncAndCommandBuffers failed"); return false; }
	if (!CreateVertexBuffers()) { VkLog("CreateVertexBuffers failed"); return false; }
	CreateSamplers();
	if (!CreateBuiltinTextures()) { VkLog("CreateBuiltinTextures failed"); return false; }

	InstallSpideyWndProc(m_hwnd);
	PatchDirectInputCoopLevel();
	VkLog("VulkanBackend::Init OK");
	m_initialized = true;
	return true;
}

void VulkanBackend::Shutdown()
{
	if (!m_device) return;
	pfn_vkDeviceWaitIdle(m_device);

	ClearTextures();
	auto destroyTex = [&](VkTexEntry& t) {
		if (t.view) pfn_vkDestroyImageView(m_device, t.view, 0);
		if (t.image) pfn_vkDestroyImage(m_device, t.image, 0);
		if (t.memory) pfn_vkFreeMemory(m_device, t.memory, 0);
		memset(&t, 0, sizeof(t));
	};
	destroyTex(m_whiteTex);
	destroyTex(m_fontTex);
	destroyTex(m_uiFontNormal); 
	destroyTex(m_uiFontBig);
	destroyTex(m_movieTex);

	if (m_stagingBuf) { pfn_vkDestroyBuffer(m_device, m_stagingBuf, 0); m_stagingBuf = 0; }
	if (m_stagingMem) { pfn_vkFreeMemory(m_device, m_stagingMem, 0); m_stagingMem = 0; }

	for (u32 i = 0; i < MAX_FRAMES; i++)
	{
		if (m_vbMapped[i]) { pfn_vkUnmapMemory(m_device, m_vbMem[i]); m_vbMapped[i] = 0; }
		if (m_vb[i]) { pfn_vkDestroyBuffer(m_device, m_vb[i], 0); m_vb[i] = 0; }
		if (m_vbMem[i]) { pfn_vkFreeMemory(m_device, m_vbMem[i], 0); m_vbMem[i] = 0; }
		if (m_imgAvail[i]) { pfn_vkDestroySemaphore(m_device, m_imgAvail[i], 0); m_imgAvail[i] = 0; }
		if (m_renderDone[i]) { pfn_vkDestroySemaphore(m_device, m_renderDone[i], 0); m_renderDone[i] = 0; }
		if (m_inFlight[i]) { pfn_vkDestroyFence(m_device, m_inFlight[i], 0); m_inFlight[i] = 0; }
	}
	if (m_cmdPool) { pfn_vkDestroyCommandPool(m_device, m_cmdPool, 0); m_cmdPool = 0; }
	for (auto& kv : m_pipelines) pfn_vkDestroyPipeline(m_device, kv.second, 0);
	m_pipelines.clear();
	for (int i = 0; i < 8; i++) if (m_samplers[i]) { pfn_vkDestroySampler(m_device, m_samplers[i], 0); m_samplers[i] = 0; }
	if (m_pipeLayout) { pfn_vkDestroyPipelineLayout(m_device, m_pipeLayout, 0); m_pipeLayout = 0; }
	if (m_descPool) { pfn_vkDestroyDescriptorPool(m_device, m_descPool, 0); m_descPool = 0; }
	if (m_descLayout) { pfn_vkDestroyDescriptorSetLayout(m_device, m_descLayout, 0); m_descLayout = 0; }
	if (m_vsModule) { pfn_vkDestroyShaderModule(m_device, m_vsModule, 0); m_vsModule = 0; }
	if (m_fsModule) { pfn_vkDestroyShaderModule(m_device, m_fsModule, 0); m_fsModule = 0; }

	DestroySwapchain();
	if (m_renderPass) { pfn_vkDestroyRenderPass(m_device, m_renderPass, 0); m_renderPass = 0; }
	pfn_vkDestroyDevice(m_device, 0); m_device = 0;
	if (m_surface) { pfn_vkDestroySurfaceKHR(m_instance, m_surface, 0); m_surface = 0; }
	if (m_instance) { pfn_vkDestroyInstance(m_instance, 0); m_instance = 0; }
	m_initialized = false;
}

void VulkanBackend::RecreateSwapchain()
{
	if (!m_initialized || !m_device) return;
	RECT rc = {};
	GetClientRect(m_hwnd, &rc);
	u32 w = (u32)(rc.right - rc.left);
	u32 h = (u32)(rc.bottom - rc.top);
	if (w == 0 || h == 0 || IsIconic(m_hwnd)) return;

	VkSurfaceCapabilitiesKHR caps = {};
	if (pfn_vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physDevice, m_surface, &caps) != VK_SUCCESS)
		return;
	if (caps.currentExtent.width == 0 || caps.currentExtent.height == 0)
		return;

	VkLog("RecreateSwapchain", w * 10000 + h);
	m_width = w;
	m_height = h;
	pfn_vkDeviceWaitIdle(m_device);
	DestroySwapchain();
	CreateSwapchain(m_width, m_height);
}

void VulkanBackend::Resize(u32 width, u32 height)
{
	if (!m_initialized || width == 0 || height == 0) return;
	if (width == m_width && height == m_height && m_swapchain) return;
	m_width = width;
	m_height = height;
	pfn_vkDeviceWaitIdle(m_device);
	DestroySwapchain();
	CreateSwapchain(width, height);
}

u32 VulkanBackend::FindMemoryType(u32 typeFilter, VkFlags props)
{
	VkPhysicalDeviceMemoryProperties mp = {};
	pfn_vkGetPhysicalDeviceMemoryProperties(m_physDevice, &mp);
	for (uint32_t i = 0; i < mp.memoryTypeCount; i++)
		if ((typeFilter & (1u << i)) && (mp.memoryTypes[i].propertyFlags & props) == props)
			return i;
	return 0;
}

bool VulkanBackend::CreateBuffer(VkDeviceSize size, VkFlags usage, VkFlags props, VkBuffer& buf, VkDeviceMemory& mem)
{
	VkBufferCreateInfo bci = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, 0, 0, size, usage, 0, 0, 0 };
	if (pfn_vkCreateBuffer(m_device, &bci, 0, &buf) != VK_SUCCESS) return false;
	VkMemoryRequirements mr = {};
	pfn_vkGetBufferMemoryRequirements(m_device, buf, &mr);
	VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, FindMemoryType(mr.memoryTypeBits, props) };
	if (pfn_vkAllocateMemory(m_device, &mai, 0, &mem) != VK_SUCCESS) return false;
	pfn_vkBindBufferMemory(m_device, buf, mem, 0);
	return true;
}

bool VulkanBackend::CreateImage2D(u32 w, u32 h, int format, VkFlags usage, VkImage& img, VkDeviceMemory& mem)
{
	VkImageCreateInfo ici = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, 0, 0, 1 /* 2D */, format, {w, h, 1}, 1, 1, 1, 0, usage, 0, 0, 0, VK_IMAGE_LAYOUT_UNDEFINED };
	if (pfn_vkCreateImage(m_device, &ici, 0, &img) != VK_SUCCESS) return false;
	VkMemoryRequirements mr = {};
	pfn_vkGetImageMemoryRequirements(m_device, img, &mr);
	VkMemoryAllocateInfo mai = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, 0, mr.size, FindMemoryType(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT) };
	if (pfn_vkAllocateMemory(m_device, &mai, 0, &mem) != VK_SUCCESS) return false;
	pfn_vkBindImageMemory(m_device, img, mem, 0);
	return true;
}

VkImageView VulkanBackend::CreateImageView2D(VkImage img, int format, VkFlags aspect)
{
	VkImageViewCreateInfo ivci = {
		VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, 0, 0, img, 1 /* 2D */, format,
		{0,0,0,0}, {aspect, 0, 1, 0, 1}
	};
	VkImageView view = 0;
	pfn_vkCreateImageView(m_device, &ivci, 0, &view);
	return view;
}

bool VulkanBackend::CreateRenderPass()
{
	VkAttachmentDescription atts[2] = {};
	atts[0].format = VK_FORMAT_B8G8R8A8_UNORM;
	atts[0].samples = 1;
	atts[0].loadOp = 1; // CLEAR
	atts[0].storeOp = 0; // STORE
	atts[0].stencilLoadOp = 2; // DONT_CARE
	atts[0].stencilStoreOp = 1; // DONT_CARE
	atts[0].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	atts[0].finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

	atts[1].format = m_depthFormat;
	atts[1].samples = 1;
	atts[1].loadOp = 1; // CLEAR
	atts[1].storeOp = 1; // DONT_CARE
	atts[1].stencilLoadOp = 2;
	atts[1].stencilStoreOp = 1;
	atts[1].initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
	atts[1].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

	VkAttachmentReference colorRef = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
	VkAttachmentReference depthRef = { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
	VkSubpassDescription sub = { 0, 0, 0, 0, 1, &colorRef, 0, &depthRef, 0, 0 };
	VkSubpassDependency dep = { ~0U, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | 0x100, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | 0x100, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | 0x400, 0 };
	VkRenderPassCreateInfo rpci = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, 0, 0, 2, atts, 1, &sub, 1, &dep };
	return pfn_vkCreateRenderPass(m_device, &rpci, 0, &m_renderPass) == VK_SUCCESS;
}

void VulkanBackend::DestroySwapchain()
{
	for (auto fb : m_framebuffers) pfn_vkDestroyFramebuffer(m_device, fb, 0);
	m_framebuffers.clear();
	for (auto iv : m_swapViews) pfn_vkDestroyImageView(m_device, iv, 0);
	m_swapViews.clear();
	m_swapImages.clear();
	if (m_depthView) { pfn_vkDestroyImageView(m_device, m_depthView, 0); m_depthView = 0; }
	if (m_depthImage) { pfn_vkDestroyImage(m_device, m_depthImage, 0); m_depthImage = 0; }
	if (m_depthMem) { pfn_vkFreeMemory(m_device, m_depthMem, 0); m_depthMem = 0; }
	if (m_swapchain) { pfn_vkDestroySwapchainKHR(m_device, m_swapchain, 0); m_swapchain = 0; }
}

bool VulkanBackend::CreateSwapchain(u32 width, u32 height)
{
	VkSurfaceCapabilitiesKHR caps = {};
	pfn_vkGetPhysicalDeviceSurfaceCapabilitiesKHR(m_physDevice, m_surface, &caps);
	VkExtent2D ext = { width, height };
	if (caps.currentExtent.width != ~0U && caps.currentExtent.width > 0)
		ext = caps.currentExtent;
	m_swapExtent = ext;

	uint32_t imgCount = caps.minImageCount + 1;
	if (caps.maxImageCount > 0 && imgCount > caps.maxImageCount) imgCount = caps.maxImageCount;

	VkSwapchainCreateInfoKHR sci = {
		VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR, 0, 0, m_surface, imgCount,
		VK_FORMAT_B8G8R8A8_UNORM, 0, ext, 1, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
		0, 0, 0, caps.currentTransform, 1 /* OPAQUE */, VK_PRESENT_MODE_FIFO_KHR, VK_TRUE, 0
	};
	if (pfn_vkCreateSwapchainKHR(m_device, &sci, 0, &m_swapchain) != VK_SUCCESS) return false;

	uint32_t actualCount = 0;
	pfn_vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, 0);
	m_swapImages.resize(actualCount);
	pfn_vkGetSwapchainImagesKHR(m_device, m_swapchain, &actualCount, m_swapImages.data());

	if (!CreateImage2D(ext.width, ext.height, m_depthFormat, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, m_depthImage, m_depthMem))
		return false;
	m_depthView = CreateImageView2D(m_depthImage, m_depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);

	m_swapViews.resize(actualCount);
	m_framebuffers.resize(actualCount);
	for (uint32_t i = 0; i < actualCount; i++)
	{
		m_swapViews[i] = CreateImageView2D(m_swapImages[i], VK_FORMAT_B8G8R8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
		VkImageView atts[2] = { m_swapViews[i], m_depthView };
		VkFramebufferCreateInfo fbci = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO, 0, 0, m_renderPass, 2, atts, ext.width, ext.height, 1 };
		pfn_vkCreateFramebuffer(m_device, &fbci, 0, &m_framebuffers[i]);
	}
	return true;
}

bool VulkanBackend::CreateDescriptorAndPipelineLayout()
{
	VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
	VkDescriptorSetLayoutCreateInfo dlci = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO, 0, 0, 1, &b };
	if (pfn_vkCreateDescriptorSetLayout(m_device, &dlci, 0, &m_descLayout) != VK_SUCCESS) return false;

	VkDescriptorPoolSize ps = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 4096 };
	VkDescriptorPoolCreateInfo dpci = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, 0, 0, 4096, 1, &ps };
	if (pfn_vkCreateDescriptorPool(m_device, &dpci, 0, &m_descPool) != VK_SUCCESS) return false;

	VkPushConstantRange pcr = { VK_SHADER_STAGE_ALL_GRAPHICS, 0, sizeof(PushConsts) };
	VkPipelineLayoutCreateInfo plci = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO, 0, 0, 1, &m_descLayout, 1, &pcr };
	return pfn_vkCreatePipelineLayout(m_device, &plci, 0, &m_pipeLayout) == VK_SUCCESS;
}

bool VulkanBackend::CreateShaders()
{
	VkShaderModuleCreateInfo vci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, 0, 0, sizeof(kSpideyVertSpv), kSpideyVertSpv };
	if (pfn_vkCreateShaderModule(m_device, &vci, 0, &m_vsModule) != VK_SUCCESS) return false;
	VkShaderModuleCreateInfo fci = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, 0, 0, sizeof(kSpideyFragSpv), kSpideyFragSpv };
	return pfn_vkCreateShaderModule(m_device, &fci, 0, &m_fsModule) == VK_SUCCESS;
}

bool VulkanBackend::CreateSyncAndCommandBuffers()
{
	VkCommandPoolCreateInfo cpci = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO, 0, VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT, m_queueFamily };
	if (pfn_vkCreateCommandPool(m_device, &cpci, 0, &m_cmdPool) != VK_SUCCESS) return false;

	VkCommandBufferAllocateInfo cbai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, m_cmdPool, 0, MAX_FRAMES };
	if (pfn_vkAllocateCommandBuffers(m_device, &cbai, m_cmdBufs) != VK_SUCCESS) return false;

	VkSemaphoreCreateInfo sci = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, 0, 0 };
	VkFenceCreateInfo fci = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, 0, VK_FENCE_CREATE_SIGNALED_BIT };
	for (u32 i = 0; i < MAX_FRAMES; i++)
	{
		pfn_vkCreateSemaphore(m_device, &sci, 0, &m_imgAvail[i]);
		pfn_vkCreateSemaphore(m_device, &sci, 0, &m_renderDone[i]);
		pfn_vkCreateFence(m_device, &fci, 0, &m_inFlight[i]);
	}
	return true;
}

bool VulkanBackend::CreateVertexBuffers()
{
	VkDeviceSize sz = MAX_VERTICES * sizeof(VkVertex);
	for (u32 i = 0; i < MAX_FRAMES; i++)
	{
		if (!CreateBuffer(sz, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,
				VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, m_vb[i], m_vbMem[i]))
			return false;
		pfn_vkMapMemory(m_device, m_vbMem[i], 0, sz, 0, &m_vbMapped[i]);
	}
	m_stagingSize = 1920 * 1080 * 4;
	return CreateBuffer(m_stagingSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
		VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, m_stagingBuf, m_stagingMem);
}

void VulkanBackend::CreateSamplers()
{
	for (int i = 0; i < 8; i++)
	{
		int filter = (i & 1) ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;
		int addrU = (i & 2) ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
		int addrV = (i & 4) ? VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE : VK_SAMPLER_ADDRESS_MODE_REPEAT;
		VkSamplerCreateInfo sci = {
			VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, 0, 0, filter, filter, filter,
			addrU, addrV, VK_SAMPLER_ADDRESS_MODE_REPEAT, 0.0f, VK_FALSE, 1.0f, VK_FALSE, 0, 0.0f, 0.0f, 0, VK_FALSE
		};
		pfn_vkCreateSampler(m_device, &sci, 0, &m_samplers[i]);
	}
}

bool VulkanBackend::UploadRGBA8(VkImage img, u32 w, u32 h, const u8* rgba)
{
	VkDeviceSize bytes = (VkDeviceSize)w * h * 4;
	if (bytes > m_stagingSize) return false;

	void* ptr = 0;
	pfn_vkMapMemory(m_device, m_stagingMem, 0, bytes, 0, &ptr);
	memcpy(ptr, rgba, (size_t)bytes);
	pfn_vkUnmapMemory(m_device, m_stagingMem);

	VkCommandBuffer cmd = 0;
	VkCommandBufferAllocateInfo cbai = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO, 0, m_cmdPool, 0, 1 };
	pfn_vkAllocateCommandBuffers(m_device, &cbai, &cmd);
	VkCommandBufferBeginInfo cbbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, 0, VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT, 0 };
	pfn_vkBeginCommandBuffer(cmd, &cbbi);

	VkImageMemoryBarrier b1 = {
		VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, 0, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
		VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, ~0U, ~0U, img,
		{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
	};
	pfn_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, 0, 0, 0, 1, &b1);

	VkBufferImageCopy bic = { 0, 0, 0, {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1}, {0,0,0}, {w, h, 1} };
	pfn_vkCmdCopyBufferToImage(cmd, m_stagingBuf, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bic);

	VkImageMemoryBarrier b2 = {
		VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
		VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, ~0U, ~0U, img,
		{ VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
	};
	pfn_vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, 0, 0, 0, 1, &b2);

	pfn_vkEndCommandBuffer(cmd);
	VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO, 0, 0, 0, 0, 1, &cmd, 0, 0 };
	pfn_vkQueueSubmit(m_queue, 1, &si, 0);
	pfn_vkQueueWaitIdle(m_queue);
	pfn_vkFreeCommandBuffers(m_device, m_cmdPool, 1, &cmd);
	return true;
}

bool VulkanBackend::CreateBuiltinTextures()
{
	// 1x1 white texture
	if (!CreateImage2D(1, 1, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, m_whiteTex.image, m_whiteTex.memory))
		return false;
	m_whiteTex.view = CreateImageView2D(m_whiteTex.image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
	m_whiteTex.width = 1; m_whiteTex.height = 1;
	u8 white[4] = { 255, 255, 255, 255 };
	UploadRGBA8(m_whiteTex.image, 1, 1, white);

	// 8x8 bitmap font atlas for "0-9", "A-Z", "-", " " (38 glyphs * 8px = 304 -> 512x8)
	const char* chars = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
	std::vector<u8> atlas(512 * 8 * 4, 0);
	for (int idx = 0; chars[idx]; idx++)
	{
		const u8* g = GetGlyph8x8(chars[idx]);
		for (int row = 0; row < 8; row++)
		{
			for (int col = 0; col < 8; col++)
			{
				if (g[row] & (0x80 >> col))
				{
					u32 px = idx * 8 + col;
					u32 off = (row * 512 + px) * 4;
					atlas[off + 0] = 255;
					atlas[off + 1] = 255;
					atlas[off + 2] = 255;
					atlas[off + 3] = 255;
				}
			}
		}
	}
	if (!CreateImage2D(512, 8, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, m_fontTex.image, m_fontTex.memory))
		return false;
	m_fontTex.view = CreateImageView2D(m_fontTex.image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
	m_fontTex.width = 512; m_fontTex.height = 8;
	UploadRGBA8(m_fontTex.image, 512, 8, atlas.data());
	return true;
}

static bool ConvertSurfaceToRGBA8(LPDIRECTDRAWSURFACE7 pSurf, std::vector<u8>& outRgba, u32& outW, u32& outH)
{
	DDSURFACEDESC2 desc = {};
	desc.dwSize = sizeof(desc);
	if (FAILED(pSurf->Lock(0, &desc, DDLOCK_READONLY | DDLOCK_WAIT, 0)))
		return false;

	outW = desc.dwWidth;
	outH = desc.dwHeight;
	outRgba.resize(outW * outH * 4);
	bool hasCK = (desc.dwFlags & DDSD_CKSRCBLT) != 0;
	DWORD ck = desc.ddckCKSrcBlt.dwColorSpaceLowValue;

	const u8* srcBase = (const u8*)desc.lpSurface;
	u32 bpp = desc.ddpfPixelFormat.dwRGBBitCount;
	DWORD rMask = desc.ddpfPixelFormat.dwRBitMask;
	DWORD gMask = desc.ddpfPixelFormat.dwGBitMask;
	DWORD bMask = desc.ddpfPixelFormat.dwBBitMask;
	DWORD aMask = desc.ddpfPixelFormat.dwRGBAlphaBitMask;

	for (u32 y = 0; y < outH; y++)
	{
		const u8* row = srcBase + y * desc.lPitch;
		u8* dst = outRgba.data() + y * outW * 4;
		if (bpp == 32)
		{
			const u32* p = (const u32*)row;
			for (u32 x = 0; x < outW; x++)
			{
				u32 v = p[x];
				u8 r = (u8)((v >> 16) & 0xFF);
				u8 g = (u8)((v >> 8) & 0xFF);
				u8 b = (u8)(v & 0xFF);
				u8 a = aMask ? (u8)((v >> 24) & 0xFF) : 255;
				if (hasCK && v == ck) a = 0;
				dst[x*4+0] = r; dst[x*4+1] = g; dst[x*4+2] = b; dst[x*4+3] = a;
			}
		}
		else if (bpp == 16)
		{
			const u16* p = (const u16*)row;
			for (u32 x = 0; x < outW; x++)
			{
				u16 v = p[x];
				u8 r = 0, g = 0, b = 0, a = 255;
				if (aMask == 0xF000)
				{
					a = (u8)(((v >> 12) & 0xF) * 17);
					r = (u8)(((v >> 8) & 0xF) * 17);
					g = (u8)(((v >> 4) & 0xF) * 17);
					b = (u8)((v & 0xF) * 17);
				}
				else if (aMask == 0x8000)
				{
					a = (v & 0x8000) ? 255 : 0;
					r = (u8)(((v >> 10) & 0x1F) * 255 / 31);
					g = (u8)(((v >> 5) & 0x1F) * 255 / 31);
					b = (u8)((v & 0x1F) * 255 / 31);
				}
				else if (gMask == 0x07E0) // 565
				{
					r = (u8)(((v >> 11) & 0x1F) * 255 / 31);
					g = (u8)(((v >> 5) & 0x3F) * 255 / 63);
					b = (u8)((v & 0x1F) * 255 / 31);
				}
				else // 555
				{
					r = (u8)(((v >> 10) & 0x1F) * 255 / 31);
					g = (u8)(((v >> 5) & 0x1F) * 255 / 31);
					b = (u8)((v & 0x1F) * 255 / 31);
				}
				if (hasCK && v == ck) a = 0;
				dst[x*4+0] = r; dst[x*4+1] = g; dst[x*4+2] = b; dst[x*4+3] = a;
			}
		}
	}
	pSurf->Unlock(0);
	return true;
}

VkTexEntry* VulkanBackend::GetOrCreateTexture(void* surfaceKey)
{
	if (!surfaceKey) return &m_whiteTex;
	auto it = m_texCache.find(surfaceKey);
	if (it != m_texCache.end()) return &it->second;

	std::vector<u8> rgba;
	u32 w = 0, h = 0;
	if (!ConvertSurfaceToRGBA8((LPDIRECTDRAWSURFACE7)surfaceKey, rgba, w, h) || w == 0 || h == 0)
		return &m_whiteTex;

	VkTexEntry entry = {};
	entry.width = w;
	entry.height = h;
	if (!CreateImage2D(w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, entry.image, entry.memory))
		return &m_whiteTex;
	entry.view = CreateImageView2D(entry.image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
	UploadRGBA8(entry.image, w, h, rgba.data());

	auto res = m_texCache.emplace(surfaceKey, entry);
	return &res.first->second;
}

VkDescriptorSet VulkanBackend::GetDescriptorSet(VkTexEntry* tex, u32 samplerIdx)
{
	samplerIdx &= 7;
	if (tex->descSets[samplerIdx]) return tex->descSets[samplerIdx];

	VkDescriptorSetAllocateInfo dsai = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO, 0, m_descPool, 1, &m_descLayout };
	VkDescriptorSet ds = 0;
	if (pfn_vkAllocateDescriptorSets(m_device, &dsai, &ds) != VK_SUCCESS)
		return 0;

	VkDescriptorImageInfo dii = { m_samplers[samplerIdx], tex->view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
	VkWriteDescriptorSet wds = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, 0, ds, 0, 0, 1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, &dii, 0, 0 };
	pfn_vkUpdateDescriptorSets(m_device, 1, &wds, 0, 0);
	tex->descSets[samplerIdx] = ds;
	return ds;
}

VkPipeline VulkanBackend::GetOrCreatePipeline(u32 blendMode, bool zTest, bool zWrite, u32 cmpOp)
{
	u32 key = (blendMode & 7) | ((zTest ? 1 : 0) << 3) | ((zWrite ? 1 : 0) << 4) | ((cmpOp & 7) << 5);
	auto it = m_pipelines.find(key);
	if (it != m_pipelines.end()) return it->second;

	VkPipelineShaderStageCreateInfo stages[2] = {
		{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_VERTEX_BIT, m_vsModule, "main", 0 },
		{ VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, 0, 0, VK_SHADER_STAGE_FRAGMENT_BIT, m_fsModule, "main", 0 },
	};
	VkVertexInputBindingDescription bind = { 0, sizeof(VkVertex), 0 };
	VkVertexInputAttributeDescription attrs[3] = {
		{ 0, 0, VK_FORMAT_R32G32B32A32_SFLOAT, 0 },
		{ 1, 0, VK_FORMAT_B8G8R8A8_UNORM, 16 },
		{ 2, 0, VK_FORMAT_R32G32_SFLOAT, 20 },
	};
	VkPipelineVertexInputStateCreateInfo vi = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO, 0, 0, 1, &bind, 3, attrs };
	VkPipelineInputAssemblyStateCreateInfo ia = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, 0, 0, 3 /* TRIANGLE_LIST */, VK_FALSE };
	VkPipelineViewportStateCreateInfo vp = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO, 0, 0, 1, 0, 1, 0 };
	VkPipelineRasterizationStateCreateInfo rs = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, 0, 0, VK_FALSE, VK_FALSE, 0, 0 /* CULL_NONE */, 0, VK_FALSE, 0, 0, 0, 1.0f };
	VkPipelineMultisampleStateCreateInfo ms = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, 0, 0, 1, VK_FALSE, 1.0f, 0, VK_FALSE, VK_FALSE };
	VkPipelineDepthStencilStateCreateInfo ds = {
		VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO, 0, 0,
		zTest ? VK_TRUE : VK_FALSE, zWrite ? VK_TRUE : VK_FALSE, (int)cmpOp,
		VK_FALSE, VK_FALSE, {}, {}, 0.0f, 1.0f
	};

	VkPipelineColorBlendAttachmentState cbAtt = {};
	cbAtt.colorWriteMask = 0xF;
	cbAtt.colorBlendOp = VK_BLEND_OP_ADD;
	cbAtt.alphaBlendOp = VK_BLEND_OP_ADD;
	if (blendMode == 0)
	{
		cbAtt.blendEnable = VK_FALSE;
	}
	else if (blendMode == 3)
	{
		cbAtt.blendEnable = VK_TRUE;
		cbAtt.srcColorBlendFactor = VK_BLEND_FACTOR_ZERO;
		cbAtt.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
		cbAtt.srcAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
		cbAtt.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	}
	else if (blendMode == 2 || blendMode == 4)
	{
		cbAtt.blendEnable = VK_TRUE;
		cbAtt.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		cbAtt.dstColorBlendFactor = VK_BLEND_FACTOR_ONE;
		cbAtt.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		cbAtt.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
	}
	else
	{
		cbAtt.blendEnable = VK_TRUE;
		cbAtt.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
		cbAtt.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
		cbAtt.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
		cbAtt.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
	}

	VkPipelineColorBlendStateCreateInfo cb = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, 0, 0, VK_FALSE, 0, 1, &cbAtt, {0,0,0,0} };
	int dynStates[2] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
	VkPipelineDynamicStateCreateInfo dyn = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, 0, 0, 2, dynStates };

	VkGraphicsPipelineCreateInfo gpci = {
		VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, 0, 0, 2, stages, &vi, &ia, 0, &vp, &rs, &ms, &ds, &cb, &dyn, m_pipeLayout, m_renderPass, 0, 0, -1
	};
	VkPipeline pipe = 0;
	pfn_vkCreateGraphicsPipelines(m_device, 0, 1, &gpci, 0, &pipe);
	m_pipelines[key] = pipe;
	return pipe;
}

void VulkanBackend::InvalidateTexture(void* surfaceKey)
{
	if (!m_device || !surfaceKey) return;
	auto it = m_texCache.find(surfaceKey);
	if (it != m_texCache.end())
	{
		pfn_vkDeviceWaitIdle(m_device);
		if (it->second.view) pfn_vkDestroyImageView(m_device, it->second.view, 0);
		if (it->second.image) pfn_vkDestroyImage(m_device, it->second.image, 0);
		if (it->second.memory) pfn_vkFreeMemory(m_device, it->second.memory, 0);
		m_texCache.erase(it);
	}
}

void VulkanBackend::ClearTextures()
{
	if (!m_device) return;
	pfn_vkDeviceWaitIdle(m_device);
	for (auto& kv : m_texCache)
	{
		if (kv.second.view) pfn_vkDestroyImageView(m_device, kv.second.view, 0);
		if (kv.second.image) pfn_vkDestroyImage(m_device, kv.second.image, 0);
		if (kv.second.memory) pfn_vkFreeMemory(m_device, kv.second.memory, 0);
	}
	m_texCache.clear();
}

void VulkanBackend::SetDepthCompare(u32 d3dCmp)
{
	m_depthCompare = d3dCmp;
}

void VulkanBackend::SetDepthWriting(bool enabled)
{
	m_depthWrite = enabled;
}

static u32 D3DCmpToVk(u32 d3dCmp)
{
	switch (d3dCmp)
	{
		case 1: return VK_COMPARE_OP_NEVER;
		case 2: return VK_COMPARE_OP_LESS;
		case 3: return VK_COMPARE_OP_EQUAL;
		case 4: return VK_COMPARE_OP_LESS_OR_EQUAL;
		case 5: return VK_COMPARE_OP_GREATER;
		case 6: return VK_COMPARE_OP_NOT_EQUAL;
		case 7: return VK_COMPARE_OP_GREATER_OR_EQUAL;
		default: return VK_COMPARE_OP_ALWAYS;
	}
}

void VulkanBackend::BeginScene(u32 clearColor, f32 clearDepth, bool clearZ)
{
	g_gameTid = GetCurrentThreadId();
	g_lastFrameTick = GetTickCount();
	g_lastStage = "BeginScene";
	if (!m_sceneRenderedThisFrame)
	{
		m_clearColor = clearColor;
		m_clearDepth = clearDepth;
		m_clearZ = clearZ;
	}
}

void VulkanBackend::AppendSpideyUI(std::vector<VkVertex>& verts, std::vector<DrawBatch>& batches)
{
	auto syncUiFont = [&](bool isBig, VkTexEntry& targetTex) {
		const u8* rgba = nullptr;
		u32 w = 0, h = 0;
		if (SpideyUI::ConsumePendingFontAtlas(isBig, rgba, w, h))
		{
			pfn_vkDeviceWaitIdle(m_device);
			if (targetTex.view) pfn_vkDestroyImageView(m_device, targetTex.view, 0);
			if (targetTex.image) pfn_vkDestroyImage(m_device, targetTex.image, 0);
			if (targetTex.memory) pfn_vkFreeMemory(m_device, targetTex.memory, 0);
			memset(&targetTex, 0, sizeof(targetTex));
			if (CreateImage2D(w, h, VK_FORMAT_R8G8B8A8_UNORM,
				VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
				targetTex.image, targetTex.memory))
			{
				targetTex.view = CreateImageView2D(targetTex.image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
				targetTex.width = w;
				targetTex.height = h;
				UploadRGBA8(targetTex.image, w, h, rgba);
			}
		}
	};
	syncUiFont(false, m_uiFontNormal);
	syncUiFont(true, m_uiFontBig);

	if (!SpideyUI::HasActiveFrame())
		return;

	const auto& cmds = SpideyUI::GetDrawCommands();
	if (cmds.empty())
		return;

	for (const auto& cmd : cmds)
	{
		if (verts.size() + 6 >= MAX_VERTICES)
			break;

		u32 bm = (cmd.blend == SpideyUI::BlendMode::Additive) ? 2 : 1;
		u32 pipeKey = (bm & 7) | (0 << 3) | (0 << 4) | (VK_COMPARE_OP_ALWAYS << 5);

		VkTexEntry* tex = &m_whiteTex;
		u32 sidx = 1 | 2 | 4; // Linear filtre + Clamp U/V

		if (cmd.texType == SpideyUI::BuiltinTex::FontBig)
		{
			sidx = 1 | 2 | 4; // HD TrueType atlas icin yumusak kenar filtreleme
			if (cmd.customSurfaceKey)
				tex = GetOrCreateTexture(cmd.customSurfaceKey);
			else
				tex = m_uiFontBig.view ? &m_uiFontBig : &m_fontTex;
		}
		else if (cmd.texType == SpideyUI::BuiltinTex::FontMain)
		{
			sidx = 1 | 2 | 4; // HD TrueType atlas icin yumusak kenar filtreleme
			if (cmd.customSurfaceKey)
				tex = GetOrCreateTexture(cmd.customSurfaceKey);
			else
				tex = m_uiFontNormal.view ? &m_uiFontNormal : &m_fontTex;
		}
		else if (cmd.texType == SpideyUI::BuiltinTex::CustomSurface && cmd.customSurfaceKey)
		{
			tex = GetOrCreateTexture(cmd.customSurfaceKey);
		}

		u32 firstV = (u32)verts.size();
		VkVertex v0 = { cmd.x0, cmd.y0, 0.0f, 1.0f, cmd.colTL, cmd.u0, cmd.v0 };
		VkVertex v1 = { cmd.x1, cmd.y0, 0.0f, 1.0f, cmd.colTR, cmd.u1, cmd.v0 };
		VkVertex v2 = { cmd.x1, cmd.y1, 0.0f, 1.0f, cmd.colBR, cmd.u1, cmd.v1 };
		VkVertex v3 = { cmd.x0, cmd.y1, 0.0f, 1.0f, cmd.colBL, cmd.u0, cmd.v1 };

		verts.push_back(v0); verts.push_back(v1); verts.push_back(v2);
		verts.push_back(v0); verts.push_back(v2); verts.push_back(v3);

		if (!batches.empty())
		{
			DrawBatch& last = batches.back();
			if (last.pipeKey == pipeKey && last.tex == tex && last.samplerIdx == sidx && last.alphaTest == 0.0f)
			{
				last.vertexCount += 6;
				continue;
			}
		}

		DrawBatch nb = { firstV, 6, pipeKey, tex, sidx, 0.0f };
		batches.push_back(nb);
	}
}

void VulkanBackend::AppendOverlayText(std::vector<VkVertex>& verts, std::vector<DrawBatch>& batches)
{
	const char* text = "IN DEVELOPMENT BY DYTERNAL - SPIDEY 2027";
	const char* charset = " 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
	int len = (int)strlen(text);
	f32 scale = (m_height >= 900) ? 2.0f : 1.0f;
	f32 charW = 8.0f * scale;
	f32 charH = 8.0f * scale;
	f32 totalW = len * charW;
	f32 startX = ((f32)m_width - totalW) * 0.5f;
	f32 startY = (f32)m_height - charH - 8.0f * scale;

	u32 firstV = (u32)verts.size();
	auto emitStr = [&](f32 ox, f32 oy, u32 col) {
		for (int i = 0; i < len; i++)
		{
			char c = text[i];
			const char* found = strchr(charset, c);
			int idx = found ? (int)(found - charset) : 0;
			f32 u0 = (idx * 8.0f) / 512.0f;
			f32 u1 = ((idx + 1) * 8.0f) / 512.0f;
			f32 x0 = startX + i * charW + ox;
			f32 y0 = startY + oy;
			f32 x1 = x0 + charW;
			f32 y1 = y0 + charH;
			VkVertex v0 = { x0, y0, 0.0f, 1.0f, col, u0, 0.0f };
			VkVertex v1 = { x1, y0, 0.0f, 1.0f, col, u1, 0.0f };
			VkVertex v2 = { x1, y1, 0.0f, 1.0f, col, u1, 1.0f };
			VkVertex v3 = { x0, y1, 0.0f, 1.0f, col, u0, 1.0f };
			verts.push_back(v0); verts.push_back(v1); verts.push_back(v2);
			verts.push_back(v0); verts.push_back(v2); verts.push_back(v3);
		}
	};
	emitStr(scale, scale, 0xCC000000);
	emitStr(0.0f, 0.0f, 0xFFFFFFFF);

	DrawBatch b = {};
	b.firstVertex = firstV;
	b.vertexCount = (u32)verts.size() - firstV;
	b.pipeKey = 1 | (0 << 3) | (0 << 4) | (VK_COMPARE_OP_ALWAYS << 5);
	b.tex = &m_fontTex;
	b.samplerIdx = 0 | 2 | 4; // nearest, clamp
	b.alphaTest = 1.0f;
	batches.push_back(b);
}



void VulkanBackend::EndScene(DXPOLY** sceneBuffer, i32 numBuckets, i32 hudOffset, bool zEnabled)
{
	if (!m_initialized) return;
	g_lastFrameTick = GetTickCount();
	g_lastStage = "EndScene";

	std::vector<VkVertex>& verts = m_frameVerts;
	std::vector<DrawBatch>& batches = m_frameBatches;
	if (verts.capacity() < 16384) verts.reserve(16384);
	if (batches.capacity() < 1024) batches.reserve(1024);

	bool curZTest = zEnabled;
	u32 cmpOp = D3DCmpToVk(m_depthCompare);

	u32 seenP = 0, badV = 0, lastBadV = 0;
	for (i32 i = numBuckets; i >= 0; i--)
	{
		if (zEnabled && hudOffset > 0 && i == hudOffset)
			curZTest = false;

		DXPOLY* pPoly = sceneBuffer[i];
		while (pPoly)
		{
			seenP++;
			u32 vcount = pPoly->field_C;
			if (vcount < 3 || vcount > 4) { badV++; lastBadV = vcount; }
			if (vcount >= 3 && vcount <= 4 && verts.size() + 6 < MAX_VERTICES)
			{
				u32 bm = pPoly->mBlendMode;
				if (bm > 5) bm = 0;
				bool zw = (bm == 0) && curZTest;
				u32 pipeKey = (bm & 7) | ((curZTest ? 1 : 0) << 3) | ((zw ? 1 : 0) << 4) | ((cmpOp & 7) << 5);
				VkTexEntry* tex = GetOrCreateTexture(pPoly->field_4);
				u32 sidx = ((pPoly->field_A & 0x10) == 0 ? 1 : 0)
					| ((pPoly->field_A & 2) ? 0 : 2)
					| ((pPoly->field_A & 4) ? 0 : 4);
				f32 atest = (pPoly->field_A & 8) ? 1.0f : 0.0f;

				u32 firstV = (u32)verts.size();
				SDXPolyField* f = pPoly->field_10;
				auto pushV = [&](int idx) {
					VkVertex v = { f[idx].field_0, f[idx].field_4, f[idx].field_8, f[idx].field_C, f[idx].field_10, f[idx].field_14, f[idx].field_18 };
					verts.push_back(v);
				};
				pushV(0); pushV(1); pushV(2);
				if (vcount == 4) { pushV(0); pushV(2); pushV(3); }
				u32 added = (u32)verts.size() - firstV;

				if (!batches.empty())
				{
					DrawBatch& last = batches.back();
					if (last.pipeKey == pipeKey && last.tex == tex && last.samplerIdx == sidx && last.alphaTest == atest)
					{
						last.vertexCount += added;
						pPoly = pPoly->pNext;
						continue;
					}
				}
				DrawBatch nb = { firstV, added, pipeKey, tex, sidx, atest };
				batches.push_back(nb);
			}
			pPoly = pPoly->pNext;
		}
	}

	f32 minZ = 999.f, maxZ = -999.f, minR = 999.f, maxR = -999.f;
	for (size_t vi = 0; vi < verts.size(); vi++)
	{
		if (verts[vi].sz < minZ) minZ = verts[vi].sz;
		if (verts[vi].sz > maxZ) maxZ = verts[vi].sz;
		if (verts[vi].rhw < minR) minR = verts[vi].rhw;
		if (verts[vi].rhw > maxR) maxR = verts[vi].rhw;
	}
	g_dbgSeenPolys = seenP;
	g_dbgBadVcount = badV;
	g_dbgLastBadV = lastBadV;
	g_lastV = (u32)verts.size();
	g_lastB = (u32)batches.size();
	g_lastClr = m_clearColor;
	g_lastZEn = (int)zEnabled;
	g_lastHud = hudOffset;
	g_lastMinZ = minZ; g_lastMaxZ = maxZ;
	g_lastMinR = minR; g_lastMaxR = maxR;

	m_sceneRenderedThisFrame = true;
}

void VulkanBackend::Flip(void* fallbackSceneSurface)
{
	if (!m_initialized) return;
	if (m_sceneRenderedThisFrame)
	{
		AppendSpideyUI(m_frameVerts, m_frameBatches);
		AppendOverlayText(m_frameVerts, m_frameBatches);
		PresentFrame(m_frameVerts, m_frameBatches, m_clearColor, m_clearDepth, m_clearZ);
		m_frameVerts.clear();
		m_frameBatches.clear();
		m_sceneRenderedThisFrame = false;
		return;
	}
	if (!fallbackSceneSurface) return;

	std::vector<u8> rgba;
	u32 w = 0, h = 0;
	if (!ConvertSurfaceToRGBA8((LPDIRECTDRAWSURFACE7)fallbackSceneSurface, rgba, w, h) || w == 0 || h == 0)
		return;

	if (m_movieTex.width != w || m_movieTex.height != h)
	{
		pfn_vkDeviceWaitIdle(m_device);
		if (m_movieTex.view) pfn_vkDestroyImageView(m_device, m_movieTex.view, 0);
		if (m_movieTex.image) pfn_vkDestroyImage(m_device, m_movieTex.image, 0);
		if (m_movieTex.memory) pfn_vkFreeMemory(m_device, m_movieTex.memory, 0);
		memset(&m_movieTex, 0, sizeof(m_movieTex));
		m_movieTex.width = w; m_movieTex.height = h;
		CreateImage2D(w, h, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, m_movieTex.image, m_movieTex.memory);
		m_movieTex.view = CreateImageView2D(m_movieTex.image, VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_ASPECT_COLOR_BIT);
	}
	UploadRGBA8(m_movieTex.image, w, h, rgba.data());

	std::vector<VkVertex> verts;
	std::vector<DrawBatch> batches;
	VkVertex v0 = { 0, 0, 0, 1, 0xFFFFFFFF, 0, 0 };
	VkVertex v1 = { (f32)m_width, 0, 0, 1, 0xFFFFFFFF, 1, 0 };
	VkVertex v2 = { (f32)m_width, (f32)m_height, 0, 1, 0xFFFFFFFF, 1, 1 };
	VkVertex v3 = { 0, (f32)m_height, 0, 1, 0xFFFFFFFF, 0, 1 };
	verts.push_back(v0); verts.push_back(v1); verts.push_back(v2);
	verts.push_back(v0); verts.push_back(v2); verts.push_back(v3);

	DrawBatch b = { 0, 6, (VK_COMPARE_OP_ALWAYS << 5), &m_movieTex, 1 | 2 | 4, 0.0f };
	batches.push_back(b);
	AppendOverlayText(verts, batches);
	PresentFrame(verts, batches, 0xFF000000, 1.0f, false);
}

void VulkanBackend::PresentFrame(const std::vector<VkVertex>& verts, const std::vector<DrawBatch>& batches,
	u32 clearColor, f32 clearDepth, bool clearZ)
{
	static bool s_wasFg = true;
	bool isFg = (GetForegroundWindow() == m_hwnd);
	if (isFg != s_wasFg)
	{
		s_wasFg = isFg;
		VkLog(isFg ? "FOCUS_GAINED" : "FOCUS_LOST", (u32)g_frameSeq);
		if (isFg)
		{
			extern void InstallSpideyWndProc(HWND hWnd);
			InstallSpideyWndProc(m_hwnd);
			*reinterpret_cast<i32*>(0x00568160) = 1;

			// SpideyPC.exe global DirectInput cihazlarini (klavye / gamepad) yeniden Acquire et
			void** pKeyboard = reinterpret_cast<void**>(0x0056816C);
			void** pJoystick = reinterpret_cast<void**>(0x00568170);
			auto tryAcquire = [](void* dev) {
				if (!dev) return;
				__try {
					// IDirectInputDeviceA::Acquire vtable index 7
					typedef HRESULT(__stdcall* AcquireFn)(void*);
					void** vtbl = *reinterpret_cast<void***>(dev);
					AcquireFn fn = reinterpret_cast<AcquireFn>(vtbl[7]);
					fn(dev);
				} __except (1) {}
			};
			tryAcquire(*pKeyboard);
			tryAcquire(*pJoystick);
		}
	}
	if (IsIconic(m_hwnd) || m_width == 0 || m_height == 0) return;
	RECT chkRc = {};
	GetClientRect(m_hwnd, &chkRc);
	if (chkRc.right <= chkRc.left || chkRc.bottom <= chkRc.top) return;

	if (!m_swapchain)
	{
		RecreateSwapchain();
		if (!m_swapchain) return;
	}

	g_lastFrameTick = GetTickCount();
	g_lastStage = "PresentFrame_enter";

	u32 fi = m_frameIndex;
	pfn_vkWaitForFences(m_device, 1, &m_inFlight[fi], VK_TRUE, ~0ULL);

	uint32_t imgIdx = 0;
	// Sonsuz (~0ULL) yerine 100ms timeout: Alt+Tab gecisinde kilitlenmeyi onler
	VkResult acq = pfn_vkAcquireNextImageKHR(m_device, m_swapchain, 100000000ULL, m_imgAvail[fi], 0, &imgIdx);
	if (acq == VK_ERROR_OUT_OF_DATE_KHR || acq == VK_SUBOPTIMAL_KHR)
	{
		RecreateSwapchain();
		return;
	}
	if (acq == VK_TIMEOUT || acq == VK_NOT_READY)
	{
		return;
	}
	if (acq != VK_SUCCESS)
	{
		VkLog("vkAcquireNextImageKHR err", acq);
		return;
	}
	pfn_vkResetFences(m_device, 1, &m_inFlight[fi]);

	if (!verts.empty() && m_vbMapped[fi])
		memcpy(m_vbMapped[fi], verts.data(), verts.size() * sizeof(VkVertex));

	VkCommandBuffer cmd = m_cmdBufs[fi];
	pfn_vkResetCommandBuffer(cmd, 0);
	VkCommandBufferBeginInfo cbbi = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO, 0, 0, 0 };
	pfn_vkBeginCommandBuffer(cmd, &cbbi);

	VkClearValue clears[2] = {};
	clears[0].color.float32[0] = ((clearColor >> 16) & 0xFF) / 255.0f;
	clears[0].color.float32[1] = ((clearColor >> 8) & 0xFF) / 255.0f;
	clears[0].color.float32[2] = (clearColor & 0xFF) / 255.0f;
	clears[0].color.float32[3] = ((clearColor >> 24) & 0xFF) / 255.0f;
	clears[1].depthStencil.depth = clearZ ? clearDepth : 1.0f;
	clears[1].depthStencil.stencil = 0;

	VkRenderPassBeginInfo rpbi = {
		VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO, 0, m_renderPass, m_framebuffers[imgIdx],
		{{0, 0}, m_swapExtent}, 2, clears
	};
	pfn_vkCmdBeginRenderPass(cmd, &rpbi, 0);

	VkViewport vp = { 0.0f, 0.0f, (f32)m_swapExtent.width, (f32)m_swapExtent.height, 0.0f, 1.0f };
	VkRect2D sc = { {0, 0}, m_swapExtent };
	pfn_vkCmdSetViewport(cmd, 0, 1, &vp);
	pfn_vkCmdSetScissor(cmd, 0, 1, &sc);

	if (!verts.empty())
	{
		VkDeviceSize off = 0;
		pfn_vkCmdBindVertexBuffers(cmd, 0, 1, &m_vb[fi], &off);

		VkPipeline lastPipe = 0;
		VkDescriptorSet lastDs = 0;
		f32 lastAlpha = -1.0f;
		PushConsts pc = { { 1.0f / (f32)m_width, 1.0f / (f32)m_height }, 0.0f, 0.0f };

		for (const auto& b : batches)
		{
			u32 bm = b.pipeKey & 7;
			bool zt = (b.pipeKey >> 3) & 1;
			bool zw = (b.pipeKey >> 4) & 1;
			u32 cmp = (b.pipeKey >> 5) & 7;
			VkPipeline pipe = GetOrCreatePipeline(bm, zt, zw, cmp);
			if (pipe != lastPipe)
			{
				pfn_vkCmdBindPipeline(cmd, 0, pipe);
				lastPipe = pipe;
			}
			VkDescriptorSet ds = GetDescriptorSet(b.tex, b.samplerIdx);
			if (ds && ds != lastDs)
			{
				pfn_vkCmdBindDescriptorSets(cmd, 0, m_pipeLayout, 0, 1, &ds, 0, 0);
				lastDs = ds;
			}
			if (b.alphaTest != lastAlpha)
			{
				pc.alphaTest = b.alphaTest;
				pfn_vkCmdPushConstants(cmd, m_pipeLayout, VK_SHADER_STAGE_ALL_GRAPHICS, 0, sizeof(pc), &pc);
				lastAlpha = b.alphaTest;
			}
			pfn_vkCmdDraw(cmd, b.vertexCount, 1, b.firstVertex, 0);
		}
	}

	pfn_vkCmdEndRenderPass(cmd);
	pfn_vkEndCommandBuffer(cmd);

	VkFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
	VkSubmitInfo si = { VK_STRUCTURE_TYPE_SUBMIT_INFO, 0, 1, &m_imgAvail[fi], &waitStage, 1, &cmd, 1, &m_renderDone[fi] };
	VkResult sub = pfn_vkQueueSubmit(m_queue, 1, &si, m_inFlight[fi]);

	VkPresentInfoKHR pi = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR, 0, 1, &m_renderDone[fi], 1, &m_swapchain, &imgIdx, 0 };
	VkResult pres = pfn_vkQueuePresentKHR(m_queue, &pi);
	g_frameSeq++;
	g_lastFrameTick = GetTickCount();
	g_lastStage = "PresentFrame_done";
	static int logOnce = 0;
	logOnce++;
	if (logOnce == 1 || logOnce == 10 || logOnce == 100)
	{
		RECT rc = {};
		GetClientRect(m_hwnd, &rc);
		HWND fg = GetForegroundWindow();
		char cls[64] = {};
		GetClassNameA(fg, cls, sizeof(cls));
		char msg[256];
		sprintf(msg, "PF #%d: v=%u b=%u sub=%d pres=%d ext=%ux%u rc=%ldx%ld vis=%d fg=%d(%s)",
			logOnce, (u32)verts.size(), (u32)batches.size(), sub, pres,
			m_swapExtent.width, m_swapExtent.height, rc.right - rc.left, rc.bottom - rc.top,
			(int)IsWindowVisible(m_hwnd), (int)(fg == m_hwnd), cls);
		VkLog(msg, m_width * 10000 + m_height);
	}
	if (pres == VK_ERROR_OUT_OF_DATE_KHR || pres == VK_SUBOPTIMAL_KHR)
		RecreateSwapchain();

	m_frameIndex = (m_frameIndex + 1) % MAX_FRAMES;
}

typedef HRESULT(__stdcall* PFN_SetCooperativeLevel)(void* pThis, HWND hwnd, DWORD dwFlags);
static PFN_SetCooperativeLevel g_origSetCoopLevel = nullptr;

static HRESULT __stdcall Hook_SetCooperativeLevel(void* pThis, HWND hwnd, DWORD dwFlags)
{
	// DISCL_FOREGROUND (0x04) ve DISCL_EXCLUSIVE (0x01) bayraklarini kaldir,
	// DISCL_BACKGROUND (0x08) | DISCL_NONEXCLUSIVE (0x02) zorla
	dwFlags &= ~(0x01 | 0x04);
	dwFlags |= (0x02 | 0x08);
	return g_origSetCoopLevel(pThis, hwnd, dwFlags);
}

static void PatchDirectInputCoopLevel()
{
	static bool s_patched = false;
	if (s_patched) return;

	HMODULE hDI = GetModuleHandleA("dinput.dll");
	if (!hDI) hDI = LoadLibraryA("dinput.dll");
	if (!hDI) return;

	typedef HRESULT(__stdcall* PFN_DirectInputCreateA)(HINSTANCE, DWORD, void**, void*);
	auto pCreate = reinterpret_cast<PFN_DirectInputCreateA>(GetProcAddress(hDI, "DirectInputCreateA"));
	if (!pCreate) return;

	void* pDI = nullptr;
	if (SUCCEEDED(pCreate(GetModuleHandleA(nullptr), 0x0700, &pDI, nullptr)) && pDI)
	{
		void* pDev = nullptr;
		// GUID_SysKeyboard = {6F1D2B61-D5A0-11CF-BFC7-444553540000}
		static const GUID kSysKbd = { 0x6F1D2B61, 0xD5A0, 0x11CF, { 0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00 } };
		typedef HRESULT(__stdcall* PFN_CreateDevice)(void*, REFGUID, void**, void*);
		void** diVtbl = *reinterpret_cast<void***>(pDI);
		auto fnCreateDev = reinterpret_cast<PFN_CreateDevice>(diVtbl[3]);
		if (SUCCEEDED(fnCreateDev(pDI, kSysKbd, &pDev, nullptr)) && pDev)
		{
			void** devVtbl = *reinterpret_cast<void***>(pDev);
			// IDirectInputDeviceA::SetCooperativeLevel vtable index 13
			if (devVtbl[13] != reinterpret_cast<void*>(Hook_SetCooperativeLevel))
			{
				DWORD oldProt = 0;
				VirtualProtect(&devVtbl[13], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt);
				g_origSetCoopLevel = reinterpret_cast<PFN_SetCooperativeLevel>(devVtbl[13]);
				devVtbl[13] = reinterpret_cast<void*>(Hook_SetCooperativeLevel);
				VirtualProtect(&devVtbl[13], sizeof(void*), oldProt, &oldProt);
				s_patched = true;
			}
			typedef ULONG(__stdcall* PFN_Release)(void*);
			reinterpret_cast<PFN_Release>(devVtbl[2])(pDev);
		}
		reinterpret_cast<ULONG(__stdcall*)(void*)>(diVtbl[2])(pDI);
	}
}