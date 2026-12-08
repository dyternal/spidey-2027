#include "PCShell.h"
#include "dcshellutils.h"
#include "PCInput.h"
#include "SpideyDX.h"
#include "front.h"
#include "DXsound.h"
#include "DXinit.h"
#include "pshell.h"
#include "PCGfx.h"
#include "shell.h"
#include "DisplayConfig.h"
#include "my_patch.h"
#include "mess.h"
#include "ps2lowsfx.h"

#include <cstdio>
#include <cstring>

#include "validate.h"

EXPORT Sprite2* gCursorSprite;

EXPORT i32 gShellMouseX;
EXPORT i32 gShellMouseY;

EXPORT i32 gShellMouseOffsetX;
EXPORT i32 gShellMouseOffsetY;

const i32 MOUSE_TRIGGER_COUNT = 18;
EXPORT u8 gMouseTriggerRelated[MOUSE_TRIGGER_COUNT];

const i32 ACTION_MAP_COUNT = 11;
EXPORT SActionMap gActionMaps[ACTION_MAP_COUNT];
EXPORT char gKeyNames[ACTION_MAP_COUNT][32];

EXPORT CMenu* gControllerMenu;
EXPORT CMenu* gControllerMenuTwo;

EXPORT i32 gActionMapRelated;

char* STR_KB_CONFIG = "keyboard configuration";
char* STR_JOY_CONFIG = "joystick configuration";

EXPORT i32 gShellTitleBarRelated;

// @MEDIUMTODO
u8 PCSHELL_CheckTriggers(u32,i32,i32)
{
    printf("PCSHELL_CheckTriggers(uint,i32,i32)");
	return (u8)0x28022025;
}

// @Ok
INLINE void PCSHELL_CoordsDCtoPC(i32* pX, i32* pY)
{
	*pX = (f64)*pX / 512.0 * (f64)gDxResolutionX;
	*pY = (f64)*pY / 240.0 * (f64)gDxResolutionY;
}

// @Ok
// @Matching
INLINE void PCSHELL_CoordsPCtoDC(i32* pX, i32* pY)
{
	*pX = (f32)(*pX * 512) / (f32)gDxResolutionX;
	*pY = (f32)(*pY * 240) / (f32)gDxResolutionY;
}

// @SMALLTODO
void PCSHELL_DoControllerConfig(bool)
{
    printf("PCSHELL_DoControllerConfig(bool)");
}

// @Ok
void PCSHELL_DoDisplayOptions(void)
{
#ifdef _WIN32
	typedef void (__cdecl* Fn_Void)(void);
	typedef void (__cdecl* Fn_BeginScene)(u32, i32);
	typedef void (__cdecl* Fn_EndScene)(i32);
	typedef void (__cdecl* Fn_DrawHighlight)(i32, i32, i32, i32);
	typedef i32  (__cdecl* Fn_DrawMenuBox)(i32, i32, i32, i32, i32, i32, i32, i32);

	auto Exe_BeginScene     = reinterpret_cast<Fn_BeginScene>(0x00505E00);
	auto Exe_EndScene       = reinterpret_cast<Fn_EndScene>(0x00506160);
	auto Exe_NormalFont     = reinterpret_cast<Fn_Void>(0x00430880);
	auto Exe_DrawBackground = reinterpret_cast<Fn_Void>(0x0048DA90);
	auto Exe_DrawMenuBox    = reinterpret_cast<Fn_DrawMenuBox>(0x0047A570);
	auto Exe_DrawHighlight  = reinterpret_cast<Fn_DrawHighlight>(0x0047A590);

	u32* pResX         = reinterpret_cast<u32*>(0x006B78E4);
	u32* pResY         = reinterpret_cast<u32*>(0x006B78E8);
	u32* pBpp          = reinterpret_cast<u32*>(0x006B78EC);
	u8*  pSceneRelated = reinterpret_cast<u8*>(0x00AC08C4);

	if (*pSceneRelated)
	{
		Exe_EndScene(1);
	}

	// Sistemdeki gecerli ekran cozunurluklerini topla
	struct ResItem { u32 w; u32 h; };
	ResItem resList[64];
	i32 resCount = 0;

	u32 maxW = (u32)GetSystemMetrics(SM_CXSCREEN);
	u32 maxH = (u32)GetSystemMetrics(SM_CYSCREEN);

	DEVMODEA dm;
	memset(&dm, 0, sizeof(dm));
	dm.dmSize = sizeof(dm);
	for (DWORD modeIdx = 0; EnumDisplaySettingsA(NULL, modeIdx, &dm); modeIdx++)
	{
		if (dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480)
			continue;
		if (dm.dmPelsWidth > maxW || dm.dmPelsHeight > maxH)
			continue;

		bool exists = false;
		for (i32 j = 0; j < resCount; j++)
		{
			if (resList[j].w == dm.dmPelsWidth && resList[j].h == dm.dmPelsHeight)
			{
				exists = true;
				break;
			}
		}
		if (!exists && resCount < 64)
		{
			resList[resCount].w = dm.dmPelsWidth;
			resList[resCount].h = dm.dmPelsHeight;
			resCount++;
		}
	}

	if (resCount == 0)
	{
		resList[0] = { 640, 480 };
		resList[1] = { 800, 600 };
		resList[2] = { 1024, 768 };
		resList[3] = { 1280, 720 };
		resList[4] = { 1920, 1080 };
		resCount = 5;
	}

	// Cozunurlukleri kucukten buyuge sirala
	for (i32 a = 0; a < resCount - 1; a++)
	{
		for (i32 b = a + 1; b < resCount; b++)
		{
			if (resList[b].w < resList[a].w || (resList[b].w == resList[a].w && resList[b].h < resList[a].h))
			{
				ResItem tmp = resList[a];
				resList[a] = resList[b];
				resList[b] = tmp;
			}
		}
	}

	u32 curW   = (*pResX) ? *pResX : 640;
	u32 curH   = (*pResY) ? *pResY : 480;
	u32 curBpp = (*pBpp)  ? *pBpp  : 32;

	i32 resIdx = 0;
	for (i32 i = 0; i < resCount; i++)
	{
		if (resList[i].w == curW && resList[i].h == curH)
		{
			resIdx = i;
			break;
		}
	}

	i32 pendingMode = gDisplayMode;
	i32 selectedLine = 0;
	const i32 kNumLines = 4;

	i32 titleX = -80;
	const i32 targetTitleX = 148;

	char lines[4][64];
	const char* descriptions[4] =
	{
		"change screen resolution",
		"change color depth",
		"change display mode",
		"apply and save settings"
	};

	bool prevUp    = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
	bool prevDown  = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
	bool prevLeft  = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
	bool prevRight = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
	bool prevOk    = true;
	bool prevEsc   = true;

	while (true)
	{
		// Windows mesaj kuyrugunu bosalt ("Yanit Vermiyor" hatasini onler)
		MSG msg;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		Sleep(10);

		bool curUp    = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
		bool curDown  = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
		bool curLeft  = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
		bool curRight = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
		bool curOk    = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0 || (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
		bool curEsc   = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

		bool upPressed    = curUp && !prevUp;
		bool downPressed  = curDown && !prevDown;
		bool leftPressed  = curLeft && !prevLeft;
		bool rightPressed = curRight && !prevRight;
		bool okPressed    = curOk && !prevOk;
		bool backPressed  = curEsc && !prevEsc;

		prevUp    = curUp;
		prevDown  = curDown;
		prevLeft  = curLeft;
		prevRight = curRight;
		prevOk    = curOk;
		prevEsc   = curEsc;

		if (upPressed)
		{
			selectedLine = (selectedLine + kNumLines - 1) % kNumLines;
			SFX_Play(0x1D, 0x1800, 0);
		}

		if (downPressed)
		{
			selectedLine = (selectedLine + 1) % kNumLines;
			SFX_Play(0x1D, 0x1800, 0);
		}

		if (leftPressed || rightPressed || (okPressed && selectedLine < 3))
		{
			bool next = rightPressed || okPressed;
			if (selectedLine == 0)
			{
				resIdx = next ? ((resIdx + 1) % resCount) : ((resIdx + resCount - 1) % resCount);
				curW = resList[resIdx].w;
				curH = resList[resIdx].h;
			}
			else if (selectedLine == 1)
			{
				curBpp = (curBpp == 32) ? 16 : 32;
			}
			else if (selectedLine == 2)
			{
				pendingMode = next ? ((pendingMode + 1) % 3) : ((pendingMode + 2) % 3);
			}
			SFX_Play(0x1D, 0x2000, 0);
		}

		if (okPressed && selectedLine == 3)
		{
			SFX_Play(0x1D, 0x2000, 0);
			gDisplayMode = pendingMode;
			SaveDisplayConfig();
			DXINIT_SetDisplayOptions(curW, curH, curBpp, 0, 0);
			break;
		}

		if (backPressed)
		{
			SFX_Play(0x23, 0x2000, 0);
			break;
		}

		if (titleX < targetTitleX)
			titleX = PShell_MoveTowards(titleX, targetTitleX);

		sprintf_s(lines[0], "resolution: %ux%u", curW, curH);
		sprintf_s(lines[1], "color depth: %u bit", curBpp);
		sprintf_s(lines[2], "display mode: %s", GetDisplayModeLabel(pendingMode));
		sprintf_s(lines[3], "done");

		if (!*pSceneRelated)
			Exe_BeginScene(1u, -1);

		// 1. Arka plan (koyu mor arka plan dokusu)
		Exe_NormalFont();
		Exe_DrawBackground();
		

		Mess_SetSort(0);

		// 3. Sol ust baslik ve mavi parilti bari (0x0047A590)
		PShell_BigFont();
		Mess_SetTextJustify(0);
		Mess_SetRGB(0x80, 0x80, 0x80, 0);
		Mess_SetRGBBottom(69, 60, 107);
		Mess_DrawText(titleX, 25, "display options", 0, 0x1000);
		i32 highlightW = 150 + titleX + Mess_TextWidth("display options") / 2;
		Exe_DrawHighlight(0, 4, highlightW, 29);

		// 4. Menu satirlari
		PShell_NormalFont();
		Mess_SetTextJustify(0);

		for (i32 i = 0; i < kNumLines; i++)
		{
			if (i == selectedLine)
			{
				Mess_SetScale(295);
				Mess_SetRGB(0x80, 0x80, 0x80, 0);
				Mess_SetRGBBottom(69, 60, 107);
			}
			else
			{
				Mess_SetScale(235);
				Mess_SetRGB(69, 60, 107, 0);
				Mess_SetRGBBottom(40, 35, 62);
			}

			i32 yPos = 88 + (i * 19);
			Mess_DrawText(256, yPos, lines[i], 0, 0x1000);
		}

		// 5. Alt aciklama satiri
		PShell_NormalFont();
		Mess_SetScale(225);
		Mess_SetTextJustify(0);
		Mess_SetRGB(69, 60, 107, 0);
		Mess_SetRGBBottom(40, 35, 62);
		Mess_DrawText(256, 185, descriptions[selectedLine], 0, 0x1000);

		Mess_SetScale(256);

		if (*pSceneRelated)
			Exe_EndScene(1);
	}
#endif
}

// @Ok
void PCSHELL_DrawMouseCursor(void)
{
	if (!(gRenderTest & 0x10) && gCursorSprite)
	{
		gCursorSprite->draw(gShellMouseX, gShellMouseY, 0, 0);
	}
}

// @Ok
void PCSHELL_Initialize(void)
{
	if (!gCursorSprite)
	{
		gCursorSprite = new Sprite2("lti\\cursor.bmp", 0, 0, 0, 33);

		PCINPUT_SetMouseHotspot(15, 15);
		PCINPUT_SetMouseBounds(0, 0, gDxResolutionX - 32, gDxResolutionY - 32);
		PCINPUT_SetMousePosition((gDxResolutionX - 32) >> 1, (gDxResolutionY - 32) >> 1);
	}

	PCINPUT_GetMousePosition(&gShellMouseX, &gShellMouseY);
	PCSHELL_CoordsPCtoDC(&gShellMouseX, &gShellMouseY);
}

// @Ok
u8 PCSHELL_IsMouseOver(
		i32 a1,
		i32 a2,
		i32 a3,
		i32 a4)
{
	i32 s1 = a1;
	i32 s2 = a2;
	i32 s3 = a3;
	i32 s4 = a4;

	if (gRenderTest & 0x10)
		return 0;

	PCSHELL_CoordsDCtoPC(&s1, &s2);
	PCSHELL_CoordsDCtoPC(&s3, &s4);

	return PCINPUT_IsMouseOver(s1, s2, s3, s4);
}

// @SMALLTODO
void PCSHELL_IsMouseOverText(char const *,i32,i32,i32)
{
    printf("PCSHELL_IsMouseOverText(char const *,i32,i32,i32)");
}

// @Ok
// @Matching
i32 PCSHELL_MouseMoved(void)
{
	return gShellMouseOffsetX || gShellMouseOffsetY;
}

// @Ok
// @Matching
void PCSHELL_Relax(void)
{
	WinYield();
	Sleep(10);
}

// @Ok
// @Matching
void PCSHELL_Shutdown(void)
{
	if (gCursorSprite)
	{
		delete gCursorSprite;
		gCursorSprite = 0;
	}
}

// @Ok
u8 PCSHELL_UpdateMouse(void)
{
	for (i32 i = 0;
			i < MOUSE_TRIGGER_COUNT;
			i++)
	{
		gMouseTriggerRelated[i] = 0;
	}

	if (!(gRenderTest & 0x10))
	{
		if (PCINPUT_UpdateMouse())
		{
			i32 oldMouseX = gShellMouseX;
			i32 oldMouseY = gShellMouseY;

			PCINPUT_GetMousePosition(&gShellMouseX, &gShellMouseY);
			PCSHELL_CoordsPCtoDC(&gShellMouseX, &gShellMouseY);
			
			gShellMouseOffsetX = gShellMouseX - oldMouseX;
			gShellMouseOffsetY = gShellMouseY - oldMouseY;

			return 1;
		}
		else
		{
			gShellMouseOffsetX = 0;
			gShellMouseOffsetY = 0;
		}
	}
	
	return 0;
}

// @Bogus
void shell_optimized_func(i32, i32, i32)
{
	printf("void shell_optimized_func(i32, i32, i32)");
}

// @Ok
void displayControllerScreen(void)
{
	if (!gSceneRelated)
		PCGfx_BeginScene(1, -1);

	PShell_NormalFont();

	gControllerMenu->Display();
	gControllerMenuTwo->Display();

	shell_optimized_func(384, 222, 0);


	char *configName = STR_KB_CONFIG;
	if (gActionMapRelated)
		configName = STR_JOY_CONFIG;

	Shell_DrawTitleBar(gShellTitleBarRelated, 25, configName, 1, 0, 150, -21, 29);
	Shell_DrawBackground();

	PCSHELL_DrawMouseCursor();

	if (gSceneRelated)
		PCGfx_EndScene(1);
}

// @NotOk
// missing last addentry
void initActionMaps(void)
{
	for (
			i32 i = 0;
			i < ACTION_MAP_COUNT; 
			i++)
	{
		SActionMap *pMap = &gActionMaps[i];
		PCINPUT_GetKeyboardMappingForAction(pMap->field_0, &pMap->field_14);
		PCINPUT_GetControllerMappingForAction(pMap->field_0, &pMap->field_18);
		gControllerMenu->AddEntry(pMap->field_4);

		if (!gActionMapRelated)
		{
			if (pMap->field_14 == 0x4000)
			{
				gControllerMenuTwo->SetNormalColor(i, 90, 20, 6);
				strcpy(gKeyNames[i], "none");
			}
			else
			{
				DXINPUT_GetKeyName(pMap->field_14, gKeyNames[i]);
			}
		}
		else
		{
			if (i < 4)
			{
				gControllerMenu->EntryEnable(i, 0);
				gControllerMenuTwo->EntryEnable(i, 0);
				strcpy(gKeyNames[i], pMap->field_4);
			}
			else
			{

				if (pMap->field_18 == 0x4000)
				{
					gControllerMenuTwo->SetNormalColor(i, 90, 20, 6);
					strcpy(gKeyNames[i], "none");
				}
				else
				{
					sprintf(gKeyNames[i], "button %i", pMap->field_18);
				}
			}
		}

		gControllerMenuTwo->AddEntry(gKeyNames[i]);
	}

	gControllerMenu->AddEntry("restore default settings");
}

// @MEDIUMTODO
void processControllerScreen(void)
{
    printf("processControllerScreen(void)");
}

// @Ok
// @Matching
void resetActionMaps(bool a1)
{
	delete gControllerMenu;
	delete gControllerMenuTwo;

	gControllerMenu = new CMenu(30, 60, 1u, 256, 256, 15);
	gControllerMenuTwo = new CMenu(332, 60, 1u, 256, 256, 15);

	initActionMaps();

	gControllerMenuTwo->scrollbar_zero = 0;
	gControllerMenu->scrollbar_zero = 0;

	gControllerMenu->Zoom(0);
	gControllerMenuTwo->Zoom(0);
	
	gControllerMenuTwo->mLine = a1 != 0 ? 0 : 4;
	gControllerMenu->mLine = gControllerMenuTwo->mLine;
}

void patch_PCShell(void)
{
	// Hook PCSHELL_DoDisplayOptions in SpideyPC.exe
	PATCH_PUSH_RET(0x0050D9B0, PCSHELL_DoDisplayOptions);
}

void validate_SActionMap(void)
{
	VALIDATE_SIZE(SActionMap, 0x1C);

	VALIDATE(SActionMap, field_0, 0x0);
	VALIDATE(SActionMap, field_4, 0x4);
	VALIDATE(SActionMap, field_14, 0x14);
	VALIDATE(SActionMap, field_18, 0x18);
}
