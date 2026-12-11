#include "DXsound.h"
#include "DXinit.h"
#include "SpideyDX.h"
#include "validate.h"
#include "my_patch.h"
#include "render_backend.h"

#include <cstring>

#include <map>
#include <cmath>
struct PolyArgStat { u32 n = 0; i32 minA3 = 0x7FFFFFFF, maxA3 = -0x7FFFFFFF; f32 minA4 = 1e9f, maxA4 = -1e9f; i32 minSlot = 0x7FFFFFFF, maxSlot = -0x7FFFFFFF; };
static std::map<void*, PolyArgStat> g_polyArgs;
bool GetPolyArgStat(void* tex, u32* n, i32* a3min, i32* a3max, f32* a4min, f32* a4max, i32* smin, i32* smax)
{
	auto it = g_polyArgs.find(tex);
	if (it == g_polyArgs.end()) return false;
	const PolyArgStat& s = it->second;
	*n = s.n; *a3min = s.minA3; *a3max = s.maxA3; *a4min = s.minA4; *a4max = s.maxA4; *smin = s.minSlot; *smax = s.maxSlot;
	return true;
}

EXPORT volatile u32 g_dbgDrawPolyCalls = 0;
EXPORT volatile u32 g_dbgBadSlot = 0;
EXPORT volatile i32 g_dbgLastBadSlot = 0;
EXPORT LPDIRECTDRAWSURFACE7 gDDSurface7;
EXPORT bool gTexAlpha = false;
EXPORT u32 dword_6B7A8C;
EXPORT f32 flt_56817C = 10.0f;
EXPORT i32 dword_568184;
EXPORT DXPOLY* gSceneBuffer[0x1001];
EXPORT u8 gInBeginScene;
EXPORT i32 gScreenshotNumber;
EXPORT u32 gCurrentBlendMode;
EXPORT char* gD3DDepthCompareNames[9] =
{
	"",
    "D3DCMP_NEVER",
    "D3DCMP_LESS",
    "D3DCMP_EQUAL",
    "D3DCMP_LESSEQUAL",
    "D3DCMP_GREATER",
    "D3DCMP_NOTEQUAL",
    "D3DCMP_GREATEREQUAL",
    "D3DCMP_ALWAYS",
};

EXPORT D3DVALUE gFlDepthCompare = 1.0f;
EXPORT u32 gDepthCompareIndex;
EXPORT u8 gDepthBuffering;
EXPORT DWORD gMagFilters[2] = { 1, 2 };
EXPORT DWORD gMinFilters[2] = { 1, 2 };

EXPORT u32 gCurrentFilterIndex;

EXPORT bool gDepthWriting;
EXPORT bool gDxPolyRelated;

EXPORT i32 gHudOffset;
EXPORT f32 gFlHudOffset = 1.0f;

EXPORT D3DCOLOR gDxPolyBackgroundColor = 0x0FF000000;
EXPORT u32 gDxOutlineColor = 0x0FF00FF00;

// @Ok
EXPORT LPDIRECTSOUNDBUFFER g_pDSBuffer;

// @Ok
EXPORT IDirectSoundBuffer* gDxSoundBuffers[0x80];

// @Ok
EXPORT SDDXSoundHolder gDxSoundHolder[0x20];

// @Ok
EXPORT LPDIRECTINPUTDEVICE8A g_pKeyboard;

// @Ok
EXPORT LPDIRECTINPUTDEVICE8A g_pMouse;

//@Ok
EXPORT LPDIRECTINPUTDEVICE8A gControllerRelated;

// @Ok
EXPORT LPDIRECTINPUTEFFECT gForceFeedbackRelated;

// @Ok
EXPORT i32 gNumControllerButtons;

// @Ok
EXPORT u8 gKeyState[0x100];

// @Ok
EXPORT u8 gControllerButtonState[0x20];

// @Ok
EXPORT u8 gMouseButtonState[3];

EXPORT char* gDxKeyNames[0x100] = 
{
	"NULL",
	"ESC",
	"1",
	"2",
	"3",
	"4",
	"5",
	"6",
	"7",
	"8",
	"9",
	"0",
	"DASH",
	"EQUAL",
	"BACK",
	"TAB",
	"Q",
	"W",
	"E",
	"R",
	"T",
	"Y",
	"U",
	"I",
	"O",
	"P",
	"LBRACE",
	"RBRACE",
	"RETURN",
	"LCTRL",
	"A",
	"S",
	"D",
	"F",
	"G",
	"H",
	"J",
	"K",
	"L",
	"COLON",
	"QUOTE",
	"TILDE",
	"LSHIFT",
	"BKSLASH",
	"Z",
	"X",
	"C",
	"V",
	"B",
	"N",
	"M",
	"COMMA",
	"PERIOD",
	"SLASH",
	"RSHIFT",
	"STAR",
	"LALT",
	"SPACE",
	"CAPSLOCK",
	"F1",
	"F2",
	"F3",
	"F4",
	"F5",
	"F6",
	"F7",
	"F8",
	"F9",
	"F10",
	"NUMLOCK",
	"SCROLL",
	"PAD7",
	"PAD8",
	"PAD9",
	"PADMINUS",
	"PAD4",
	"PAD5",
	"PAD6",
	"PADPLUS",
	"PAD1",
	"PAD2",
	"PAD3",
	"PAD0",
	"PadDel",
	".54.",
	".55.",
	"OEM_102",
	"F11",
	"F12",
	".59.",
	".5A.",
	".5B.",
	".5C.",
	".5D.",
	".5E.",
	".5F.",
	".60",
	".61.",
	".62.",
	".63.",
	"F13",
	"F14",
	"F15",
	".64.",
	".68",
	".69.",
	".6A.",
	".6B.",
	".6C.",
	".6D.",
	".6E.",
	".6F.",
	"KANA",
	".71.",
	".72.",
	"ABNT_C1",
	".74.",
	".75.",
	".76.",
	".77.",
	".78.",
	".79.",
	"CONVERT",
	".7B.",
	".7C.",
	".7D.",
	"NOCONVERT",
	".7F.",
	".80.",
	".81.",
	".82.",
	"YEN",
	"ABNT_C2",
	".85.",
	".86.",
	".87.",
	".88.",
	".89.",
	".8A.",
	".8B.",
	".8C.",
	"PADEQ",
	".8E.",
	".8F.",
	"PREVTRK",
	"AT",
	"COLON",
	"UNDERLINE",
	"KANJI",
	"STOP",
	"AX",
	".97.",
	".98.",
	"NEXTTRK",
	".9A.",
	".9B.",
	"PADENTR",
	"RCTRL",
	".9E.",
	"MUTE",
	"CALC",
	"PLAYPAUSE",
	".A2.",
	"MEDIASTOP",
	".A4.",
	".A5.",
	".A6.",
	".A7.",
	".A8.",
	".A9.",
	"VOLDOWN",
	".AB.",
	".AC.",
	".AD.",
	".AE.",
	"VOLUMEUP",
	".B0.",
	".B1.",
	"WEBHOME",
	"PADCOMMA",
	".B4.",
	"PADSLASH",
	".B6.",
	"SYSRQ",
	"RALT",
	".B0.",
	".BA.",
	".BB.",
	".BC.",
	".BD.",
	".BE.",
	".BF.",
	".C0.",
	".C1.",
	".C2.",
	".C3.",
	".C4.",
	"PAUSE",
	".C6.",
	"HOME",
	"UP",
	"PGUP",
	".CA.",
	"LEFT",
	".CC.",
	"RIGHT",
	".CE.",
	"END",
	"DOWN",
	"PGDOWN",
	"INS",
	"DEL",
	".D4.",
	".D5.",
	".D6.",
	".D7.",
	".D8.",
	".D9.",
	".DA.",
	"LWIN",
	"RWIN",
	"APPS",
	".DE.",
	"POWER",
	"SLEEP",
	".E1.",
	".E2.",
	".E3.",
	"WAKE",
	"WEBSEARCH",
	"WEBFAV",
	"WEBREF",
	".E8.",
	"WEBSTOP",
	"WEBFWD",
	"WEBBACK",
	"MYCOMPUTER",
	"MAIL",
	"MEDIASLCT",
	".EF.",
	".F0.",
	".F1.",
	".F2.",
	".F3.",
	".F4.",
	".F5.",
	".F6.",
	".F7.",
	".F8.",
	".F9.",
	".FA.",
	".FB.",
	".FC.",
	".FD.",
	".FE.",
	".FF.",
};


// @Ok
EXPORT LPDIRECTINPUT8 g_pDI;

// @Ok
EXPORT HWND gDxInputHwnd;

EXPORT u8 gDxInputRelated;

// @Ok
// @Matching
void DXINPUT_GetKeyName(u8 key, char* dstName)
{
	strcpy(dstName, gDxKeyNames[key]);
}

// @Ok
// @Matching
u8 DXINPUT_GetControllerButtonState(u8 button)
{
	return gControllerButtonState[button];
}

// @Ok
// @Matching
u8 DXINPUT_GetKeyState(u8 key)
{
	return gKeyState[key];
}

// @Ok
// @Matching
u8 DXINPUT_GetMouseButtonState(u8 button)
{
	return gMouseButtonState[button];
}

// @Ok
// @Matching
i32 DXINPUT_GetNumControllerButtons(void)
{
	return gNumControllerButtons;
}

// @Ok
// @Matching
void DXINPUT_Initialize(LPDIRECTINPUT8 a1, HWND a2)
{
	g_pDI = a1;
	gDxInputHwnd = a2;

	g_pKeyboard = 0;
	g_pMouse = 0;
	gControllerRelated = 0;
	gForceFeedbackRelated = 0;
	
	memset(gKeyState, 0, sizeof(gKeyState));
	memset(gMouseButtonState, 0, sizeof(gMouseButtonState));
	memset(gControllerButtonState, 0, sizeof(gControllerButtonState));

	gDxInputRelated = 0;
	gNumControllerButtons = 0;
}

// @MEDIUMTODO
i32 DXINPUT_PollController(i32 *,i32 *,i32 *)
{
    printf("DXINPUT_PollController(i32 *,i32 *,i32 *)");
	return 0x24082024;
}

// @Ok
i32 DXINPUT_PollKeyboard(void)
{
#ifdef _WIN32
	DWORD dwElements = 16;
	DIDEVICEOBJECTDATA didod[16]; 
	memset(didod, 0, sizeof(didod));

	if (!g_pKeyboard)
	{
		return -1;
	}

	if (g_pKeyboard->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), didod, &dwElements, 0) == DIERR_INPUTLOST)
	{
		HRESULT hr = g_pKeyboard->Acquire();
		if (hr == DIERR_OTHERAPPHASPRIO)
		{
			DXERR_printf("Other application has priority when attempting to acquire keyboard\n");
			return -1;
		}

		DI_ERROR_LOG_AND_QUIT(hr);
		if (g_pKeyboard->GetDeviceData(sizeof(DIDEVICEOBJECTDATA), didod, &dwElements, 0) == DIERR_NOTACQUIRED)
		{
			return -1;
		}
	}

	for (i32 i = 0; i < 256; i++)
		gKeyState[i] &= ~0x80u;

	for (DWORD k = 0; k < dwElements; k++)
	{
		if (didod[k].dwData & 0x80)
		{
			gKeyState[didod[k].dwOfs] = -1;
		}
		else
		{
			gKeyState[didod[k].dwOfs] = 0x80;
		}
	}

	return dwElements;
#endif
	return 0;
}

// @MEDIUMTODO
i32 DXINPUT_PollMouse(i32 *,i32 *)
{
    printf("DXINPUT_PollMouse(i32 *,i32 *)");
	return 0x23082024;
}

// @Ok
// @Matching
void DXINPUT_Release(void)
{
#ifdef _WIN32
	if (g_pKeyboard)
	{
		g_pKeyboard->Unacquire();
		g_pKeyboard->Release();
		g_pKeyboard = 0;
	}

	if (g_pMouse)
	{
		g_pMouse->Unacquire();
		g_pMouse->Release();
		g_pMouse = 0;
	}

	if (gControllerRelated)
	{
		gControllerRelated->Unacquire();
		gControllerRelated->Release();
		gControllerRelated = 0;
	}

	if (gForceFeedbackRelated)
	{
		DXINPUT_StopForceFeedbackEffect();
		gForceFeedbackRelated->Release();
		gForceFeedbackRelated = 0;
	}

	g_pDI = 0;
	memset(gKeyState, 0, sizeof(gKeyState));
	memset(gMouseButtonState, 0, sizeof(gMouseButtonState));
	memset(gControllerButtonState, 0, sizeof(gControllerButtonState));

	gDxInputRelated = 0;
	gNumControllerButtons = 0;
#endif
}

// @Ok
// @Matching
void DXINPUT_SetKeyState(u8 key, u8 state)
{
	gKeyState[key] = state;
}

// @Ok
// @Matching
void DXINPUT_SetMouseButtonState(u8 button, u8 state)
{
	gMouseButtonState[button] = state;
}

// @MEDIUMTODO
i32 DXINPUT_SetupController(void)
{
    printf("DXINPUT_SetupController(void)");
	return 0x23082024;
}

// @MEDIUMTODO
i32 DXINPUT_SetupForceFeedbackSineEffect(i32,f32)
{
    printf("DXINPUT_SetupForceFeedbackSineEffect(i32,f32)");
	return 0x24082024;
}

// @Ok
i32 DXINPUT_SetupKeyboard(i32 exclusive, i32 buffered)
{
#ifdef _WIN32
	HRESULT hr = g_pDI->CreateDevice(GUID_SysKeyboard, &g_pKeyboard, NULL);
	DI_ERROR_LOG_AND_QUIT(hr);

	hr = g_pKeyboard->SetCooperativeLevel(gDxInputHwnd,
			exclusive ? 
				DISCL_NOWINKEY | DISCL_FOREGROUND | DISCL_EXCLUSIVE :
				DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	DI_ERROR_LOG_AND_QUIT(hr);

	hr = g_pKeyboard->SetDataFormat(&c_dfDIKeyboard);
	DI_ERROR_LOG_AND_QUIT(hr);

	if (buffered)
	{
		DIPROPDWORD v12;
		v12.diph.dwHeaderSize = 16;
		v12.dwData = 16;
		v12.diph.dwSize = 20;
		v12.diph.dwObj = 0;
		v12.diph.dwHow = 0;

		hr = g_pKeyboard->SetProperty(DIPROP_BUFFERSIZE, &v12.diph);
		DI_ERROR_LOG_AND_QUIT(hr);
	}

	hr = g_pKeyboard->Acquire();
	if (hr == DIERR_OTHERAPPHASPRIO)
	{
		DXERR_printf("Other application has priority when attempting to acquire keyboard\n");
	}
	else
	{
		DI_ERROR_LOG_AND_QUIT(hr);
	}
#endif
	
	return 1;
}

// @Ok
i32 DXINPUT_SetupMouse(i32 exclusive)
{
#ifdef _WIN32
	HRESULT hr = g_pDI->CreateDevice(GUID_SysMouse, &g_pMouse, NULL);
	DI_ERROR_LOG_AND_QUIT(hr);

	DIPROPDWORD v12;
	v12.diph.dwHeaderSize = 16;
	v12.dwData = 16;
	v12.diph.dwSize = 20;
	v12.diph.dwObj = 0;
	v12.diph.dwHow = 0;

	hr = g_pMouse->SetProperty(DIPROP_BUFFERSIZE, &v12.diph);
	DI_ERROR_LOG_AND_QUIT(hr);

	hr = g_pMouse->SetDataFormat(&c_dfDIMouse);
	DI_ERROR_LOG_AND_QUIT(hr);

	hr = g_pMouse->SetCooperativeLevel(gDxInputHwnd,
			exclusive ? 
				DISCL_FOREGROUND | DISCL_EXCLUSIVE :
				DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
	DI_ERROR_LOG_AND_QUIT(hr);

	hr = g_pMouse->Acquire();
	if (hr == DIERR_OTHERAPPHASPRIO)
	{
		DXERR_printf("Other application has priority when attempting to acquire mouse\n");
	}
	else
	{
		DI_ERROR_LOG_AND_QUIT(hr);
	}
#endif
	
	return 1;
}

// @Ok
// @Matching
i32 DXINPUT_StartForceFeedbackEffect(void)
{
#ifdef _WIN32
	if (gDxInputRelated && gControllerRelated && gForceFeedbackRelated)
	{
		gForceFeedbackRelated->Start(1, DIES_NODOWNLOAD);
		return 1;
	}
#endif

	return 0;
}

// @Ok
// @Matching
i32 DXINPUT_StopForceFeedbackEffect(void)
{
#ifdef _WIN32
	if (gDxInputRelated && gControllerRelated && gForceFeedbackRelated)
	{
		gForceFeedbackRelated->Stop();
		return 1;
	}
#endif

	return 0;
}


// @MEDIUMTODO
// low graphics stuff
EXPORT void gsub_514DB0(LPVOID,
			i32,
			i32,
			LONG,
			u32,
			f32,
			i32,
			f32,
			f32)
{
	printf("void gsub_514DB0(LPVOID,");
}

// @Ok
void DXPOLY_BeginScene(void)
{
#ifdef _WIN32
	g_polyArgs.clear();
	DXPOLY** sb = reinterpret_cast<DXPOLY**>(0x006B7AA0);
	u8& inScene = *reinterpret_cast<u8*>(0x006BBAA4);
	print_if_false(inScene == 0, "nested BeginScene() calls!");
	memset(sb, 0, sizeof(DXPOLY*) * 0x1001);
	inScene = 1;
	gInBeginScene = 1;
	g_dbgDrawPolyCalls = 0;
	g_dbgBadSlot = 0;
	GetRenderBackend()->BeginScene(gDxPolyBackgroundColor, gFlDepthCompare, gDxPolyRelated);
#endif
}

// @NotOk
// need the low graphics stuff
void DXPOLY_DrawPoly(DXPOLY* pPoly, i32 a2, i32 a3, f32 a4)
{
#ifdef _WIN32
	DXPOLY** sb = reinterpret_cast<DXPOLY**>(0x006B7AA0);
	u8& inScene = *reinterpret_cast<u8*>(0x006BBAA4);
	if ( !inScene )
		DXERR_printf("drawing outside scene\r\n");
	print_if_false(a2 <= 4096, "Invalid forced slot number!");

	{
		PolyArgStat& s = g_polyArgs[pPoly->field_4];
		s.n++;
		if (a3 < s.minA3) s.minA3 = a3;  if (a3 > s.maxA3) s.maxA3 = a3;
		if (a4 < s.minA4) s.minA4 = a4;  if (a4 > s.maxA4) s.maxA4 = a4;
		if (a2 < s.minSlot) s.minSlot = a2;  if (a2 > s.maxSlot) s.maxSlot = a2;
	}

	if (a2 < 0)
	{
		i32 minBucket = (gHudOffset > 0 && gHudOffset < 4095) ? (gHudOffset + 1) : 1;
		i32 span = 4096 - minBucket;
		// Use the polygon's farthest vertex, like the original caller's v26
		f32 z = 0.0f;
		u32 vc = (u32)pPoly->field_C; if (vc > 64) vc = 64;
		for (u32 k = 0; k < vc; k++)
			if (pPoly->field_10[k].field_8 > z) z = pPoly->field_10[k].field_8;
		if (z > 1.0f) z = 1.0f;
		a2 = minBucket + (i32)(z * (f32)span);
		if (a2 > 4096) a2 = 4096;
	}
	if ((u32)a2 > 4096u)
	{
		g_dbgBadSlot++;
		g_dbgLastBadSlot = a2;
		return;
	}
	pPoly->pNext = sb[a2];
	sb[a2] = pPoly;
	g_dbgDrawPolyCalls++;
#endif
}

// @Ok
void DXPOLY_EnableTexAlpha(bool a1)
{
	gTexAlpha = a1;
}

// @MEDIUMTODO
// low graphics related and uses mmx :O
void gsub_514ED0(void)
{
	printf("void gsub_514ED0(void)");
}

void FlushDeferredSurfaces();

// @Ok
void DXPOLY_EndScene(bool a1)
{
#ifdef _WIN32
	FlushDeferredSurfaces();
	DXPOLY** sb = reinterpret_cast<DXPOLY**>(0x006B7AA0);
	u8& inScene = *reinterpret_cast<u8*>(0x006BBAA4);
	if (inScene)
	{
		inScene = 0;
		gInBeginScene = 0;
		GetRenderBackend()->EndScene(sb, 4096, gHudOffset, gDxPolyRelated);

		if (a1)
		{
			DXPOLY_Flip();
		}
	}
#endif
}

// @Ok
// @Matching
void DXPOLY_Flip(void)
{
#ifdef _WIN32
	void* sceneSurf = *reinterpret_cast<void**>(0x006B7908);
	GetRenderBackend()->Flip(sceneSurf);
#endif
}

EXPORT u8 byte_6B7A80 = 0;

EXPORT f32 gFogStart;
EXPORT f32 gFogEnd;
EXPORT u32 gFogColor;
EXPORT DWORD gAddressU;
EXPORT DWORD gAddressV;

u32 dword_568F98;
u32 dword_568F94;
u32 dword_568F90;
u32 dword_2E096D4;

// @Ok
EXPORT void gsub_515270(void)
{
	dword_568F98 = 0;
	dword_568F94 = 0;
	dword_568F90 = 0;
	dword_2E096D4 = 0;
	gLowGraphicsRelated = 0;
}

// @NotOk
// fix names for enums
void DXPOLY_Init(u32 a1)
{
	if ( gLowGraphics )
		gsub_515270();

	gDxPolyRelated = (a1 & 2) != 0;
	gDepthCompareIndex = 4;
	byte_6B7A80 = 0;
	gDepthBuffering = (a1 & 2) != 0;
	gDepthWriting = (a1 & 2) != 0;
	gTexAlpha = false;
	gCurrentFilterIndex = 1;
	gFogStart = 0.1f;
	gFogEnd = 0.99000001f;
	gFogColor = 0xFFFFFF;
	dword_6B7A8C = 3;
	gAddressU = 3;
	gAddressV = 3;
	gCurrentBlendMode = 0;
	gDDSurface7 = 0;

#ifdef _WIN32
	GetRenderBackend()->SetDepthCompare(gDepthCompareIndex);
	GetRenderBackend()->SetDepthWriting(gDepthWriting);
#endif
}

// @Ok
// @Matching
void DXPOLY_SaveScreen(void)
{
}

// @MEDIUMTODO
void DXPOLY_SaveSurfaceAsBMP(char *,void *,i32,i32,i32,_DDPIXELFORMAT *,bool)
{
    printf("DXPOLY_SaveSurfaceAsBMP(char *,void *,i32,i32,i32,_DDPIXELFORMAT *,bool)");
}

// @Ok
// @Matching
void DXPOLY_SetBackgroundColor(u32 color)
{
	gDxPolyBackgroundColor = color;
}

// @Ok
void DXPOLY_SetBlendMode(u32 a1)
{
	gCurrentBlendMode = (a1 <= 5) ? a1 : 0;
}

// @Ok
// @Matching
void DXPOLY_SetDepthCompare(u32 a1)
{
#ifdef _WIN32
	if (gDxPolyRelated)
	{
		if (!a1)
		{
			gDepthWriting = 0;
			GetRenderBackend()->SetDepthWriting(false);
			return;
		}
		gDepthWriting = 1;
		GetRenderBackend()->SetDepthWriting(true);
		if (a1 != gDepthCompareIndex)
		{
			gDepthCompareIndex = a1;
			GetRenderBackend()->SetDepthCompare(a1);
			if ( a1 == 5 || (gFlDepthCompare = 1.0f, a1 == 7) )
				gFlDepthCompare = 0.0f;
		}
	}
#endif
}

// @Ok
// @Matching
void DXPOLY_SetDepthWriting(bool a1)
{
#ifdef _WIN32
	if (gDxPolyRelated && a1 != gDepthWriting)
	{
		gDepthWriting = a1;
		GetRenderBackend()->SetDepthWriting(a1);
	}
#endif
}

// @Ok
// @Matching
void DXPOLY_SetFilterMode(u32 filterIndex)
{
	gCurrentFilterIndex = filterIndex;
}

// @Ok
// @Matching
void DXPOLY_SetHUDOffset(i32 a1)
{
	gHudOffset = a1;
	f32 v1 = (f32)(4096 - a1);
	gFlHudOffset = v1 / 4096.0f;
}

// @Ok
// @Matching
void DXPOLY_SetOutlineColor(u32 a1)
{
	gDxOutlineColor = a1;
}

// @Ok
// @Matching
void DXPOLY_SetTexture(LPDIRECTDRAWSURFACE7 a1)
{
	gDDSurface7 = a1;
}

void patch_DXPOLY(void)
{
	PATCH_PUSH_RET(0x00502220, DXPOLY_Init);
	PATCH_PUSH_RET(0x005027B0, DXPOLY_BeginScene);
	PATCH_PUSH_RET(0x00502990, DXPOLY_Flip);
	PATCH_PUSH_RET(0x00502A40, DXPOLY_EndScene);
	PATCH_PUSH_RET(0x00502D60, DXPOLY_SetBlendMode);
	PATCH_PUSH_RET(0x00502EC0, DXPOLY_SetFilterMode);
	PATCH_PUSH_RET(0x00502F30, DXPOLY_SetTexture);
	PATCH_PUSH_RET(0x00502F90, DXPOLY_SetBackgroundColor);
	PATCH_PUSH_RET(0x00502FA0, DXPOLY_SetOutlineColor);
	PATCH_PUSH_RET(0x00502FB0, DXPOLY_SetDepthCompare);
	PATCH_PUSH_RET(0x00503070, DXPOLY_SetDepthWriting);
	PATCH_PUSH_RET(0x005030D0, DXPOLY_SetHUDOffset);
	PATCH_PUSH_RET(0x00503100, DXPOLY_DrawPoly);
	PATCH_PUSH_RET(0x005033E0, DXPOLY_SaveScreen);
}

// @Ok
// @Matching
void DXSOUND_Close(i32 a1)
{
#ifdef _WIN32
	if (gDxSoundHolder[a1].pDSB)
	{
		HRESULT hr = gDxSoundHolder[a1].pDSB->Release();

		DS_ERROR_LOG_AND_QUIT(hr);

		gDxSoundHolder[a1].pDSB = 0;
		gDxSoundHolder[a1].mFrequency = 0;
		gDxSoundHolder[a1].field_8 = 0;
		gDxSoundHolder[a1].field_9 = 0;
	}
#endif
}

// @MEDIUMTODO
void DXSOUND_CreateDSBuffer(char *,i32)
{
    printf("DXSOUND_CreateDSBuffer(char *,i32)");
}

// @Ok
// @Matching
void DXSOUND_Init(void)
{
#ifdef _WIN32
	DSBUFFERDESC v6;

	memset(gDxSoundBuffers, 0, sizeof(gDxSoundBuffers));
	memset(gDxSoundHolder, 0, sizeof(gDxSoundHolder));
	memset(&v6, 0, sizeof(v6));

	v6.dwBufferBytes = 0;
	v6.dwSize = sizeof(v6);
	v6.dwFlags = DSBCAPS_CTRLVOLUME | DSBCAPS_PRIMARYBUFFER;

	HRESULT hr = g_pDS->CreateSoundBuffer(&v6, &g_pDSBuffer, 0);
	DS_ERROR_LOG_AND_QUIT(hr);

	hr = g_pDSBuffer->SetVolume(0);
	DS_ERROR_LOG_AND_QUIT(hr);

	hr = g_pDSBuffer->Play(0, 0, 1);
	DS_ERROR_LOG_AND_QUIT(hr);
#endif
}

// @Ok
// @Matching
i32 DXSOUND_IsPlaying(i32 a1)
{
	DWORD v5 = 0;

#ifdef _WIN32

	LPDIRECTSOUNDBUFFER pDSB = gDxSoundHolder[a1].pDSB;
	if (!pDSB)
		return 0;

	if (gDxSoundHolder[a1].field_8)
		return 1;

	HRESULT hr = pDSB->GetStatus(&v5);

	DS_ERROR_LOG_AND_QUIT(hr);
#endif

	return v5 & 4;
}

// @SMALLTODO
void DXSOUND_Load(char *)
{
    printf("DXSOUND_Load(char *)");
}

// @Ok
// @Matching
void DXSOUND_Open(
		i32 a1,
		i32 a2,
		i32 a3)
{
#ifdef _WIN32
	if (g_pDS)
	{
		if (a3)
			a2 += 0x40;

		IDirectSoundBuffer *v3 = gDxSoundBuffers[a2];

		if (v3)
		{
			HRESULT hr = g_pDS->DuplicateSoundBuffer(v3, &gDxSoundHolder[a1].pDSB);
			DS_ERROR_LOG_AND_QUIT(hr);

			DWORD freq;
			hr = gDxSoundHolder[a1].pDSB->GetFrequency(&freq);
			DS_ERROR_LOG_AND_QUIT(hr);

			gDxSoundHolder[a1].mFrequency = freq;
		}
	}
#endif
}

// @Ok
// @Matching
void DXSOUND_Play(i32 a1, i32 a2)
{
#ifdef _WIN32
	if (gDxSoundHolder[a1].pDSB)
	{
		gDxSoundHolder[a1].field_8 = 0;
		gDxSoundHolder[a1].field_9 = a2 != 0;

		HRESULT hr = gDxSoundHolder[a1].pDSB->Play(0, 0, a2 != 0);
		DS_ERROR_LOG_AND_QUIT(hr);
	}
#endif
}

// @Ok
// @Matching
void DXSOUND_SetPan(i32 a1,i32 a2)
{
#ifdef _WIN32
	LPDIRECTSOUNDBUFFER pDSB = gDxSoundHolder[a1].pDSB;
	if (pDSB)
	{
		HRESULT hr = pDSB->SetPan(645 * a2 - 10000);
		DS_ERROR_LOG_AND_QUIT(hr);
	}
#endif
}

// @Ok
// @Matching
void DXSOUND_SetPitch(i32 a1, i32 a2)
{
#ifdef _WIN32
	LPDIRECTSOUNDBUFFER pDSB = gDxSoundHolder[a1].pDSB;
	if (pDSB)
	{
		i32 res = (i32)(static_cast<f32>(a2) / 1200.f * static_cast<f32>(gDxSoundHolder[a1].mFrequency));
		HRESULT hr = pDSB->SetFrequency(res);
		DS_ERROR_LOG_AND_QUIT(hr);
	}
#endif
}

// @Ok
// @Matching
void DXSOUND_SetVolume(i32 a1,i32 a2)
{
#ifdef _WIN32
	LPDIRECTSOUNDBUFFER pDSB = gDxSoundHolder[a1].pDSB;
	if (pDSB)
	{
		HRESULT hr = pDSB->SetVolume(39 * (a2 - 255));
		DS_ERROR_LOG_AND_QUIT(hr);
	}
#endif
}

// @Ok
// @Matching
void DXSOUND_ShutDown(void)
{
#ifdef _WIN32
	HRESULT hr = g_pDSBuffer->Stop();
	DS_ERROR_LOG_AND_QUIT(hr);

	DXSOUND_Unload(0, 1);
#endif
}

// @Ok
// @Matching
void DXSOUND_Stop(i32 a1)
{
#ifdef _WIN32
	LPDIRECTSOUNDBUFFER pDSB = gDxSoundHolder[a1].pDSB;
	if (pDSB)
	{
		HRESULT hr = pDSB->Stop();
		DS_ERROR_LOG_AND_QUIT(hr);
	}
#endif
}


// @Ok
// @Matching
void DXSOUND_Unload(char *a1, i32 a2)
{
#ifdef _WIN32
	if (a2)
	{
		for (i32 i = 0; i < 0x80; i++)
		{
			IDirectSoundBuffer *pBuf = gDxSoundBuffers[i];
			if (pBuf)
			{
				HRESULT hr = pBuf->Release();
				DS_ERROR_LOG_AND_QUIT(hr);
				gDxSoundBuffers[i] = 0;
			}
		}
	}
	else
	{
		i32 startIndex = AUDIOGROUPS_GetGroup(a1) != 1 ? 0x40 : 0;

		for (i32 j = 0; j < 64; j++)
		{
			IDirectSoundBuffer *pBuf = gDxSoundBuffers[startIndex];
			if (pBuf)
			{
				HRESULT hr = pBuf->Release();
				DS_ERROR_LOG_AND_QUIT(hr);
				gDxSoundBuffers[startIndex] = 0;
			}

			startIndex++;
		}
	}
#endif
}

// @Ok
// @Matching
BOOL CALLBACK EnumControllersCallback(
		const DIDEVICEINSTANCEA *pDev,
		void *)
{
#ifdef _WIN32
	if (FAILED(g_pDI->CreateDevice(pDev->guidInstance, &gControllerRelated, 0)))
	{
		return DIENUM_CONTINUE;
	}

	DIDEVCAPS v5;
	memset(&v5, 0, sizeof(v5));
	v5.dwSize = sizeof(v5);

	HRESULT hr = gControllerRelated->GetCapabilities(&v5);
	DI_ERROR_LOG_AND_QUIT(hr);

	gDxInputRelated = !!(v5.dwFlags & DIDC_FORCEFEEDBACK);
	gNumControllerButtons = v5.dwButtons;

	return DIENUM_STOP;
#else
	return 0;
#endif
}

// @MEDIUMTODO
void ParseWavHeader(char *,tWAVEFORMATEX **,long *,u8 **)
{
    printf("ParseWavHeader(char *,tWAVEFORMATEX **,long *,u8 **)");
}

// @MEDIUMTODO
void initialSettings(void)
{
    printf("initialSettings(void)");
}

// @MEDIUMTODO
void loadWAV(char *,tWAVEFORMATEX *,long *)
{
    printf("loadWAV(char *,tWAVEFORMATEX *,long *)");
}

// @Ok
void DXPOLY_SetAddressUAndV(DWORD addressU, DWORD addressV)
{
#ifdef _WIN32
	if (addressU != gAddressU)
	{
		g_D3DDevice7->SetTextureStageState(0, D3DTSS_ADDRESSU, addressU);
		gAddressU = addressU;
	}

	if (addressV != gAddressV)
	{
		g_D3DDevice7->SetTextureStageState(0, D3DTSS_ADDRESSV, addressV);
		gAddressV = addressV;
	}
#endif
}

// @NotOk
// Missing low graphics
void renderScene(void)
{
#ifdef _WIN32
	if (gLowGraphics)
	{
		DXERR_printf("DO ME PLEASE renderScene");
	}
	else
	{
		for (
				i32 i = 4096;
				i >= 0;
				i--)
		{
			
			DXPOLY* pPoly = gSceneBuffer[i];
			if (gDxPolyRelated && gHudOffset > 0 && i == gHudOffset)
				g_D3DDevice7->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);

			while (pPoly)
			{
				DXPOLY_SetTexture(pPoly->field_4);
				DXPOLY_SetBlendMode(pPoly->mBlendMode);

				DXPOLY_SetAddressUAndV(
						(pPoly->field_A & 2) ? 1 : 3,
						(pPoly->field_A & 4) ? 1 : 3);

				DXPOLY_EnableTexAlpha((pPoly->field_A & 8) != 0);
				DXPOLY_SetFilterMode((pPoly->field_A & 0x10) == 0);

				g_D3DDevice7->DrawPrimitive(
						D3DPT_TRIANGLEFAN,
						324,
						&pPoly->field_10[0],
						pPoly->field_C,
						0);

				pPoly = pPoly->pNext;
			}
		}

		if (gDxPolyRelated && gHudOffset > 0)
			g_D3DDevice7->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
	}
#endif
}

// @SMALLTODO
void stateLog(char const *,...)
{
    printf("stateLog(char const *,...)");
}

void validate_DXsound(void)
{
	VALIDATE_SIZE(_GUID, 0x10);
}

void validate_DXPOLY(void)
{
	VALIDATE_SIZE(DXPOLY, 0xF0);

	VALIDATE(DXPOLY, pNext, 0x0);
	VALIDATE(DXPOLY, field_4, 0x4);
	VALIDATE(DXPOLY, mBlendMode, 0x8);
	VALIDATE(DXPOLY, field_A, 0xA);

	VALIDATE(DXPOLY, field_C, 0xC);
	VALIDATE(DXPOLY, field_10, 0x10);
}

void validate_SDXPolyField(void)
{
	VALIDATE_SIZE(SDXPolyField, 0x1C);

	VALIDATE(SDXPolyField, field_0, 0x0);
	VALIDATE(SDXPolyField, field_4, 0x4);
	VALIDATE(SDXPolyField, field_8, 0x8);
	VALIDATE(SDXPolyField, field_C, 0xC);
	VALIDATE(SDXPolyField, field_10, 0x10);
	VALIDATE(SDXPolyField, field_14, 0x14);
	VALIDATE(SDXPolyField, field_18, 0x18);
}

void validate_SDXSoundHolder(void)
{
	VALIDATE_SIZE(SDDXSoundHolder, 0xC);

	VALIDATE(SDDXSoundHolder, pDSB, 0x0);
	VALIDATE(SDDXSoundHolder, mFrequency, 0x4);

	VALIDATE(SDDXSoundHolder, field_8, 0x8);
	VALIDATE(SDDXSoundHolder, field_9, 0x9);
}

void validate_SDxSomething(void)
{
	VALIDATE_SIZE(gDxSoundBuffers, 0x200);
}

void validate_DSBUFFERDESC(void)
{
#ifdef _WIN32
	VALIDATE_SIZE(DSBUFFERDESC, 36);

	VALIDATE(DSBUFFERDESC, dwSize, 0x0);
	VALIDATE(DSBUFFERDESC, dwFlags, 0x4);
	VALIDATE(DSBUFFERDESC, dwBufferBytes, 0x8);
#endif
}
