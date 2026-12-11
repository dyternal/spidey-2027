#pragma once

#include "render_backend.h"
#include "vk_mini.h"
#include <unordered_map>
#include <vector>

struct VkVertex
{
	f32 sx, sy, sz, rhw;
	u32 color;
	f32 u, v;
};

struct VkTexEntry
{
	VkImage image;
	VkDeviceMemory memory;
	VkImageView view;
	VkDescriptorSet descSets[8];
	u32 width;
	u32 height;
	bool hasColorKey;
};

struct DrawBatch
{
	u32 firstVertex;
	u32 vertexCount;
	u32 pipeKey;
	VkTexEntry* tex;
	u32 samplerIdx;
	f32 alphaTest;
};

class VulkanBackend : public IRenderBackend
{
public:
	VulkanBackend();
	~VulkanBackend() override;

	bool Init(HWND hwnd, u32 width, u32 height) override;
	void Shutdown() override;
	void Resize(u32 width, u32 height) override;

	void BeginScene(u32 clearColor, f32 clearDepth, bool clearZ) override;
	void EndScene(DXPOLY** sceneBuffer, i32 numBuckets, i32 hudOffset, bool zEnabled) override;
	void Flip(void* fallbackSceneSurface) override;

	void SetDepthCompare(u32 d3dCmp) override;
	void SetDepthWriting(bool enabled) override;
	void InvalidateTexture(void* surfaceKey) override;
	void ClearTextures() override;

private:
	static const u32 MAX_FRAMES = 2;
	static const u32 MAX_VERTICES = 262144;

	bool LoadVulkan();
	bool CreateSwapchain(u32 width, u32 height);
	void DestroySwapchain();
	void RecreateSwapchain();
	bool CreateRenderPass();
	bool CreateDescriptorAndPipelineLayout();
	bool CreateShaders();
	bool CreateSyncAndCommandBuffers();
	bool CreateVertexBuffers();
	bool CreateBuiltinTextures();
	void CreateSamplers();

	u32 FindMemoryType(u32 typeFilter, VkFlags props);
	bool CreateBuffer(VkDeviceSize size, VkFlags usage, VkFlags props, VkBuffer& buf, VkDeviceMemory& mem);
	bool CreateImage2D(u32 w, u32 h, int format, VkFlags usage, VkImage& img, VkDeviceMemory& mem);
	VkImageView CreateImageView2D(VkImage img, int format, VkFlags aspect);
	bool UploadRGBA8(VkImage img, u32 w, u32 h, const u8* rgba);

	VkTexEntry* GetOrCreateTexture(void* surfaceKey);
	VkDescriptorSet GetDescriptorSet(VkTexEntry* tex, u32 samplerIdx);
	VkPipeline GetOrCreatePipeline(u32 blendMode, bool zTest, bool zWrite, u32 cmpOp);
	void AppendSpideyUI(std::vector<VkVertex>& verts, std::vector<struct DrawBatch>& batches);
	void AppendOverlayText(std::vector<VkVertex>& verts, std::vector<struct DrawBatch>& batches);
	void PresentFrame(const std::vector<VkVertex>& verts, const std::vector<struct DrawBatch>& batches,
		u32 clearColor, f32 clearDepth, bool clearZ);

	HWND m_hwnd;
	u32 m_width;
	u32 m_height;
	bool m_initialized;
	bool m_sceneRenderedThisFrame;

	u32 m_clearColor;
	f32 m_clearDepth;
	bool m_clearZ;
	u32 m_depthCompare;
	bool m_depthWrite;

	HMODULE m_vkModule;
	VkInstance m_instance;
	VkPhysicalDevice m_physDevice;
	VkDevice m_device;
	VkQueue m_queue;
	uint32_t m_queueFamily;
	VkSurfaceKHR m_surface;

	VkSwapchainKHR m_swapchain;
	int m_swapFormat;
	VkExtent2D m_swapExtent;
	std::vector<VkImage> m_swapImages;
	std::vector<VkImageView> m_swapViews;
	std::vector<VkFramebuffer> m_framebuffers;

	int m_depthFormat;
	VkImage m_depthImage;
	VkDeviceMemory m_depthMem;
	VkImageView m_depthView;

	VkRenderPass m_renderPass;
	VkShaderModule m_vsModule;
	VkShaderModule m_fsModule;
	VkDescriptorSetLayout m_descLayout;
	VkDescriptorPool m_descPool;
	VkPipelineLayout m_pipeLayout;
	VkSampler m_samplers[8];

	VkCommandPool m_cmdPool;
	VkCommandBuffer m_cmdBufs[MAX_FRAMES];
	VkSemaphore m_imgAvail[MAX_FRAMES];
	VkSemaphore m_renderDone[MAX_FRAMES];
	VkFence m_inFlight[MAX_FRAMES];
	u32 m_frameIndex;

	VkBuffer m_vb[MAX_FRAMES];
	VkDeviceMemory m_vbMem[MAX_FRAMES];
	void* m_vbMapped[MAX_FRAMES];

	VkBuffer m_stagingBuf;
	VkDeviceMemory m_stagingMem;
	VkDeviceSize m_stagingSize;

	VkTexEntry m_whiteTex;
	VkTexEntry m_fontTex;
	VkTexEntry m_uiFontNormal;
	VkTexEntry m_uiFontBig;
	VkTexEntry m_movieTex;
	std::unordered_map<void*, VkTexEntry> m_texCache;
	std::unordered_map<u32, VkPipeline> m_pipelines;
	std::vector<VkVertex> m_frameVerts;
	std::vector<DrawBatch> m_frameBatches;
};
