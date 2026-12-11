#include "DXinit.h"
#include "SpideyDX.h"
#include "dcmodel.h"
#include "PCGfx.h"
#include "DXsound.h"
#include "spool.h"
#include "dcfileio.h"
#include "validate.h"
#include "my_patch.h"
#include "render_backend.h"

#include "my_assert.h"

#include <cstring>
#include <cstdlib>
#include <vector>
#include <unordered_set>
#include <algorithm>

#include "DisplayConfig.h"

#ifndef DS_INCOMPLETE
#define DS_INCOMPLETE MAKE_HRESULT(0, 0x878, 20) // 0x08780014
#endif

// @Ok
EXPORT SPushOffset *gPushOffsetAddr;
// @Ok
EXPORT i32 gPushOffsetOne;

EXPORT int gResolutionX;
EXPORT int gResolutionY;

u32 g_LastMovieBlitW = 0;
u32 g_LastMovieBlitH = 0;
bool g_suppressInvalidate = false;

i32 gLowGraphics;
EXPORT void* gLowGraphicsRelated;

u32 gColorCount;

EXPORT HWND gDxHwnd;
i32 gDxOptionRelated;

EXPORT LPDIRECTDRAWSURFACE7 pDDS;

LPDIRECTINPUT8 gDirectInputRelated;
LPDIRECTSOUND8 g_pDS;

EXPORT DSCAPS gDsCaps;

// @Ok
EXPORT DXVideoModeContext gDisplayModeContext;

EXPORT u32 gDisplayDeviceIndex;
EXPORT LPDIRECTDRAW7 lpDD;

EXPORT DWORD gTotalVideoMemory;
LPDIRECTDRAWSURFACE7 g_pDDS_SaveScreen;
LPDIRECTDRAWSURFACE7 g_pDDS_Scene;

EXPORT LPDIRECTDRAWCLIPPER g_pClipper;

EXPORT SVideoMode gVideoModes[6] =
{
	{ 0x200, 0x180, 2 },
	{ 0x280, 0x1E0, 6 },
	{ 0x320, 0x258, 4 },
	{ 0x400, 0x300, 4 },
	{ 0x500, 0x400, 4 },
	{ 1920,  1080,  4 },
};

EXPORT struct tagPOINT Point;
RECT gRect;

EXPORT LPDIRECT3D7 g_D3D7;

LPDIRECT3DDEVICE7 g_D3DDevice7;
D3DDEVICEDESC7 gD3DDevCaps;

#ifdef _WIN32
#define G_DX_OPTION_RELATED (*reinterpret_cast<i32*>(0x006B78F4))
#define G_DISPLAY_MODE_CONTEXT (*reinterpret_cast<DXVideoModeContext*>(0x006B5998))
#define G_DISPLAY_DEVICE_INDEX (*reinterpret_cast<u32*>(0x02E09810))
#define G_LPDD (*reinterpret_cast<LPDIRECTDRAW7*>(0x006B7900))
#define G_TOTAL_VIDEO_MEMORY (*reinterpret_cast<DWORD*>(0x006B78E0))
#define G_DX_RES_X (*reinterpret_cast<u32*>(0x006B78E4))
#define G_DX_RES_Y (*reinterpret_cast<u32*>(0x006B78E8))
#define G_GAME_RES_X (*reinterpret_cast<i32*>(0x00568154))
#define G_GAME_RES_Y (*reinterpret_cast<i32*>(0x00568158))
#define G_COLOR_COUNT (*reinterpret_cast<u32*>(0x006B78EC))
#define G_POINT (*reinterpret_cast<tagPOINT*>(0x006B5950))
#define G_RECT (*reinterpret_cast<RECT*>(0x006B5958))
#define G_PDDS_SAVESCREEN (*reinterpret_cast<LPDIRECTDRAWSURFACE7*>(0x006B7904))
#define G_PDDS_SCENE (*reinterpret_cast<LPDIRECTDRAWSURFACE7*>(0x006B7908))
#define G_PCLIPPER (*reinterpret_cast<LPDIRECTDRAWCLIPPER*>(0x006B7914))
#define G_D3DDEV (*reinterpret_cast<LPDIRECT3DDEVICE7*>(0x006B791C))
#define G_D3D_CAPS (*reinterpret_cast<D3DDEVICEDESC7*>(0x006B5788))
#define G_3D_ACCEL (*reinterpret_cast<u8*>(0x00562D64))
#else
#define G_DX_OPTION_RELATED gDxOptionRelated
#define G_DISPLAY_MODE_CONTEXT gDisplayModeContext
#define G_DISPLAY_DEVICE_INDEX gDisplayDeviceIndex
#define G_LPDD lpDD
#define G_TOTAL_VIDEO_MEMORY gTotalVideoMemory
#define G_DX_RES_X gDxResolutionX
#define G_DX_RES_Y gDxResolutionY
#define G_GAME_RES_X gGameResolutionX
#define G_GAME_RES_Y gGameResolutionY
#define G_COLOR_COUNT gColorCount
#define G_POINT Point
#define G_RECT gRect
#define G_PDDS_SAVESCREEN g_pDDS_SaveScreen
#define G_PDDS_SCENE g_pDDS_Scene
#define G_PCLIPPER g_pClipper
#endif

#ifdef _WIN32
static inline u32 ExtractMaskBits(u32 pixel, u32 mask)
{
	if (!mask) return 255;
	u32 shift = 0;
	u32 m = mask;
	while ((m & 1u) == 0u) { m >>= 1; shift++; }
	u32 bits = 0;
	while (m & 1u) { m >>= 1; bits++; }
	u32 val = (pixel & mask) >> shift;
	u32 maxVal = (1u << bits) - 1u;
	return maxVal ? ((val * 255u + (maxVal >> 1)) / maxVal) : 0;
}

static inline u32 PackMaskBits(u32 val8, u32 mask)
{
	if (!mask) return 0;
	u32 shift = 0;
	u32 m = mask;
	while ((m & 1u) == 0u) { m >>= 1; shift++; }
	u32 bits = 0;
	while (m & 1u) { m >>= 1; bits++; }
	u32 maxVal = (1u << bits) - 1u;
	u32 scaled = (val8 * maxVal + 127u) / 255u;
	return (scaled << shift) & mask;
}

class SoftDDSurface7;
static void DeferDeleteSurface(SoftDDSurface7* s);
static std::unordered_set<const void*> g_liveSurfaces;
bool IsLiveSoftSurface(const void* p) { return g_liveSurfaces.count(p) != 0; }

// ddraw.dll yuklemeden SpideyPC.exe uyumlulugu saglayan saf RAM yuzeyi
class SoftDDSurface7 : public IDirectDrawSurface7
{
public:
	u32 mWidth;
	u32 mHeight;
	u32 mBpp;
	u32 mPitch;
	u32 mCaps;
	DDPIXELFORMAT mPixelFormat;
	bool mHasColorKey;
	DDCOLORKEY mColorKey;
	std::vector<u8> mPixels;
	LONG mRefCount;

	SoftDDSurface7(u32 w, u32 h, u32 bpp, u32 caps = 0, const DDPIXELFORMAT* pf = nullptr)
		: mWidth(w ? w : 640)
		, mHeight(h ? h : 480)
		, mBpp(bpp ? bpp : 16)
		, mCaps(caps ? caps : (DDSCAPS_OFFSCREENPLAIN | DDSCAPS_SYSTEMMEMORY))
		, mHasColorKey(false)
		, mRefCount(1)
	{
		g_liveSurfaces.insert(this);
		std::memset(&mPixelFormat, 0, sizeof(mPixelFormat));
		std::memset(&mColorKey, 0, sizeof(mColorKey));
		mPixelFormat.dwSize = sizeof(DDPIXELFORMAT);

		if (pf && pf->dwRGBBitCount > 0)
		{
			mPixelFormat = *pf;
			mPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
			mBpp = pf->dwRGBBitCount;
		}
		else
		{
			mPixelFormat.dwFlags = DDPF_RGB;
			mPixelFormat.dwRGBBitCount = mBpp;
			if (mBpp == 16)
			{
				mPixelFormat.dwRBitMask = 0xF800;
				mPixelFormat.dwGBitMask = 0x07E0;
				mPixelFormat.dwBBitMask = 0x001F;
			}
			else
			{
				mPixelFormat.dwRBitMask = 0x00FF0000;
				mPixelFormat.dwGBitMask = 0x0000FF00;
				mPixelFormat.dwBBitMask = 0x000000FF;
			}
		}

		u32 bytesPerPixel = (mBpp <= 16) ? 2 : 4;
		mPitch = mWidth * bytesPerPixel;
		mPixels.resize((size_t)mPitch * (size_t)mHeight, 0);
	}

	bool SamePixelFormat(const SoftDDSurface7* other) const
	{
		return mBpp == other->mBpp &&
			mPixelFormat.dwRBitMask == other->mPixelFormat.dwRBitMask &&
			mPixelFormat.dwGBitMask == other->mPixelFormat.dwGBitMask &&
			mPixelFormat.dwBBitMask == other->mPixelFormat.dwBBitMask &&
			mPixelFormat.dwRGBAlphaBitMask == other->mPixelFormat.dwRGBAlphaBitMask;
	}

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** ppv) override
	{
		if (ppv) *ppv = this;
		AddRef();
		return S_OK;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&mRefCount); }
	ULONG STDMETHODCALLTYPE Release() override
	{
		LONG c = InterlockedDecrement(&mRefCount);
		if (c <= 0)
		{
			if ((mCaps & DDSCAPS_TEXTURE) && GetRenderBackend())
				GetRenderBackend()->InvalidateTexture(this);
			DeferDeleteSurface(this);   // keep the memory valid for a while
			return 0;
		}
		return (ULONG)c;
	}

	HRESULT STDMETHODCALLTYPE AddAttachedSurface(LPDIRECTDRAWSURFACE7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE AddOverlayDirtyRect(LPRECT) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE Blt(LPRECT dstRc, LPDIRECTDRAWSURFACE7 srcSurf, LPRECT srcRc, DWORD flags, LPDDBLTFX bltFx) override
	{
		MSG msg;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}

		if ((flags & DDBLT_COLORFILL) && bltFx)
		{
			u32 fill = bltFx->dwFillColor;
			if (mBpp == 16)
			{
				u16 c16 = (u16)(fill & 0xFFFF);
				u16* p = reinterpret_cast<u16*>(mPixels.data());
				size_t count = mPixels.size() / 2;
				for (size_t i = 0; i < count; i++) p[i] = c16;
			}
			else
			{
				u32* p = reinterpret_cast<u32*>(mPixels.data());
				size_t count = mPixels.size() / 4;
				for (size_t i = 0; i < count; i++) p[i] = fill;
			}
			if ((mCaps & DDSCAPS_TEXTURE) && GetRenderBackend())
				GetRenderBackend()->InvalidateTexture(this);
			return DD_OK;
		}

		if (srcSurf)
		{
			auto* other = static_cast<SoftDDSurface7*>(srcSurf);
			if (other->mPixels.empty() || mPixels.empty())
				return DD_OK;

			RECT sRc = srcRc ? *srcRc : RECT{ 0, 0, (LONG)other->mWidth, (LONG)other->mHeight };
			RECT dRc = dstRc ? *dstRc : RECT{ 0, 0, (LONG)mWidth, (LONG)mHeight };

			if (sRc.left < 0) sRc.left = 0;
			if (sRc.top < 0) sRc.top = 0;
			if (sRc.right > (LONG)other->mWidth) sRc.right = (LONG)other->mWidth;
			if (sRc.bottom > (LONG)other->mHeight) sRc.bottom = (LONG)other->mHeight;

			if (dRc.left < 0) dRc.left = 0;
			if (dRc.top < 0) dRc.top = 0;
			if (dRc.right > (LONG)mWidth) dRc.right = (LONG)mWidth;
			if (dRc.bottom > (LONG)mHeight) dRc.bottom = (LONG)mHeight;

			i32 copyW = (std::min)(sRc.right - sRc.left, dRc.right - dRc.left);
			i32 copyH = (std::min)(sRc.bottom - sRc.top, dRc.bottom - dRc.top);
			if (copyW <= 0 || copyH <= 0)
				return DD_OK;

			// Yalnizca ana sahne yuzeyine video kopyalanirken boyut degisimini takip et
			if (this == G_PDDS_SCENE && ((u32)copyW != g_LastMovieBlitW || (u32)copyH != g_LastMovieBlitH))
			{
				std::memset(mPixels.data(), 0, mPixels.size());
				g_LastMovieBlitW = (u32)copyW;
				g_LastMovieBlitH = (u32)copyH;
			}

			if (SamePixelFormat(other))
			{
				u32 bppBytes = (mBpp == 16) ? 2 : 4;
				u32 rowBytes = (u32)copyW * bppBytes;

				for (i32 y = 0; y < copyH; y++)
				{
					u8* dstRow = mPixels.data() + ((dRc.top + y) * mPitch) + (dRc.left * bppBytes);
					const u8* srcRow = other->mPixels.data() + ((sRc.top + y) * other->mPitch) + (sRc.left * bppBytes);
					std::memcpy(dstRow, srcRow, rowBytes);
				}
			}
			else
			{
				// Farkli piksel formatlari arasinda (ornegin RGB565 <-> ARGB1555/ARGB4444) maske donusumu
				u32 dstBppBytes = (mBpp == 16) ? 2 : 4;
				u32 srcBppBytes = (other->mBpp == 16) ? 2 : 4;
				u32 sR = other->mPixelFormat.dwRBitMask ? other->mPixelFormat.dwRBitMask : (other->mBpp == 32 ? 0x00FF0000 : 0x7C00);
				u32 sG = other->mPixelFormat.dwGBitMask ? other->mPixelFormat.dwGBitMask : (other->mBpp == 32 ? 0x0000FF00 : 0x03E0);
				u32 sB = other->mPixelFormat.dwBBitMask ? other->mPixelFormat.dwBBitMask : (other->mBpp == 32 ? 0x000000FF : 0x001F);
				u32 sA = other->mPixelFormat.dwRGBAlphaBitMask;

				u32 dR = mPixelFormat.dwRBitMask ? mPixelFormat.dwRBitMask : (mBpp == 32 ? 0x00FF0000 : 0x7C00);
				u32 dG = mPixelFormat.dwGBitMask ? mPixelFormat.dwGBitMask : (mBpp == 32 ? 0x0000FF00 : 0x03E0);
				u32 dB = mPixelFormat.dwBBitMask ? mPixelFormat.dwBBitMask : (mBpp == 32 ? 0x000000FF : 0x001F);
				u32 dA = mPixelFormat.dwRGBAlphaBitMask;

				for (i32 y = 0; y < copyH; y++)
				{
					u8* dstRow = mPixels.data() + ((dRc.top + y) * mPitch) + (dRc.left * dstBppBytes);
					const u8* srcRow = other->mPixels.data() + ((sRc.top + y) * other->mPitch) + (sRc.left * srcBppBytes);
					for (i32 x = 0; x < copyW; x++)
					{
						u32 sp = (other->mBpp == 16) ? ((const u16*)srcRow)[x] : ((const u32*)srcRow)[x];
						u32 r = ExtractMaskBits(sp, sR);
						u32 g = ExtractMaskBits(sp, sG);
						u32 b = ExtractMaskBits(sp, sB);
						u32 a = sA ? ExtractMaskBits(sp, sA) : 255u;
						u32 dp = PackMaskBits(r, dR) | PackMaskBits(g, dG) | PackMaskBits(b, dB) | PackMaskBits(a, dA);
						if (mBpp == 16)
							((u16*)dstRow)[x] = (u16)dp;
						else
							((u32*)dstRow)[x] = dp;
					}
				}
			}

			if (other->mHasColorKey && !mHasColorKey)
			{
				mHasColorKey = true;
				mColorKey = other->mColorKey;
			}

			if ((mCaps & DDSCAPS_TEXTURE) && GetRenderBackend())
				GetRenderBackend()->InvalidateTexture(this);
		}

		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE BltBatch(LPDDBLTBATCH, DWORD, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE BltFast(DWORD dstX, DWORD dstY, LPDIRECTDRAWSURFACE7 srcSurf, LPRECT srcRc, DWORD) override
	{
		if (!srcSurf) return DD_OK;
		auto* other = static_cast<SoftDDSurface7*>(srcSurf);
		LONG w = srcRc ? (srcRc->right - srcRc->left) : (LONG)other->mWidth;
		LONG h = srcRc ? (srcRc->bottom - srcRc->top) : (LONG)other->mHeight;
		RECT dRc = { (LONG)dstX, (LONG)dstY, (LONG)dstX + w, (LONG)dstY + h };
		return Blt(&dRc, srcSurf, srcRc, 0, nullptr);
	}
	HRESULT STDMETHODCALLTYPE DeleteAttachedSurface(DWORD, LPDIRECTDRAWSURFACE7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE EnumAttachedSurfaces(LPVOID, LPDDENUMSURFACESCALLBACK7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE EnumOverlayZOrders(DWORD, LPVOID, LPDDENUMSURFACESCALLBACK7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE Flip(LPDIRECTDRAWSURFACE7, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetAttachedSurface(LPDDSCAPS2, LPDIRECTDRAWSURFACE7*) override { return DDERR_NOTFOUND; }
	HRESULT STDMETHODCALLTYPE GetBltStatus(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetCaps(LPDDSCAPS2 caps) override
	{
		if (caps)
		{
			std::memset(caps, 0, sizeof(*caps));
			caps->dwCaps = mCaps;
		}
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetClipper(LPDIRECTDRAWCLIPPER*) override { return DDERR_NOCLIPPERATTACHED; }
	HRESULT STDMETHODCALLTYPE GetColorKey(DWORD, LPDDCOLORKEY ck) override
	{
		if (!mHasColorKey) return DDERR_NOCOLORKEY;
		if (ck) *ck = mColorKey;
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetDC(HDC* phdc) override { if (phdc) *phdc = NULL; return DDERR_NODC; }
	HRESULT STDMETHODCALLTYPE GetFlipStatus(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetOverlayPosition(LPLONG, LPLONG) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetPalette(LPDIRECTDRAWPALETTE*) override { return DDERR_NOPALETTEATTACHED; }
	HRESULT STDMETHODCALLTYPE GetPixelFormat(LPDDPIXELFORMAT pf) override
	{
		if (!pf) return DDERR_INVALIDPARAMS;
		*pf = mPixelFormat;
		pf->dwSize = sizeof(*pf);
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetSurfaceDesc(LPDDSURFACEDESC2 desc) override
	{
		if (!desc) return DDERR_INVALIDPARAMS;
		std::memset(desc, 0, sizeof(*desc));
		desc->dwSize = sizeof(*desc);
		desc->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_CAPS;
		desc->dwWidth = mWidth;
		desc->dwHeight = mHeight;
		desc->lPitch = (LONG)mPitch;
		desc->ddsCaps.dwCaps = mCaps;
		GetPixelFormat(&desc->ddpfPixelFormat);
		if (mHasColorKey)
		{
			desc->dwFlags |= DDSD_CKSRCBLT;
			desc->ddckCKSrcBlt = mColorKey;
		}
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE Initialize(LPDIRECTDRAW, LPDDSURFACEDESC2) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE IsLost() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE Lock(LPRECT, LPDDSURFACEDESC2 desc, DWORD, HANDLE) override
	{
		if (!desc) return DDERR_INVALIDPARAMS;
		GetSurfaceDesc(desc);
		desc->dwFlags |= DDSD_LPSURFACE;
		desc->lpSurface = mPixels.data();
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE ReleaseDC(HDC) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE Restore() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetClipper(LPDIRECTDRAWCLIPPER) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetColorKey(DWORD, LPDDCOLORKEY ck) override
	{
		if (ck)
		{
			mHasColorKey = true;
			mColorKey = *ck;
		}
		else
		{
			mHasColorKey = false;
		}
		if ((mCaps & DDSCAPS_TEXTURE) && GetRenderBackend())
			GetRenderBackend()->InvalidateTexture(this);
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE SetOverlayPosition(LONG, LONG) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetPalette(LPDIRECTDRAWPALETTE) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE Unlock(LPRECT) override
	{
		if (!g_suppressInvalidate && (mCaps & DDSCAPS_TEXTURE) && GetRenderBackend())
			GetRenderBackend()->InvalidateTexture(this);
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE UpdateOverlay(LPRECT, LPDIRECTDRAWSURFACE7, LPRECT, DWORD, LPDDOVERLAYFX) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE UpdateOverlayDisplay(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE UpdateOverlayZOrder(DWORD, LPDIRECTDRAWSURFACE7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetDDInterface(LPVOID*) override { return DDERR_UNSUPPORTED; }
	HRESULT STDMETHODCALLTYPE PageLock(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE PageUnlock(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetSurfaceDesc(LPDDSURFACEDESC2, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID, LPVOID, DWORD, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID, LPVOID, LPDWORD) override { return DDERR_NOTFOUND; }
	HRESULT STDMETHODCALLTYPE FreePrivateData(REFGUID) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetUniquenessValue(LPDWORD pVal) override { if (pVal) *pVal = 1; return DD_OK; }
	HRESULT STDMETHODCALLTYPE ChangeUniquenessValue() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetPriority(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetPriority(LPDWORD pVal) override { if (pVal) *pVal = 0; return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetLOD(DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetLOD(LPDWORD pVal) override { if (pVal) *pVal = 0; return DD_OK; }
};

struct DeferredSurf { SoftDDSurface7* s; int frames; };
static std::vector<DeferredSurf> g_deferredSurfs;
static void DeferDeleteSurface(SoftDDSurface7* s) { g_deferredSurfs.push_back({ s, 300 }); }
void FlushDeferredSurfaces()   // call once per frame
{
	for (size_t i = 0; i < g_deferredSurfs.size(); )
	{
		if (--g_deferredSurfs[i].frames <= 0)
		{
			g_liveSurfaces.erase(g_deferredSurfs[i].s);
			delete g_deferredSurfs[i].s;
			g_deferredSurfs[i] = g_deferredSurfs.back(); g_deferredSurfs.pop_back();
		}
		else i++;
	}
}

class SoftDirectDraw7 : public IDirectDraw7
{
public:
	LONG mRefCount = 1;

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void** ppv) override
	{
		if (ppv) *ppv = this;
		AddRef();
		return S_OK;
	}
	ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&mRefCount); }
	ULONG STDMETHODCALLTYPE Release() override
	{
		LONG c = InterlockedDecrement(&mRefCount);
		if (c <= 0) { delete this; return 0; }
		return (ULONG)c;
	}
	HRESULT STDMETHODCALLTYPE Compact() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE CreateClipper(DWORD, LPDIRECTDRAWCLIPPER*, IUnknown*) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE CreatePalette(DWORD, LPPALETTEENTRY, LPDIRECTDRAWPALETTE*, IUnknown*) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE CreateSurface(LPDDSURFACEDESC2 desc, LPDIRECTDRAWSURFACE7* outSurf, IUnknown*) override
	{
		if (!outSurf) return DDERR_INVALIDPARAMS;
		u32 w = (desc && (desc->dwFlags & DDSD_WIDTH) && desc->dwWidth > 0) ? desc->dwWidth : (G_DX_RES_X ? G_DX_RES_X : 640);
		u32 h = (desc && (desc->dwFlags & DDSD_HEIGHT) && desc->dwHeight > 0) ? desc->dwHeight : (G_DX_RES_Y ? G_DX_RES_Y : 480);
		u32 caps = (desc && (desc->dwFlags & DDSD_CAPS)) ? desc->ddsCaps.dwCaps : 0;

		const DDPIXELFORMAT* pf = nullptr;
		u32 bpp = G_COLOR_COUNT ? G_COLOR_COUNT : 16;
		if (desc && (desc->dwFlags & DDSD_PIXELFORMAT) && desc->ddpfPixelFormat.dwRGBBitCount > 0)
		{
			pf = &desc->ddpfPixelFormat;
			bpp = desc->ddpfPixelFormat.dwRGBBitCount;
		}

		*outSurf = new SoftDDSurface7(w, h, bpp, caps, pf);
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE DuplicateSurface(LPDIRECTDRAWSURFACE7, LPDIRECTDRAWSURFACE7*) override { return DDERR_UNSUPPORTED; }
	HRESULT STDMETHODCALLTYPE EnumDisplayModes(DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMMODESCALLBACK2) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE EnumSurfaces(DWORD, LPDDSURFACEDESC2, LPVOID, LPDDENUMSURFACESCALLBACK7) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE FlipToGDISurface() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetCaps(LPDDCAPS hal, LPDDCAPS hel) override
	{
		if (hal) { std::memset(hal, 0, sizeof(*hal)); hal->dwSize = sizeof(*hal); }
		if (hel) { std::memset(hel, 0, sizeof(*hel)); hel->dwSize = sizeof(*hel); }
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetDisplayMode(LPDDSURFACEDESC2 desc) override
	{
		if (!desc) return DDERR_INVALIDPARAMS;
		std::memset(desc, 0, sizeof(*desc));
		desc->dwSize = sizeof(*desc);
		desc->dwWidth = G_DX_RES_X;
		desc->dwHeight = G_DX_RES_Y;
		desc->ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
		desc->ddpfPixelFormat.dwFlags = DDPF_RGB;
		desc->ddpfPixelFormat.dwRGBBitCount = G_COLOR_COUNT;
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetFourCCCodes(LPDWORD num, LPDWORD) override { if (num) *num = 0; return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetGDISurface(LPDIRECTDRAWSURFACE7*) override { return DDERR_NOTFOUND; }
	HRESULT STDMETHODCALLTYPE GetMonitorFrequency(LPDWORD freq) override { if (freq) *freq = 60; return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetScanLine(LPDWORD line) override { if (line) *line = 0; return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetVerticalBlankStatus(LPBOOL status) override { if (status) *status = TRUE; return DD_OK; }
	HRESULT STDMETHODCALLTYPE Initialize(GUID*) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE RestoreDisplayMode() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetCooperativeLevel(HWND, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE SetDisplayMode(DWORD, DWORD, DWORD, DWORD, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE WaitForVerticalBlank(DWORD, HANDLE) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetAvailableVidMem(LPDDSCAPS2, LPDWORD total, LPDWORD freeMem) override
	{
		if (total) *total = 512 * 1024 * 1024;
		if (freeMem) *freeMem = 512 * 1024 * 1024;
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE GetSurfaceFromDC(HDC, LPDIRECTDRAWSURFACE7*) override { return DDERR_NOTFOUND; }
	HRESULT STDMETHODCALLTYPE RestoreAllSurfaces() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE TestCooperativeLevel() override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE GetDeviceIdentifier(LPDDDEVICEIDENTIFIER2 id, DWORD) override
	{
		if (id)
		{
			std::memset(id, 0, sizeof(*id));
			strcpy_s(id->szDescription, "Vulkan Render Backend");
		}
		return DD_OK;
	}
	HRESULT STDMETHODCALLTYPE StartModeTest(LPSIZE, DWORD, DWORD) override { return DD_OK; }
	HRESULT STDMETHODCALLTYPE EvaluateMode(DWORD, DWORD*) override { return DD_OK; }
};
#endif

// @Ok
void gsub_5027A0(void)
{
	if (gLowGraphics)
	{
		if (gLowGraphicsRelated)
		{
			free(gLowGraphicsRelated);
			gLowGraphicsRelated = 0;
		}
	}
}

// @MEDIUMTODO
i32 AUDIOGROUPS_GetGroup(char *)
{
	printf("AUDIOGROUPS_GetGroup(char *)");
	return 0x06042025;
}

// @Ok
void DXINIT_DirectX8(
		HWND hwnd,
		HINSTANCE hInstance,
		u32 a3)
{
	i32 v3 = a3;
	gDxOptionRelated = a3 & 1;
	gDxHwnd = hwnd;

	PreComputeConvertedColors(1.0);
	PCGfx_SetBrightness(gBrightnessRelated);

	if (gLowGraphics)
		v3 &= 0xFFFFFFFD;
	initDirectDraw7(hwnd);

	if (!initDirect3D7(v3))
	{
		i32 v4 = gColorCount;
		shutdownDirect3D7(1);
		gColorCount = 16;
		initDirectDraw7(hwnd);
		initDirect3D7(v3);
		gColorCount = v4;
	}

	if (gLowGraphics || !pDDS)
		v3 &= ~2;

	initDirectSound8(hwnd);
	initDirectInput8(hInstance);

	DXPOLY_Init(v3);
}

// @Ok
// @Matching
void DXINIT_GetCurrentResolution(
		u32 *a1,
		u32 *a2)
{
	*a1 = gDxResolutionX;
	*a2 = gDxResolutionY;
}

// @Ok
// @Matching
u32 DXINIT_GetNextColorDepth(u32 a1)
{
	u32 result = -1;
	u32 secondResult = -1;
#ifdef _WIN32
	for (i32 i = 0; i < gDisplayModeContext.mNumEntries; i++)
	{
		if (gDisplayModeContext.mFlags[i] & 1)
		{
			if (gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount > a1
					&& gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount < result)
			{
				result = gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount;
			}
		}

		if (gDisplayModeContext.mFlags[i] & 1)
		{
			if (gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount < secondResult)
			{
				secondResult = gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount;
			}
		}
	}
#endif

	if (result == -1)
	{
		result = secondResult;
	}

	if (result == -1)
	{
		result = 0;
	}

	return result;
}

// @NotOk
// @Validate: asm not matching and code not tested
u8 DXINIT_GetNextResolution(
		u32 *a1,
		u32 *a2,
		u32 a3,
		i32 a4,
		bool a5)
{
	i32 v17;
	u32 v11 = -1;
	u32 v12 = -1;
	u8 v13 = 0;
#ifdef _WIN32
	DDSURFACEDESC2* pSurface = gDisplayModeContext.mSurfaces;
	i32 i;
	for (i = 0; i < gDisplayModeContext.mNumEntries; i++)
	{
		if (a4)
		{
			if ((gDisplayModeContext.mFlags[i] & 2) == 0)
			{
				continue;
			}
		}
		else if ((gDisplayModeContext.mFlags[i] & 4) == 0)
		{
			continue;
		}

		if (pSurface[i].ddpfPixelFormat.dwRGBBitCount == a3)
		{
			if (DXINIT_ZBufSupported(a3))
			{
				DWORD dwWidth = pSurface[i].dwWidth;
				v17 = 0;
				if (dwWidth >= *a1)
				{
					if (dwWidth == *a1)
					{
						if (pSurface[i].dwHeight == *a2)
						{
							if (a5)
							{
								return 1;
							}
						}
					}
					else if (dwWidth >= *a1)
					{
						if (dwWidth <= v11)
						{
							DWORD dwHeight = pSurface[i].dwHeight;
							if (dwHeight > *a2 && dwHeight < v12)
							{
								v17 = 1;
							}
						}
						else
						{
							if (dwWidth > *a1 || pSurface[i].dwHeight > *a2)
							{
								v17 = 1;
							}
						}

						if (v17)
						{
							v11 = pSurface[i].dwWidth;
							v12 = pSurface[i].dwHeight;
							v13 = 1;
						}
					}
				}
			}
		}
	}

	if (v13)
	{
		*a1 = v11;
		*a2 = v12;
	}
#endif
	return v13;
}

// @Ok
// @Matching
u32 DXINIT_GetPrevColorDepth(u32 a1)
{
	u32 v1 = 0;
	u32 v2 = 0;

#ifdef _WIN32
	for (i32 i = 0; i < gDisplayModeContext.mNumEntries; i++)
	{
		if (gDisplayModeContext.mFlags[i] & 1)
		{
			if (gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount < a1
					&& gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount > v1)
			{
				v1 = gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount;
			}
		}

		if (gDisplayModeContext.mFlags[i] & 1)
		{
			if (gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount > v2)
			{
				v2 = gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount;
			}
		}
	}
#endif

	if (!v1)
	{
		v1 = v2;
	}

	return v1;
}

// @Ok
// @AlmostMatching: the original materializes the height compare with setb and moves
// the equal-width block past the loop end, ours folds it into plain branches
u8 DXINIT_GetPrevResolution(
		u32 *a1,
		u32 *a2,
		u32 a3,
		i32 a4,
		bool a5)
{
	u32 v11 = 0;
	u32 v12 = 0;
	u8 v13 = 0;
#ifdef _WIN32
	DDSURFACEDESC2* pSurface = gDisplayModeContext.mSurfaces;

	for (i32 i = 0; i < gDisplayModeContext.mNumEntries; i++)
	{
		u8 flags = gDisplayModeContext.mFlags[i];

		if (a4)
		{
			if ((flags & 2) == 0)
			{
				continue;
			}
		}
		else if ((flags & 4) == 0)
		{
			continue;
		}

		if (pSurface[i].ddpfPixelFormat.dwRGBBitCount != a3)
		{
			continue;
		}

		if (!DXINIT_ZBufSupported(a3))
		{
			continue;
		}

		DWORD dwWidth = pSurface[i].dwWidth;
		if (dwWidth > *a1)
		{
			continue;
		}

		if (dwWidth == *a1)
		{
			if (pSurface[i].dwHeight == *a2)
			{
				if (a5)
				{
					return 1;
				}

				continue;
			}
		}

		if (dwWidth < v11)
		{
			continue;
		}

		if (dwWidth > v11)
		{
			if (dwWidth == *a1)
			{
				u8 smaller = pSurface[i].dwHeight < *a2;
				if (!smaller)
				{
					continue;
				}
			}
		}
		else
		{
			DWORD dwHeight = pSurface[i].dwHeight;

			if (dwHeight >= *a2)
			{
				continue;
			}

			if (dwHeight <= v12)
			{
				continue;
			}
		}

		v11 = dwWidth;
		v12 = pSurface[i].dwHeight;
		v13 = 1;
	}

	if (v13)
	{
		*a1 = v11;
		*a2 = v12;
	}
#endif
	return v13;
}

// @Ok
void DXINIT_SetDisplayOptions(u32 width, u32 height, u32 bpp, i32, i32)
{
#ifdef _WIN32
	if (width > 0 && height > 0)
	{
		G_DX_RES_X = width;
		G_DX_RES_Y = height;
		G_GAME_RES_X = width;
		G_GAME_RES_Y = height;
	}
	if (bpp > 0)
	{
		G_COLOR_COUNT = bpp;
	}

	HWND hwnd = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hwnd) hwnd = gDxHwnd;
	if (hwnd)
	{
		ApplyDisplayMode(hwnd, gDisplayMode, G_DX_RES_X, G_DX_RES_Y);
	}
#endif
}

// @Ok
INLINE void DXINIT_ShutDown(void)
{
	gsub_5027A0();
	shutdownDirect3D7(1);
	shutdownDirectSound8();
	shutdownDirectInput8();
}

// @NotOk
// @Validate: when done
INLINE u8 DXINIT_ZBufSupported(u32 a1)
{
#ifdef _WIN32
	for (i32 i = 0; i < gDisplayModeContext.mNumEntries; i++)
	{
		if (gDisplayModeContext.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount == a1)
		{
			return gDisplayModeContext.mFlags[i] & 1;
		}
	}
#endif

	return 0;
}

// @Ok
// @Matching
void FreePushOffsets(void)
{
	if (gPushOffsetAddr)
	{
		free(gPushOffsetAddr);
	}

	gPushOffsetAddr = 0;
	gPushOffsetOne = 0;
}

// @NotOk
// @Note: looks fine but registers are saved at different places
void LoadPushOffsets(void)
{
	char path[32];

	if (gPushOffsetAddr)
	{
		free(gPushOffsetAddr);
		gPushOffsetAddr = 0;
		gPushOffsetOne = 0;
	}

	sprintf(path, "offsets\\%s.off", PSXRegion[gSpoolCurrentOpenSpot].Filename);

	i32 fileSize = FileIO_Open(path);
	if (fileSize)
	{
		void *fileBuf = malloc(fileSize);

		if (fileBuf)
		{
			FileIO_Load(fileBuf);

			char *v15 = getNextNumber(static_cast<char*>(fileBuf), &gPushOffsetOne);

			gPushOffsetAddr = static_cast<SPushOffset*>(
					malloc(sizeof(SPushOffset) * gPushOffsetOne));

			if (gPushOffsetAddr)
			{
				for (i32 i = 0; i < gPushOffsetOne; i++)
				{
					char *v19 = getNextNumber(v15, &gPushOffsetAddr[i].field_0);

					i32 v22, v21;
					char *v20 = getNextNumber(v19, &v22);
					v15 = getNextNumber(v20, &v21);

					gPushOffsetAddr[i].field_6 = v22;
					gPushOffsetAddr[i].field_4 = v21;
				}
			}
		}
		else
		{
			DXERR_printf("Out of memory loading: %s [%i entries]\r\n", path, gPushOffsetOne);
			gPushOffsetOne = 0;
		}

		free(fileBuf);
	}
}

// @Ok
// @Matching
BOOL WINAPI MyDDEnumCallback(
		GUID* pGUID,
		LPSTR pDescription,
		LPSTR,
		LPVOID pUnkContext,
		HMONITOR)
{
	DXContext* pContext = reinterpret_cast<DXContext*>(pUnkContext);
	if (pContext->mNumEntries < 8)
	{
		DXContextEntry* pEntry = &pContext->mEntry[pContext->mNumEntries];
		if (pGUID)
		{
			pEntry->mGUID = *pGUID;
		}
		else
		{
			memset(&pEntry->mGUID, 0, sizeof(pEntry->mGUID));
		}

		pEntry->pDescription = static_cast<char*>(malloc(strlen(pDescription) + 1));
		strcpy(pEntry->pDescription, pDescription);
		DXERR_printf("Got DD Device: %s\n", pEntry->pDescription);

		pContext->mNumEntries++;
		return TRUE;
	}

	return FALSE;
}

// @Ok
// @Matching
HRESULT WINAPI MyD3DEnumCallback(
		LPSTR pDesc,
		LPSTR,
		LPD3DDEVICEDESC7 a3,
		LPVOID pUnkContext)
{
#ifdef _WIN32
	DXContext* pContext = reinterpret_cast<DXContext*>(pUnkContext);

	if (pContext->mNumEntries < 8)
	{
		DXContextEntry* pEntry = &pContext->mEntry[pContext->mNumEntries];
		memcpy(
				&pEntry->mDeviceDesc,
				a3,
				sizeof(pEntry->mDeviceDesc));

		pEntry->pDescription = static_cast<char*>(malloc(strlen(pDesc) + 1));

		strcpy(pEntry->pDescription, pDesc);
		DXERR_printf("Got D3D Device: %s\n", pEntry->pDescription);
		pContext->mNumEntries++;

		return TRUE;
	}
#endif
	return FALSE;
}

// @Ok
// @Matching
// the two DESTORY strings keep the original game's typo
void displayD3DError(long error, char* file, i32 line)
{
#ifdef _WIN32
	const char* msg;

	switch (error)
	{
	case DDERR_GENERIC: msg = "DDERR_GENERIC"; break;
	case DDERR_UNSUPPORTED: msg = "DDERR_UNSUPPORTED"; break;
	case DDERR_NOTINITIALIZED: msg = "DDERR_NOTINITIALIZED"; break;
	case DDERR_INVALIDPARAMS: msg = "DDERR_INVALIDPARAMS"; break;
	case DDERR_OUTOFMEMORY: msg = "DDERR_OUTOFMEMORY"; break;
	case DDERR_ALREADYINITIALIZED: msg = "DDERR_ALREADYINITIALIZED"; break;
	case DDERR_CANNOTATTACHSURFACE: msg = "DDERR_CANNOTATTACHSURFACE"; break;
	case DDERR_CANNOTDETACHSURFACE: msg = "DDERR_CANNOTDETACHSURFACE"; break;
	case DDERR_CURRENTLYNOTAVAIL: msg = "DDERR_CURRENTLYNOTAVAIL"; break;
	case DDERR_EXCEPTION: msg = "DDERR_EXCEPTION"; break;
	case DDERR_HEIGHTALIGN: msg = "DDERR_HEIGHTALIGN"; break;
	case DDERR_INCOMPATIBLEPRIMARY: msg = "DDERR_INCOMPATIBLEPRIMARY"; break;
	case DDERR_INVALIDCAPS: msg = "DDERR_INVALIDCAPS"; break;
	case DDERR_INVALIDCLIPLIST: msg = "DDERR_INVALIDCLIPLIST"; break;
	case DDERR_INVALIDMODE: msg = "DDERR_INVALIDMODE"; break;
	case DDERR_INVALIDOBJECT: msg = "DDERR_INVALIDOBJECT"; break;
	case DDERR_INVALIDPIXELFORMAT: msg = "DDERR_INVALIDPIXELFORMAT"; break;
	case DDERR_INVALIDRECT: msg = "DDERR_INVALIDRECT"; break;
	case DDERR_LOCKEDSURFACES: msg = "DDERR_LOCKEDSURFACES"; break;
	case DDERR_NO3D: msg = "DDERR_NO3D"; break;
	case DDERR_NOALPHAHW: msg = "DDERR_NOALPHAHW"; break;
	case DDERR_NOCLIPLIST: msg = "DDERR_NOCLIPLIST"; break;
	case DDERR_NOCOLORCONVHW: msg = "DDERR_NOCOLORCONVHW"; break;
	case DDERR_NOCOLORKEY: msg = "DDERR_NOCOLORKEY"; break;
	case DDERR_NOCOLORKEYHW: msg = "DDERR_NOCOLORKEYHW"; break;
	case DDERR_NOCOOPERATIVELEVELSET: msg = "DDERR_NOCOOPERATIVELEVELSET"; break;
	case DDERR_NODIRECTDRAWSUPPORT: msg = "DDERR_NODIRECTDRAWSUPPORT"; break;
	case DDERR_NOEXCLUSIVEMODE: msg = "DDERR_NOEXCLUSIVEMODE"; break;
	case DDERR_NOFLIPHW: msg = "DDERR_NOFLIPHW"; break;
	case DDERR_NOGDI: msg = "DDERR_NOGDI"; break;
	case DDERR_NOMIRRORHW: msg = "DDERR_NOMIRRORHW"; break;
	case DDERR_NOOVERLAYHW: msg = "DDERR_NOOVERLAYHW"; break;
	case DDERR_NORASTEROPHW: msg = "DDERR_NORASTEROPHW"; break;
	case DDERR_NOROTATIONHW: msg = "DDERR_NOROTATIONHW"; break;
	case DDERR_NOSTRETCHHW: msg = "DDERR_NOSTRETCHHW"; break;
	case DDERR_NOT4BITCOLOR: msg = "DDERR_NOT4BITCOLOR"; break;
	case DDERR_NOT4BITCOLORINDEX: msg = "DDERR_NOT4BITCOLORINDEX"; break;
	case DDERR_NOT8BITCOLOR: msg = "DDERR_NOT8BITCOLOR"; break;
	case DDERR_NOTEXTUREHW: msg = "DDERR_NOTEXTUREHW"; break;
	case DDERR_NOTFOUND: msg = "DDERR_NOTFOUND"; break;
	case DDERR_NOVSYNCHW: msg = "DDERR_NOVSYNCHW"; break;
	case DDERR_NOZBUFFERHW: msg = "DDERR_NOZBUFFERHW"; break;
	case DDERR_NOZOVERLAYHW: msg = "DDERR_NOZOVERLAYHW"; break;
	case DDERR_OVERLAPPINGRECTS: msg = "DDERR_OVERLAPPINGRECTS"; break;
	case DDERR_OUTOFCAPS: msg = "DDERR_OUTOFCAPS"; break;
	case DDERR_BLTFASTCANTCLIP: msg = "DDERR_BLTFASTCANTCLIP"; break;
	case DDERR_CANTLOCKSURFACE: msg = "DDERR_CANTLOCKSURFACE"; break;
	case DDERR_CLIPPERISUSINGHWND: msg = "DDERR_CLIPPERISUSINGHWND"; break;
	case DDERR_COLORKEYNOTSET: msg = "DDERR_COLORKEYNOTSET"; break;
	case DDERR_DIRECTDRAWALREADYCREATED: msg = "DDERR_DIRECTDRAWALREADYCREATED"; break;
	case DDERR_EXCLUSIVEMODEALREADYSET: msg = "DDERR_EXCLUSIVEMODEALREADYSET"; break;
	case DDERR_HWNDALREADYSET: msg = "DDERR_HWNDALREADYSET"; break;
	case DDERR_HWNDSUBCLASSED: msg = "DDERR_HWNDSUBCLASSED"; break;
	case DDERR_INVALIDDIRECTDRAWGUID: msg = "DDERR_INVALIDDIRECTDRAWGUID"; break;
	case DDERR_INVALIDPOSITION: msg = "DDERR_INVALIDPOSITION"; break;
	case DDERR_INVALIDSTREAM: msg = "DDERR_INVALIDSTREAM"; break;
	case DDERR_NOBLTHW: msg = "DDERR_NOBLTHW"; break;
	case DDERR_NOCLIPPERATTACHED: msg = "DDERR_NOCLIPPERATTACHED"; break;
	case DDERR_NODDROPSHW: msg = "DDERR_NODDROPSHW"; break;
	case DDERR_NODIRECTDRAWHW: msg = "DDERR_NODIRECTDRAWHW"; break;
	case DDERR_NOEMULATION: msg = "DDERR_NOEMULATION"; break;
	case DDERR_NOHWND: msg = "DDERR_NOHWND"; break;
	case DDERR_NOOVERLAYDEST: msg = "DDERR_NOOVERLAYDEST"; break;
	case DDERR_NOPALETTEATTACHED: msg = "DDERR_NOPALETTEATTACHED"; break;
	case DDERR_NOPALETTEHW: msg = "DDERR_NOPALETTEHW"; break;
	case DDERR_NOTAOVERLAYSURFACE: msg = "DDERR_NOTAOVERLAYSURFACE"; break;
	case DDERR_NOTFLIPPABLE: msg = "DDERR_NOTFLIPPABLE"; break;
	case DDERR_OUTOFVIDEOMEMORY: msg = "DDERR_OUTOFVIDEOMEMORY"; break;
	case DDERR_OVERLAYCANTCLIP: msg = "DDERR_OVERLAYCANTCLIP"; break;
	case DDERR_OVERLAYCOLORKEYONLYONEACTIVE: msg = "DDERR_OVERLAYCOLORKEYONLYONEACTIVE"; break;
	case DDERR_OVERLAYNOTVISIBLE: msg = "DDERR_OVERLAYNOTVISIBLE"; break;
	case DDERR_PALETTEBUSY: msg = "DDERR_PALETTEBUSY"; break;
	case DDERR_PRIMARYSURFACEALREADYEXISTS: msg = "DDERR_PRIMARYSURFACEALREADYEXISTS"; break;
	case DDERR_REGIONTOOSMALL: msg = "DDERR_REGIONTOOSMALL"; break;
	case DDERR_SURFACEALREADYATTACHED: msg = "DDERR_SURFACEALREADYATTACHED"; break;
	case DDERR_SURFACEALREADYDEPENDENT: msg = "DDERR_SURFACEALREADYDEPENDENT"; break;
	case DDERR_SURFACEBUSY: msg = "DDERR_SURFACEBUSY"; break;
	case DDERR_SURFACEISOBSCURED: msg = "DDERR_SURFACEISOBSCURED"; break;
	case DDERR_SURFACELOST: msg = "DDERR_SURFACELOST"; break;
	case DDERR_SURFACENOTATTACHED: msg = "DDERR_SURFACENOTATTACHED"; break;
	case DDERR_TOOBIGHEIGHT: msg = "DDERR_TOOBIGHEIGHT"; break;
	case DDERR_TOOBIGSIZE: msg = "DDERR_TOOBIGSIZE"; break;
	case DDERR_TOOBIGWIDTH: msg = "DDERR_TOOBIGWIDTH"; break;
	case DDERR_UNSUPPORTEDFORMAT: msg = "DDERR_UNSUPPORTEDFORMAT"; break;
	case DDERR_UNSUPPORTEDMASK: msg = "DDERR_UNSUPPORTEDMASK"; break;
	case DDERR_VERTICALBLANKINPROGRESS: msg = "DDERR_VERTICALBLANKINPROGRESS"; break;
	case DDERR_WASSTILLDRAWING: msg = "DDERR_WASSTILLDRAWING"; break;
	case DDERR_XALIGN: msg = "DDERR_XALIGN"; break;
	case DDERR_CANTDUPLICATE: msg = "DDERR_CANTDUPLICATE"; break;
	case DDERR_CANTCREATEDC: msg = "DDERR_CANTCREATEDC"; break;
	case DDERR_IMPLICITLYCREATED: msg = "DDERR_IMPLICITLYCREATED"; break;
	case DDERR_INVALIDSURFACETYPE: msg = "DDERR_INVALIDSURFACETYPE"; break;
	case DDERR_NODC: msg = "DDERR_NODC"; break;
	case DDERR_NOFOCUSWINDOW: msg = "DDERR_NOFOCUSWINDOW"; break;
	case DDERR_NOMIPMAPHW: msg = "DDERR_NOMIPMAPHW"; break;
	case DDERR_NOOPTIMIZEHW: msg = "DDERR_NOOPTIMIZEHW"; break;
	case DDERR_NOTLOADED: msg = "DDERR_NOTLOADED"; break;
	case DDERR_NOTLOCKED: msg = "DDERR_NOTLOCKED"; break;
	case DDERR_NOTPALETTIZED: msg = "DDERR_NOTPALETTIZED"; break;
	case DDERR_UNSUPPORTEDMODE: msg = "DDERR_UNSUPPORTEDMODE"; break;
	case DDERR_WRONGMODE: msg = "DDERR_WRONGMODE"; break;
	case DDERR_DCALREADYCREATED: msg = "DDERR_DCALREADYCREATED"; break;
	case DDERR_CANTPAGELOCK: msg = "DDERR_CANTPAGELOCK"; break;
	case DDERR_CANTPAGEUNLOCK: msg = "DDERR_CANTPAGEUNLOCK"; break;
	case DDERR_DEVICEDOESNTOWNSURFACE: msg = "DDERR_DEVICEDOESNTOWNSURFACE"; break;
	case DDERR_EXPIRED: msg = "DDERR_EXPIRED"; break;
	case DDERR_MOREDATA: msg = "DDERR_MOREDATA"; break;
	case DDERR_NONONLOCALVIDMEM: msg = "DDERR_NONONLOCALVIDMEM"; break;
	case DDERR_NOTPAGELOCKED: msg = "DDERR_NOTPAGELOCKED"; break;
	case DDERR_VIDEONOTACTIVE: msg = "DDERR_VIDEONOTACTIVE"; break;
	case D3DERR_BADMAJORVERSION: msg = "D3DERR_BADMAJORVERSION"; break;
	case D3DERR_BADMINORVERSION: msg = "D3DERR_BADMINORVERSION"; break;
	case D3DERR_INVALID_DEVICE: msg = "D3DERR_INVALID_DEVICE"; break;
	case D3DERR_INITFAILED: msg = "D3DERR_INITFAILED"; break;
	case D3DERR_DEVICEAGGREGATED: msg = "D3DERR_DEVICEAGGREGATED"; break;
	case D3DERR_TEXTURE_NO_SUPPORT: msg = "D3DERR_TEXTURE_NO_SUPPORT"; break;
	case D3DERR_TEXTURE_CREATE_FAILED: msg = "D3DERR_TEXTURE_CREATE_FAILED"; break;
	case D3DERR_TEXTURE_DESTROY_FAILED: msg = "D3DERR_TEXTURE_DESTROY_FAILED"; break;
	case D3DERR_TEXTURE_LOCK_FAILED: msg = "D3DERR_TEXTURE_LOCK_FAILED"; break;
	case D3DERR_TEXTURE_UNLOCK_FAILED: msg = "D3DERR_TEXTURE_UNLOCK_FAILED"; break;
	case D3DERR_TEXTURE_LOAD_FAILED: msg = "D3DERR_TEXTURE_LOAD_FAILED"; break;
	case D3DERR_TEXTURE_SWAP_FAILED: msg = "D3DERR_TEXTURE_SWAP_FAILED"; break;
	case D3DERR_TEXTURE_LOCKED: msg = "D3DERR_TEXTURE_LOCKED"; break;
	case D3DERR_TEXTURE_NOT_LOCKED: msg = "D3DERR_TEXTURE_NOT_LOCKED"; break;
	case D3DERR_TEXTURE_GETSURF_FAILED: msg = "D3DERR_TEXTURE_GETSURF_FAILED"; break;
	case D3DERR_MATRIX_CREATE_FAILED: msg = "D3DERR_MATRIX_CREATE_FAILED"; break;
	case D3DERR_MATRIX_DESTROY_FAILED: msg = "D3DERR_MATRIX_DESTORY_FAILED"; break;
	case D3DERR_MATRIX_SETDATA_FAILED: msg = "D3DERR_MATRIX_SETDATA_FAILED"; break;
	case D3DERR_MATRIX_GETDATA_FAILED: msg = "D3DERR_MATRIX_GETDATA_FAILED"; break;
	case D3DERR_SETVIEWPORTDATA_FAILED: msg = "D3DERR_SETVIEWPORTDATA_FAILED"; break;
	case D3DERR_INVALIDCURRENTVIEWPORT: msg = "D3DERR_INVALIDCURRENTVIEWPORT"; break;
	case D3DERR_INVALIDPRIMITIVETYPE: msg = "D3DERR_INVALIDPRIMITIVETYPE"; break;
	case D3DERR_INVALIDVERTEXTYPE: msg = "D3DERR_INVALIDVERTEXTYPE"; break;
	case D3DERR_TEXTURE_BADSIZE: msg = "D3DERR_TEXTURE_BADSIZE"; break;
	case D3DERR_INVALIDRAMPTEXTURE: msg = "D3DERR_INVALIDRAMPTEXTURE"; break;
	case D3DERR_MATERIAL_CREATE_FAILED: msg = "D3DERR_MATERIAL_CREATE_FAILED"; break;
	case D3DERR_MATERIAL_DESTROY_FAILED: msg = "D3DERR_MATERIAL_DESTORY_FAILED"; break;
	case D3DERR_MATERIAL_SETDATA_FAILED: msg = "D3DERR_MATERIAL_SETDATA_FAILED"; break;
	case D3DERR_MATERIAL_GETDATA_FAILED: msg = "D3DERR_MATERIAL_GETDATA_FAILED"; break;
	case D3DERR_INVALIDPALETTE: msg = "D3DERR_INVALIDPALETTE"; break;
	case D3DERR_ZBUFF_NEEDS_SYSTEMMEMORY: msg = "D3DERR_ZBUFF_NEEDS_SYSTEMMEMORY"; break;
	case D3DERR_ZBUFF_NEEDS_VIDEOMEMORY: msg = "D3DERR_ZBUFF_NEEDS_VIDEOMEMORY"; break;
	case D3DERR_SURFACENOTINVIDMEM: msg = "D3DERR_SURFACENOTINVIDMEM"; break;
	case D3DERR_LIGHT_SET_FAILED: msg = "D3DERR_LIGHT_SET_FAILED"; break;
	case D3DERR_LIGHTHASVIEWPORT: msg = "D3DERR_LIGHTHASVIEWPORT"; break;
	case D3DERR_LIGHTNOTINTHISVIEWPORT: msg = "D3DERR_LIGHTNOTINTHISVIEWPORT"; break;
	case D3DERR_SCENE_IN_SCENE: msg = "D3DERR_SCENE_IN_SCENE"; break;
	case D3DERR_SCENE_NOT_IN_SCENE: msg = "D3DERR_SCENE_NOT_IN_SCENE"; break;
	case D3DERR_SCENE_BEGIN_FAILED: msg = "D3DERR_SCENE_BEGIN_FAILED"; break;
	case D3DERR_SCENE_END_FAILED: msg = "D3DERR_SCENE_END_FAILED"; break;
	case D3DERR_INBEGIN: msg = "D3DERR_INBEGIN"; break;
	case D3DERR_NOTINBEGIN: msg = "D3DERR_NOTINBEGIN"; break;
	case D3DERR_NOVIEWPORTS: msg = "D3DERR_NOVIEWPORTS"; break;
	case D3DERR_VIEWPORTDATANOTSET: msg = "D3DERR_VIEWPORTDATANOTSET"; break;
	case D3DERR_VIEWPORTHASNODEVICE: msg = "D3DERR_VIEWPORTHASNODEVICE"; break;
	case D3DERR_NOCURRENTVIEWPORT: msg = "D3DERR_NOCURRENTVIEWPORT"; break;
	case D3DERR_INVALIDVERTEXFORMAT: msg = "D3DERR_INVALIDVERTEXFORMAT"; break;
	case D3DERR_COLORKEYATTACHED: msg = "D3DERR_COLORKEYATTACHED"; break;
	case D3DERR_VERTEXBUFFEROPTIMIZED: msg = "D3DERR_VERTEXBUFFEROPTIMIZED"; break;
	case D3DERR_VBUF_CREATE_FAILED: msg = "D3DERR_VBUF_CREATE_FAILED"; break;
	case D3DERR_VERTEXBUFFERLOCKED: msg = "D3DERR_VERTEXBUFFERLOCKED"; break;
	case D3DERR_ZBUFFER_NOTPRESENT: msg = "D3DERR_ZBUFFER_NOTPRESENT"; break;
	case D3DERR_STENCILBUFFER_NOTPRESENT: msg = "D3DERR_STENCILBUFFER_NOTPRESENT"; break;
	case D3DERR_WRONGTEXTUREFORMAT: msg = "D3DERR_WRONGTEXTUREFORMAT"; break;
	case D3DERR_UNSUPPORTEDCOLOROPERATION: msg = "D3DERR_UNSUPPORTEDCOLOROPERATION"; break;
	case D3DERR_UNSUPPORTEDCOLORARG: msg = "D3DERR_UNSUPPORTEDCOLORARG"; break;
	case D3DERR_UNSUPPORTEDALPHAOPERATION: msg = "D3DERR_UNSUPPORTEDALPHAOPERATION"; break;
	case D3DERR_UNSUPPORTEDALPHAARG: msg = "D3DERR_UNSUPPORTEDALPHAARG"; break;
	case D3DERR_TOOMANYOPERATIONS: msg = "D3DERR_TOOMANYOPERATIONS"; break;
	case D3DERR_CONFLICTINGTEXTUREFILTER: msg = "D3DERR_CONFLICTINGTEXTUREFILTER"; break;
	case D3DERR_UNSUPPORTEDFACTORVALUE: msg = "D3DERR_UNSUPPORTEDFACTORVALUE"; break;
	case D3DERR_CONFLICTINGRENDERSTATE: msg = "D3DERR_CONFLICTINGRENDERSTATE"; break;
	case D3DERR_UNSUPPORTEDTEXTUREFILTER: msg = "D3DERR_UNSUPPORTEDTEXTUREFILTER"; break;
	case D3DERR_TOOMANYPRIMITIVES: msg = "D3DERR_TOOMANYPRIMITIVES"; break;
	case D3DERR_INVALIDMATRIX: msg = "D3DERR_INVALIDMATRIX"; break;
	case D3DERR_TOOMANYVERTICES: msg = "D3DERR_TOOMANYVERTICES"; break;
	case D3DERR_CONFLICTINGTEXTUREPALETTE: msg = "D3DERR_CONFLICTINGTEXTUREPALETTE"; break;
	default: msg = "Unknown"; break;
	}

	DXERR_printf("D3D Error: [%s], line %d: %s (%08x)\r\n", file, line, msg, error);
#endif
}

// @Ok
// @Matching
void displayDIError(HRESULT error, char* file, i32 line)
{
#ifdef _WIN32
	const char* msg;

	switch (error)
	{
	case DI_OK: msg = "DI_OK: The operation completed successfully. This value is equal to the S_OK standard COM return value."; break;
	case DI_BUFFEROVERFLOW: msg = "DI_BUFFEROVERFLOW or DI_NOEFFECT or DI_NOTATTACHED or DI_PROPNOEFFECT."; break;
	case DI_POLLEDDEVICE: msg = "DI_POLLEDDEVICE: The device is a polled device. As a result, device buffering does not collect any data and event notifications is not signaled until the IDirectInputDevice8::Poll method is called."; break;
	case DI_DOWNLOADSKIPPED: msg = "DI_DOWNLOADSKIPPED: The parameters of the effect were successfully updated, but the effect could not be downloaded because the associated device was not acquired in exclusive mode."; break;
	case DI_EFFECTRESTARTED: msg = "DI_EFFECTRESTARTED: The effect was stopped, the parameters were updated, and the effect was restarted."; break;
	case DI_TRUNCATED: msg = "DI_TRUNCATED: The parameters of the effect were successfully updated, but some of them were beyond the capabilities of the device and were truncated to the nearest supported value."; break;
	case DI_SETTINGSNOTSAVED: msg = "DI_SETTINGSNOTSAVED: The action map was applied to the device, but the settings could not be saved."; break;
	case DI_TRUNCATEDANDRESTARTED: msg = "DI_TRUNCATEDANDRESTARTED: Equal to DI_EFFECTRESTARTED | DI_TRUNCATED."; break;
	case DI_WRITEPROTECT: msg = "DI_WRITEPROTECT: A SUCCESS code indicating that settings cannot be modified."; break;
	case E_PENDING: msg = "E_PENDING: Data is not yet available."; break;
	case DIERR_UNSUPPORTED: msg = "DIERR_UNSUPPORTED: The function called is not supported at this time. This value is equal to the E_NOTIMPL standard COM return value."; break;
	case DIERR_NOINTERFACE: msg = "DIERR_NOINTERFACE: The object does not support the specified interface. This value is equal to the E_NOINTERFACE standard COM return value."; break;
	case E_POINTER: msg = "E_POINTER: An invalid pointer, usually NULL, was passed as a parameter."; break;
	case DIERR_GENERIC: msg = "DIERR_GENERIC: An undetermined error occurred inside the DirectInput subsystem. This value is equal to the E_FAIL standard COM return value."; break;
	case DIERR_NOAGGREGATION: msg = "DIERR_NOAGGREGATION: This object does not support aggregation."; break;
	case DIERR_DEVICENOTREG: msg = "DIERR_DEVICENOTREG: The device or device instance is not registered with DirectInput. This value is equal to the REGDB_E_CLASSNOTREG standard COM return value."; break;
	case DIERR_DEVICEFULL: msg = "DIERR_DEVICEFULL: The device is full."; break;
	case DIERR_MOREDATA: msg = "DIERR_MOREDATA: Not all the requested information fit into the buffer."; break;
	case DIERR_NOTDOWNLOADED: msg = "DIERR_NOTDOWNLOADED: The effect is not downloaded."; break;
	case DIERR_HASEFFECTS: msg = "DIERR_HASEFFECTS: The device cannot be reinitialized because effects are attached to it."; break;
	case DIERR_NOTEXCLUSIVEACQUIRED: msg = "DIERR_NOTEXCLUSIVEACQUIRED: The operation cannot be performed unless the device is acquired in DISCL_EXCLUSIVE mode."; break;
	case DIERR_INCOMPLETEEFFECT: msg = "DIERR_INCOMPLETEEFFECT: The effect could not be downloaded because essential information is missing. For example, no axes have been associated with the effect, or no type-specific information has been supplied."; break;
	case DIERR_NOTBUFFERED: msg = "DIERR_NOTBUFFERED: The device is not buffered. Set the DIPROP_BUFFERSIZE property to enable buffering."; break;
	case DIERR_EFFECTPLAYING: msg = "DIERR_EFFECTPLAYING: The parameters were updated in memory but were not downloaded to the device because the device does not support updating an effect while it is still playing."; break;
	case DIERR_UNPLUGGED: msg = "DIERR_UNPLUGGED: The operation could not be completed because the device is not plugged in."; break;
	case DIERR_REPORTFULL: msg = "DIERR_REPORTFULL: More information was requested to be sent than can be sent to the device."; break;
	case DIERR_MAPFILEFAIL: msg = "DIERR_MAPFILEFAIL: An error has occured either reading the vendor-supplied action-mapping file for the device or reading or writing the user configuration mapping file for the device."; break;
	case DIERR_OBJECTNOTFOUND: msg = "DIERR_NOTFOUND or DIERR_OBJECTNOTFOUND: The requested object does not exist."; break;
	case DIERR_OTHERAPPHASPRIO: msg = "DIERR_OTHERAPPHASPRIO or DIERR_READONLY or DIERR_HANDLEEXISTS."; break;
	case E_HANDLE: msg = "E_HANDLE: The HWND parameter is not a valid top-level window that belongs to the process."; break;
	case DIERR_NOTACQUIRED: msg = "DIERR_NOTACQUIRED: The operation cannot be performed unless the device is acquired."; break;
	case DIERR_OUTOFMEMORY: msg = "DIERR_OUTOFMEMORY: The DirectInput subsystem could not allocate sufficient memory to complete the call. This value is equal to the E_OUTOFMEMORY standard COM return value."; break;
	case DIERR_NOTINITIALIZED: msg = "DIERR_NOTINITIALIZED: This object has not been initialized."; break;
	case DIERR_INPUTLOST: msg = "DIERR_INPUTLOST: Access to the input device has been lost. It must be reacquired."; break;
	case DIERR_INVALIDPARAM: msg = "DIERR_INVALIDPARAM: An invalid parameter was passed to the returning function, or the object was not in a state that permitted the function to be called. This value is equal to the E_INVALIDARG standard COM return value."; break;
	case DIERR_BADDRIVERVER: msg = "DIERR_BADDRIVERVER: The object could not be created due to an incompatible driver version or mismatched or incomplete driver components."; break;
	case DIERR_ACQUIRED: msg = "DIERR_ACQUIRED: The operation cannot be performed while the device is acquired."; break;
	case DIERR_OLDDIRECTINPUTVERSION: msg = "DIERR_OLDDIRECTINPUTVERSION: The application requires a newer version of DirectInput."; break;
	case DIERR_BETADIRECTINPUTVERSION: msg = "DIERR_BETADIRECTINPUTVERSION: The application was written for an unsupported prerelease version of DirectInput."; break;
	case DIERR_ALREADYINITIALIZED: msg = "DIERR_ALREADYINITIALIZED: This object is already initialized."; break;
	default: msg = "Unknown"; break;
	}

	DXERR_printf("DI Error: [%s], line %d: %s (%08x)\r\n", file, line, msg, error);
#endif
}

// @Ok
// @Matching
void displayDSError(long error, char* file, i32 line)
{
#ifdef _WIN32
	const char* msg;

	switch (error)
	{
	case DS_OK: msg = "DS_OK: The method succeeded."; break;
	case DS_NO_VIRTUALIZATION: msg = "DS_NO_VIRTUALIZATION: The buffer was created, but another 3-D algorithm was substituted."; break;
	case DS_INCOMPLETE: msg = "DS_INCOMPLETE: The method succeeded, but not all the optional effects were obtained."; break;
	case DSERR_ACCESSDENIED: msg = "DSERR_ACCESSDENIED: The request failed because access was denied."; break;
	case DSERR_ALLOCATED: msg = "DSERR_ALLOCATED: The request failed because resources, such as a priority level, were already in use by another caller."; break;
	case DSERR_ALREADYINITIALIZED: msg = "DSERR_ALREADYINITIALIZED: The object is already initialized."; break;
	case DSERR_BADFORMAT: msg = "DSERR_BADFORMAT: The specified wave format is not supported."; break;
	case DSERR_BUFFERLOST: msg = "DSERR_BUFFERLOST: The buffer memory has been lost and must be restored."; break;
	case DSERR_BUFFERTOOSMALL: msg = "DSERR_BUFFERTOOSMALL: The buffer size is not great enough to enable effects processing."; break;
	case DSERR_CONTROLUNAVAIL: msg = "DSERR_CONTROLUNAVAIL: The buffer control (volume, pan, and so on) requested by the caller is not available."; break;
	case DSERR_DS8_REQUIRED: msg = "DSERR_DS8_REQUIRED: A DirectSound object of class CLSID_DirectSound8 or later is required for the requested functionality. For more information, see IDirectSound8."; break;
	case DSERR_GENERIC: msg = "DSERR_GENERIC: An undetermined error occurred inside the DirectSound subsystem."; break;
	case DSERR_INVALIDCALL: msg = "DSERR_INVALIDCALL: This function is not valid for the current state of this object."; break;
	case DSERR_INVALIDPARAM: msg = "DSERR_INVALIDPARAM: An invalid parameter was passed to the returning function."; break;
	case DSERR_NOAGGREGATION: msg = "DSERR_NOAGGREGATION: The object does not support aggregation."; break;
	case DSERR_NODRIVER: msg = "DSERR_NODRIVER: No sound driver is available for use, or the given GUID is not a valid DirectSound device ID."; break;
	case DSERR_NOINTERFACE: msg = "DSERR_NOINTERFACE: The requested COM interface is not available."; break;
	case DSERR_OBJECTNOTFOUND: msg = "DSERR_OBJECTNOTFOUND: The requested object was not found."; break;
	case DSERR_OTHERAPPHASPRIO: msg = "DSERR_OTHERAPPHASPRIO: Another application has a higher priority level, preventing this call from succeeding."; break;
	case DSERR_OUTOFMEMORY: msg = "DSERR_OUTOFMEMORY: The DirectSound subsystem could not allocate sufficient memory to complete the caller's request."; break;
	case DSERR_PRIOLEVELNEEDED: msg = "DSERR_PRIOLEVELNEEDED: The caller does not have the priority level required for the function to succeed."; break;
	case DSERR_UNINITIALIZED: msg = "DSERR_UNINITIALIZED: The IDirectSound8::Initialize method has not been called or has not been called successfully before other methods were called."; break;
	case DSERR_UNSUPPORTED: msg = "Unknown"; break;
	default: msg = "Unknown"; break;
	}

	DXERR_printf("DS Error: [%s], line %d: %s (%08x)\r\n", file, line, msg, error);
#endif
}

// @Ok
void enumDisplayModes(void)
{
#ifdef _WIN32
	std::memset(&G_DISPLAY_MODE_CONTEXT, 0, sizeof(G_DISPLAY_MODE_CONTEXT));

	DEVMODEA dm;
	std::memset(&dm, 0, sizeof(dm));
	dm.dmSize = sizeof(dm);

	for (DWORD modeIdx = 0; EnumDisplaySettingsA(NULL, modeIdx, &dm); modeIdx++)
	{
		if (dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480)
			continue;

		const u32 bpps[2] = { 16, 32 };
		for (u32 bpp : bpps)
		{
			bool exists = false;
			for (i32 i = 0; i < G_DISPLAY_MODE_CONTEXT.mNumEntries; i++)
			{
				if (G_DISPLAY_MODE_CONTEXT.mSurfaces[i].dwWidth == dm.dmPelsWidth &&
					G_DISPLAY_MODE_CONTEXT.mSurfaces[i].dwHeight == dm.dmPelsHeight &&
					G_DISPLAY_MODE_CONTEXT.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount == bpp)
				{
					exists = true;
					break;
				}
			}

			if (!exists && G_DISPLAY_MODE_CONTEXT.mNumEntries < 64)
			{
				i32 idx = G_DISPLAY_MODE_CONTEXT.mNumEntries++;
				DDSURFACEDESC2& d = G_DISPLAY_MODE_CONTEXT.mSurfaces[idx];
				std::memset(&d, 0, sizeof(d));
				d.dwSize = sizeof(d);
				d.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
				d.dwWidth = dm.dmPelsWidth;
				d.dwHeight = dm.dmPelsHeight;
				d.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
				d.ddpfPixelFormat.dwFlags = DDPF_RGB;
				d.ddpfPixelFormat.dwRGBBitCount = bpp;
				G_DISPLAY_MODE_CONTEXT.mFlags[idx] = 5; // 1 | 4
			}
		}
	}

	// 1920x1080 seceneginin 16-bit ve 32-bit icin her zaman listede olmasini garanti et
	bool has1080_16 = false, has1080_32 = false;
	for (i32 i = 0; i < G_DISPLAY_MODE_CONTEXT.mNumEntries; i++)
	{
		if (G_DISPLAY_MODE_CONTEXT.mSurfaces[i].dwWidth == 1920 &&
			G_DISPLAY_MODE_CONTEXT.mSurfaces[i].dwHeight == 1080)
		{
			if (G_DISPLAY_MODE_CONTEXT.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount == 16) has1080_16 = true;
			if (G_DISPLAY_MODE_CONTEXT.mSurfaces[i].ddpfPixelFormat.dwRGBBitCount == 32) has1080_32 = true;
		}
	}
	auto add1080 = [&](u32 bpp) {
		if (G_DISPLAY_MODE_CONTEXT.mNumEntries >= 64) return;
		i32 idx = G_DISPLAY_MODE_CONTEXT.mNumEntries++;
		DDSURFACEDESC2& d = G_DISPLAY_MODE_CONTEXT.mSurfaces[idx];
		std::memset(&d, 0, sizeof(d));
		d.dwSize = sizeof(d);
		d.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
		d.dwWidth = 1920;
		d.dwHeight = 1080;
		d.ddpfPixelFormat.dwSize = sizeof(DDPIXELFORMAT);
		d.ddpfPixelFormat.dwFlags = DDPF_RGB;
		d.ddpfPixelFormat.dwRGBBitCount = bpp;
		G_DISPLAY_MODE_CONTEXT.mFlags[idx] = 5; // 1 | 4
	};
	if (!has1080_16) add1080(16);
	if (!has1080_32) add1080(32);
#endif
}

// @Ok
// Slightly different register allocation
HRESULT WINAPI enumerateModesCB(LPDDSURFACEDESC2 pDesc, void* pUnkContext)
{
#ifdef _WIN32
	DXVideoModeContext* pContext = reinterpret_cast<DXVideoModeContext*>(pUnkContext);

	if (pContext->mNumEntries < 64)
	{
		LPDDSURFACEDESC2 pCurDesc = &pContext->mSurfaces[pContext->mNumEntries];

		if ((pDesc->ddpfPixelFormat.dwFlags | DDPF_RGB) == 0)
		{
			return TRUE;
		}

		if (pDesc->ddpfPixelFormat.dwRGBBitCount < 16)
			return TRUE;

		for (i32 i = 0; i <= 6; i++)
		{
			if (i == 6)
				return TRUE;

			if (pDesc->dwWidth == gVideoModes[i].dwWidth
					&& pDesc->dwHeight == gVideoModes[i].dwHeight)
			{
				pContext->mFlags[pContext->mNumEntries] |= gVideoModes[i].field_8;
				break;
			}
		}

		memcpy(pCurDesc, pDesc, sizeof(pContext->mSurfaces[pContext->mNumEntries]));
		DXERR_printf(
			"Got Video Mode: %ix%ix%ibpp\n",
				pCurDesc->dwWidth,
				pCurDesc->dwHeight,
				pCurDesc->ddpfPixelFormat.dwRGBBitCount);
		pContext->mFlags[pContext->mNumEntries] |= 1;
		pContext->mNumEntries++;
		return TRUE;
	}
#endif
	return FALSE;
}

// @Ok
// @Matching
HRESULT WINAPI enumerateZBuffersCB(LPDDPIXELFORMAT a1, LPVOID a2)
{
#ifdef _WIN32
	DxZBufferContext* pContext = reinterpret_cast<DxZBufferContext*>(a2);
	if (pContext->mNumEntries < 8)
	{
		if (a1->dwFlags == 1024)
		{
			memcpy(&pContext->mEntry[pContext->mNumEntries], a1, sizeof(*a1));
			DXERR_printf("Got ZBuffer: %i\n", pContext->mEntry[pContext->mNumEntries].dwRGBBitCount);
			pContext->mNumEntries++;
		}
		return TRUE;
	}
#endif
	return FALSE;
}

// @Ok
// @Note: windows and powerpc versions are diff
INLINE char* getNextNumber(
		char *a1,
		i32 *a2)
{
	while (*a1 <= ' ')
	{
		a1++;
	}

	char *start = a1;

	for (char cur = *a1; cur > ' '; a1++)
	{
		DoAssert(cur >= '0' && cur <= '9', "found non-digit when reading a decimal number!");
		cur = a1[1];
	}

	char bkup = *a1;
	*a1 = 0;
	*a2 = strtol(start, 0, 10);
	*a1 = bkup;

	return a1;
}

#ifdef _WIN32
static HRESULT WINAPI DummyEnumTextureFormats(void*, LPD3DENUMPIXELFORMATSCALLBACK cb, LPVOID ctx)
{
	if (!cb) return DD_OK;
	DDPIXELFORMAT fmts[3] = {};
	// ARGB4444
	fmts[0].dwSize = sizeof(DDPIXELFORMAT);
	fmts[0].dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
	fmts[0].dwRGBBitCount = 16;
	fmts[0].dwRBitMask = 0x0F00;
	fmts[0].dwGBitMask = 0x00F0;
	fmts[0].dwBBitMask = 0x000F;
	fmts[0].dwRGBAlphaBitMask = 0xF000;
	// ARGB1555
	fmts[1].dwSize = sizeof(DDPIXELFORMAT);
	fmts[1].dwFlags = DDPF_RGB | DDPF_ALPHAPIXELS;
	fmts[1].dwRGBBitCount = 16;
	fmts[1].dwRBitMask = 0x7C00;
	fmts[1].dwGBitMask = 0x03E0;
	fmts[1].dwBBitMask = 0x001F;
	fmts[1].dwRGBAlphaBitMask = 0x8000;
	// RGB565
	fmts[2].dwSize = sizeof(DDPIXELFORMAT);
	fmts[2].dwFlags = DDPF_RGB;
	fmts[2].dwRGBBitCount = 16;
	fmts[2].dwRBitMask = 0xF800;
	fmts[2].dwGBitMask = 0x07E0;
	fmts[2].dwBBitMask = 0x001F;
	for (int i = 0; i < 3; i++)
	{
		if (cb(&fmts[i], ctx) == D3DENUMRET_CANCEL) break;
	}
	return DD_OK;
}

static HRESULT __stdcall DummyD3D7_Ok() { return 0; }
static void* g_dummyD3DVtable[32] = {
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyEnumTextureFormats,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
	(void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok, (void*)DummyD3D7_Ok,
};
static void* g_dummyD3DObj = (void*)g_dummyD3DVtable;
#endif

// @Ok
u8 initDirect3D7(u32 a1)
{
#ifdef _WIN32
	HWND hwnd = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hwnd) hwnd = gDxHwnd;
	if (!GetRenderBackend()->Init(hwnd, G_DX_RES_X, G_DX_RES_Y))
		return 0;

	G_3D_ACCEL = 1;
	*reinterpret_cast<i32*>(0x006B78F8) = 0; // gLowGraphics = 0
	memset(&G_D3D_CAPS, 0, sizeof(G_D3D_CAPS));
	G_D3D_CAPS.dwMaxTextureWidth = 4096;
	G_D3D_CAPS.dwMaxTextureHeight = 4096;
	G_D3D_CAPS.dwTextureOpCaps = 0xFFFFFFFF;
	// Also write exact SpideyPC.exe offsets for D3DDEVICEDESC7 + PCTex globals
	*reinterpret_cast<u32*>(0x006B5804) = 4096; // dwMaxTextureWidth
	*reinterpret_cast<u32*>(0x006B5808) = 4096; // dwMaxTextureHeight
	*reinterpret_cast<u32*>(0x006B5810) = 0;    // dwMaxTextureAspectRatio
	*reinterpret_cast<u32*>(0x006B57DC) = 0;    // dpcTriCaps.dwTextureCaps
	*reinterpret_cast<u32*>(0x00ADB3A8) = 4096; // G_MAX_TEXTURE_WIDTH
	*reinterpret_cast<u32*>(0x00ADB3AC) = 4096; // G_TEXTURE_HEIGHT
	*reinterpret_cast<u32*>(0x00ADB3B0) = 0;    // G_MAX_TEXTURE_ASPECT_RATIO
	G_D3DDEV = reinterpret_cast<LPDIRECT3DDEVICE7>(&g_dummyD3DObj);
#endif

	return 1;
}

// @Ok
void initDirectDraw7(HWND hwnd)
{
#ifdef _WIN32
	G_DX_OPTION_RELATED = 1;

	LoadDisplayConfig();
	G_GAME_RES_X = G_DX_RES_X;
	G_GAME_RES_Y = G_DX_RES_Y;

	DISPLAY_DEVICEA dd;
	std::memset(&dd, 0, sizeof(dd));
	dd.cb = sizeof(dd);
	if (EnumDisplayDevicesA(NULL, 0, &dd, 0))
	{
		DXERR_printf("\t\tVideo Card: %s (Vulkan)\r\n", dd.DeviceString);
	}

	G_TOTAL_VIDEO_MEMORY = 512 * 1024 * 1024;
	G_LPDD = new SoftDirectDraw7();

	enumDisplayModes();

	if (!G_DX_RES_X && !G_DX_RES_Y)
	{
		G_DX_RES_X = 640;
		G_DX_RES_Y = 480;
		G_GAME_RES_X = 640;
		G_GAME_RES_Y = 480;
	}

	if (!G_COLOR_COUNT)
		G_COLOR_COUNT = 16;

	ApplyDisplayMode(hwnd, gDisplayMode, G_DX_RES_X, G_DX_RES_Y);

	MSG msg;
	while (PeekMessageA(&msg, hwnd, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessageA(&msg);
	}

	G_POINT.x = 0;
	G_POINT.y = 0;
	ClientToScreen(hwnd, &G_POINT);

	G_RECT.left = G_POINT.x;
	G_RECT.top = G_POINT.y;
	G_RECT.right = G_DX_RES_X + G_POINT.x;
	G_RECT.bottom = G_DX_RES_Y + G_POINT.y;

	G_PDDS_SAVESCREEN = new SoftDDSurface7(G_DX_RES_X, G_DX_RES_Y, G_COLOR_COUNT);
	G_PDDS_SCENE      = new SoftDDSurface7(G_DX_RES_X, G_DX_RES_Y, G_COLOR_COUNT);

	DDBLTFX v122;
	std::memset(&v122, 0, sizeof(v122));
	v122.dwSize = sizeof(v122);
	v122.dwFillColor = 0xFF000000;

	if (G_PDDS_SCENE)
	{
		G_PDDS_SCENE->Blt(0, 0, 0, DDBLT_WAIT | DDBLT_COLORFILL, &v122);
	}
#endif
}

// @Bogus
void patch_DXinit(void)
{
	// Hook initDirectDraw7, initDirect3D7, shutdownDirect3D7 for Vulkan + windowed mode
	PATCH_PUSH_RET(0x004FEDD0, initDirectDraw7);
	PATCH_PUSH_RET(0x004FE1B0, initDirect3D7);
	PATCH_PUSH_RET(0x004FD850, shutdownDirect3D7);
	PATCH_PUSH_RET(0x004FF710, DXINIT_SetDisplayOptions);

	// Keep gRenderTest bit 0 set so WinMain creates a titled 640x480 window
	// and PCInput uses non-exclusive keyboard/mouse cooperative levels.
	NOP_MEMORY(0x005159DA, 6);
	*reinterpret_cast<i32*>(0x02E0988C) = 1;
}

// @Ok
INLINE void initDirectInput8(HINSTANCE hInstance)
{
}

// @Ok
INLINE void initDirectSound8(HWND hwnd)
{
#ifdef _WIN32
	HRESULT hr = DirectSoundCreate8(
			&DSDEVID_DefaultPlayback,
			&g_pDS,
			0);

	hr = g_pDS->SetCooperativeLevel(hwnd, DSSCL_PRIORITY);
	if (hr)
	{
		DISPLAY_DS_ERROR(hr);
		shutdownDirectSound8();
	}

	memset(&gDsCaps, 0, sizeof(gDsCaps));
	gDsCaps.dwSize = sizeof(gDsCaps);
	hr = g_pDS->GetCaps(&gDsCaps);
	if (hr)
	{
		DISPLAY_DS_ERROR(hr);
		shutdownDirectSound8();
	}

	DXSOUND_Init();
#endif
}

// @MEDIUMTODO
void shutdownDirect3D7(i32)
{
#ifdef _WIN32
	GetRenderBackend()->Shutdown();
	G_D3DDEV = 0;
	if (G_PDDS_SCENE) { G_PDDS_SCENE->Release(); G_PDDS_SCENE = 0; }
	if (G_PDDS_SAVESCREEN) { G_PDDS_SAVESCREEN->Release(); G_PDDS_SAVESCREEN = 0; }
	if (G_LPDD) { G_LPDD->Release(); G_LPDD = 0; }
#endif
}

// @Ok
INLINE void shutdownDirectInput8(void)
{
}

// @Ok
INLINE void shutdownDirectSound8(void)
{
#ifdef _WIN32
	DXSOUND_ShutDown();

	if (g_pDS)
	{
		HRESULT hr = g_pDS->Release();
		DS_ERROR_LOG_AND_QUIT(hr);
		g_pDS = 0;
	}
#endif
}

// @NotOk
// Globals
void DXINIT_GetCurrentResolution(int *x, int *y)
{
	*x = gResolutionX;
	*y = gResolutionY;
}

void validate_DXContext(void)
{
#ifdef _WIN32
	VALIDATE_SIZE(DXContext, 0x804);

	VALIDATE(DXContext, mNumEntries, 0x0);
	VALIDATE(DXContext, mEntry, 0x4);
#endif
}

void validate_DXContextEntry(void)
{
#ifdef _WIN32
	VALIDATE_SIZE(DXContextEntry, 0x100);

	VALIDATE(DXContextEntry, mGUID, 0x0);
	VALIDATE(DXContextEntry, mDeviceDesc, 0x10);
	VALIDATE(DXContextEntry, pDescription, 0xFC);
#endif
}

void validate_SVideoMode(void)
{
	VALIDATE_SIZE(SVideoMode, 0xC);

	VALIDATE(SVideoMode, dwWidth, 0x0);
	VALIDATE(SVideoMode, dwHeight, 0x4);
	VALIDATE(SVideoMode, field_8, 0x8);
}

void validate_DXVideoModeContext(void)
{
#ifdef _WIN32
	VALIDATE_SIZE(gDisplayModeContext, 8004);
	VALIDATE_SIZE(DXVideoModeContext, 0x1F44);

	VALIDATE(DXVideoModeContext, mNumEntries, 0x0);
	VALIDATE(DXVideoModeContext, mSurfaces, 0x4);
	VALIDATE(DXVideoModeContext, mFlags, 0x1F04);

	VALIDATE_SIZE(DDSURFACEDESC2, 0x7C);
	VALIDATE(DDSURFACEDESC2, dwDepth, 0x14);
	VALIDATE(DDSURFACEDESC2, ddpfPixelFormat.dwRGBBitCount, 0x54);
	VALIDATE(DDSURFACEDESC2, lpSurface, 0x24);
#endif
}

void validate_DxZBufferContext(void)
{
#ifdef _WIN32
	VALIDATE_SIZE(DxZBufferContext, 0x104);
	VALIDATE(DxZBufferContext, mNumEntries, 0x0);
	VALIDATE(DxZBufferContext, mEntry, 0x4);
#endif
}

void validate_SPushOffset(void)
{
	VALIDATE_SIZE(SPushOffset, 0x8);

	VALIDATE(SPushOffset, field_0, 0x0);
	VALIDATE(SPushOffset, field_4, 0x4);
	VALIDATE(SPushOffset, field_6, 0x6);
}