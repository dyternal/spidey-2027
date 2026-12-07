#pragma once

#include "my_types.h"
#include "non_win32.h"

struct DXPOLY;

class IRenderBackend
{
public:
	virtual ~IRenderBackend() {}

	virtual bool Init(HWND hwnd, u32 width, u32 height) = 0;
	virtual void Shutdown() = 0;
	virtual void Resize(u32 width, u32 height) = 0;

	virtual void BeginScene(u32 clearColor, f32 clearDepth, bool clearZ) = 0;
	virtual void EndScene(DXPOLY** sceneBuffer, i32 numBuckets, i32 hudOffset, bool zEnabled) = 0;
	virtual void Flip(void* fallbackSceneSurface) = 0;

	virtual void SetDepthCompare(u32 d3dCmp) = 0;
	virtual void SetDepthWriting(bool enabled) = 0;
	virtual void InvalidateTexture(void* surfaceKey) = 0;
	virtual void ClearTextures() = 0;
};

IRenderBackend* GetRenderBackend();
