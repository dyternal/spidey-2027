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
#include "SpideyUI.h"
#include "SpideyUIFontAdapter.h"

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

#ifdef _WIN32
typedef u32 (__cdecl* Fn_ExeSFX_Play)(u32 sfxId, i32 vol, i32 pan);
static auto Exe_SFX_Play = reinterpret_cast<Fn_ExeSFX_Play>(0x00471C50);
#endif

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
// @Ok



static const char* GetFpsLimitLabel(i32 fps)
{
	switch (fps)
	{
	case 30:  return "30 FPS";
	case 120: return "120 FPS";
	case 60:
	default:  return "60 FPS";
	}
}

void PCSHELL_DoDisplayOptions(void)
{
#ifdef _WIN32
	typedef void (__cdecl* Fn_Void)(void);
	typedef void (__cdecl* Fn_BeginScene)(u32, i32);
	typedef void (__cdecl* Fn_EndScene)(i32);

	auto Exe_BeginScene     = reinterpret_cast<Fn_BeginScene>(0x00505E00);
	auto Exe_EndScene       = reinterpret_cast<Fn_EndScene>(0x00506160);
	auto Exe_NormalFont     = reinterpret_cast<Fn_Void>(0x00430880);
	auto Exe_DrawBackground = reinterpret_cast<Fn_Void>(0x0048DA90);

	u32* pResX         = reinterpret_cast<u32*>(0x006B78E4);
	u32* pResY         = reinterpret_cast<u32*>(0x006B78E8);
	u32* pBpp          = reinterpret_cast<u32*>(0x006B78EC);
	u8*  pSceneRelated = reinterpret_cast<u8*>(0x00AC08C4);

	if (*pSceneRelated)
	{
		Exe_EndScene(1);
	}

	// UI Framework ve orijinal oyun fontlarini hazirla
	SpideyUI::Init();
	SpideyUI::EnsureGameFontsLoaded();
	SpideyUI::SetSfxCallback([](u32 sfxId, u32 vol, i32 pan) {
		Exe_SFX_Play(sfxId, (i32)vol, pan);
	});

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

	const i32 kFpsOptions[3] = { 30, 60, 120 };
	i32 fpsIdx = 1; // Varsayilan 60 FPS
	for (i32 i = 0; i < 3; i++)
	{
		if (kFpsOptions[i] == gFpsLimit)
		{
			fpsIdx = i;
			break;
		}
	}

	i32 pendingMode = gDisplayMode;
	i32 selectedLine = 0;
	const i32 kNumLines = 5;

	f32 titleX = -120.0f;
	const f32 targetTitleX = 36.0f;
	DWORD lastTick = GetTickCount();

	// Giris tuslari basili kaldiysa ilk karede tetiklenmesini engelle
	SpideyUI::BeginFrame(
		gDxResolutionX ? gDxResolutionX : 640,
		gDxResolutionY ? gDxResolutionY : 480,
		0.016f);
	SpideyUI::EndFrame();

	while (true)
	{
		MSG msg;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		Sleep(8);

		DWORD nowTick = GetTickCount();
		f32 dt = (f32)(nowTick - lastTick) / 1000.0f;
		lastTick = nowTick;

		u32 scrW = (*pResX > 0) ? *pResX : (gDxResolutionX ? (u32)gDxResolutionX : 640);
		u32 scrH = (*pResY > 0) ? *pResY : (gDxResolutionY ? (u32)gDxResolutionY : 480);

		SpideyUI::BeginFrame(scrW, scrH, dt);
		const SpideyUI::InputState& in = SpideyUI::GetInput();

		if (in.upPressed)
		{
			selectedLine = (selectedLine + kNumLines - 1) % kNumLines;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (in.downPressed)
		{
			selectedLine = (selectedLine + 1) % kNumLines;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (in.backPressed || in.mouseRightClicked)
		{
			Exe_SFX_Play(0x23, 0x2000, 0);
			SpideyUI::Shutdown();
			break;
		}

		// 1. Ust baslik cubugu
		SpideyUI::DrawTitleBar("Display Options", titleX, targetTitleX, 20.0f);

		// 2. 5 satirlik secenek paneli
		SpideyUI::DrawMenuPanel(72.0f, 118.0f);

		// 3. Secenek satirlari
		char resBuf[32];
		char bppBuf[32];
		sprintf_s(resBuf, "%ux%u", curW, curH);
		sprintf_s(bppBuf, "%u bit", curBpp);

		i32 delta = 0;
		if (SpideyUI::OptionCycle(0, selectedLine, 81.0f,
			"Resolution", resBuf, "", delta))
		{
			resIdx = (resIdx + resCount + delta) % resCount;
			curW = resList[resIdx].w;
			curH = resList[resIdx].h;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (SpideyUI::OptionCycle(1, selectedLine, 102.0f,
			"Color Depth", bppBuf, "", delta))
		{
			curBpp = (curBpp == 32) ? 16 : 32;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (SpideyUI::OptionCycle(2, selectedLine, 123.0f,
			"Display Mode", GetDisplayModeLabel(pendingMode), "", delta))
		{
			pendingMode = (pendingMode + 3 + delta) % 3;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (SpideyUI::OptionCycle(3, selectedLine, 144.0f,
			"FPS Limit", GetFpsLimitLabel(kFpsOptions[fpsIdx]), "", delta))
		{
			fpsIdx = (fpsIdx + 3 + delta) % 3;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (SpideyUI::ActionItem(4, selectedLine, 165.0f,
			"DONE", ""))
		{
			gDisplayMode = pendingMode;
			gFpsLimit    = kFpsOptions[fpsIdx];
			DXINIT_SetDisplayOptions(curW, curH, curBpp, 0, 0);
			SaveDisplayConfig();
			Exe_SFX_Play(0x02, 0x2000, 0);
			SpideyUI::Shutdown();
			break;
		}

		SpideyUI::EndFrame();

		// Arka plan sahnesini ciz ve Flip asamasinda SpideyUI komutlarini Vulkan ile bas
		if (!*pSceneRelated)
			Exe_BeginScene(1u, -1);

		Exe_NormalFont();
		Exe_DrawBackground();

		if (*pSceneRelated)
			Exe_EndScene(1);
	}
#endif
}

void PCSHELL_DoMusicAndSoundOptions(void)
{
#ifdef _WIN32
	typedef void (__cdecl* Fn_Void)(void);
	typedef void (__cdecl* Fn_BeginScene)(u32, i32);
	typedef void (__cdecl* Fn_EndScene)(i32);

	auto Exe_BeginScene     = reinterpret_cast<Fn_BeginScene>(0x00505E00);
	auto Exe_EndScene       = reinterpret_cast<Fn_EndScene>(0x00506160);
	auto Exe_NormalFont     = reinterpret_cast<Fn_Void>(0x00430880);
	auto Exe_DrawBackground = reinterpret_cast<Fn_Void>(0x0048DA90);

	u32* pResX         = reinterpret_cast<u32*>(0x006B78E4);
	u32* pResY         = reinterpret_cast<u32*>(0x006B78E8);
	u8*  pSceneRelated = reinterpret_cast<u8*>(0x00AC08C4);

	
	
	if (*pSceneRelated)
	{
		Exe_EndScene(1);
	}

	SpideyUI::Init();
	SpideyUI::EnsureGameFontsLoaded();
	SpideyUI::SetSfxCallback([](u32 sfxId, u32 vol, i32 pan) {
		Exe_SFX_Play(sfxId, (i32)vol, pan);
	});

	// Geri tusuna basilirsa eski degerlere donebilmek icin yedek al
	i32 origMusicSfx = gMusicSfxLevel;
	i32 origVoice    = gVoiceLevel;
	i32 origMovie    = gMovieLevel;
	i32 origMono     = gAudioMono;

	i32 selectedLine = 0;
	const i32 kNumLines = 5;

	f32 titleX = -120.0f;
	const f32 targetTitleX = 36.0f;
	DWORD lastTick = GetTickCount();

	// Giris tuslari basili kaldiysa ilk karede tetiklenmesini engelle
	SpideyUI::BeginFrame(
		gDxResolutionX ? gDxResolutionX : 640,
		gDxResolutionY ? gDxResolutionY : 480,
		0.016f);
	SpideyUI::EndFrame();

	while (true)
	{
		MSG msg;
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		Sleep(8);

		DWORD nowTick = GetTickCount();
		f32 dt = (f32)(nowTick - lastTick) / 1000.0f;
		lastTick = nowTick;

		u32 scrW = (*pResX > 0) ? *pResX : (gDxResolutionX ? (u32)gDxResolutionX : 640);
		u32 scrH = (*pResY > 0) ? *pResY : (gDxResolutionY ? (u32)gDxResolutionY : 480);

		SpideyUI::BeginFrame(scrW, scrH, dt);
		const SpideyUI::InputState& in = SpideyUI::GetInput();

		if (in.upPressed)
		{
			selectedLine = (selectedLine + kNumLines - 1) % kNumLines;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (in.downPressed)
		{
			selectedLine = (selectedLine + 1) % kNumLines;
			Exe_SFX_Play(0x02, 0x1800, 0);
		}

		if (in.backPressed || in.mouseRightClicked)
		{
			gMusicSfxLevel = origMusicSfx;
			gVoiceLevel    = origVoice;
			gMovieLevel    = origMovie;
			gAudioMono     = origMono;
			ApplyAudioConfig();

			Exe_SFX_Play(0x23, 0x2000, 0);
			SpideyUI::Shutdown();
			break;
		}
		
		static u32 testSfxId = 0x01;
		if (GetAsyncKeyState(VK_F2) & 1)
		{
			testSfxId++;
			Exe_SFX_Play(testSfxId, 0x2000, 0);
			char dbg[64];
			std::snprintf(dbg, sizeof(dbg), "[SFX TEST] ID = 0x%02X (%u)\n", testSfxId, testSfxId);
			OutputDebugStringA(dbg);
		}

		// 1. Modern koyu ust baslik cubugu
		SpideyUI::DrawTitleBar("Music and Sound", titleX, targetTitleX, 20.0f);

		// 2. 5 satirlik secenek paneli
		SpideyUI::DrawMenuPanel(72.0f, 118.0f);

		// 3. Ses kaydiricilari (imlecli ve yuzde gostergeli)
		if (SpideyUI::OptionSlider(0, selectedLine, 82.0f,
			"Music and SFX Level", gMusicSfxLevel, 0, 100, 5, ""))
		{
			ApplyAudioConfig();
		}

		if (SpideyUI::OptionSlider(1, selectedLine, 103.0f,
			"Voice Level", gVoiceLevel, 0, 100, 5, ""))
		{
			ApplyAudioConfig();
		}

		if (SpideyUI::OptionSlider(2, selectedLine, 124.0f,
			"Movie Level", gMovieLevel, 0, 100, 5, ""))
		{
			ApplyAudioConfig();
		}

		// 4. Audio Output (Stereo / Mono) - Slider'larla birebir ayni X hizasinda
		{
			constexpr f32 vy   = 145.0f;
			constexpr f32 rowY = vy - 2.0f;
			constexpr f32 rowH = 19.0f;

			if (in.mouseMoved && in.mouseVirtualY >= rowY && in.mouseVirtualY <= (rowY + rowH))
			{
				if (selectedLine != 3)
				{
					selectedLine = 3;
				}
			}

			bool isSel = (selectedLine == 3);
			if (isSel)
			{
				SpideyUI::DrawQuad(116.0f, rowY, 378.0f, rowH, 0x483B58B8, SpideyUI::BlendMode::Alpha);
				SpideyUI::DrawQuad(116.0f, rowY, 378.0f, 1.0f, 0x447C98F0, SpideyUI::BlendMode::Alpha);
				SpideyUI::DrawQuad(116.0f, rowY + rowH - 1.0f, 378.0f, 1.0f, 0x447C98F0, SpideyUI::BlendMode::Alpha);
				SpideyUI::DrawQuad(116.0f, rowY, 2.5f, rowH, 0xFFE62429, SpideyUI::BlendMode::Alpha);

				if (in.leftPressed || in.rightPressed ||
					(in.mouseLeftClicked && in.mouseVirtualY >= rowY && in.mouseVirtualY <= (rowY + rowH)))
				{
					gAudioMono ^= 1;
					ApplyAudioConfig();
					Exe_SFX_Play(0x1D, 0x1800, 0);
				}
			}

			u32 cTop = isSel ? 0xFFFFFFFF : 0xFF8390CF;
			u32 cBot = isSel ? 0xFFB8C4F8 : 0xFF4F5A92;
			SpideyUI::DrawText(126.0f, vy, "Audio Output", false, cTop, cBot, SpideyUI::Align::Left, 1.0f);

			char modeBuf[32];
			std::snprintf(modeBuf, sizeof(modeBuf), "< %s >", GetAudioModeLabel(gAudioMono));
			SpideyUI::DrawText(292.0f, vy, modeBuf, false,
				isSel ? 0xFFFFD866 : cTop, cBot, SpideyUI::Align::Left, 1.0f);
		}

		// 5. DONE onay butonu
		if (SpideyUI::ActionItem(4, selectedLine, 168.0f,
			"DONE", ""))
		{
			ApplyAudioConfig();
			SaveDisplayConfig();
			Exe_SFX_Play(0x1D, 0x2000, 0);
			SpideyUI::Shutdown();
			break;
		}

		SpideyUI::EndFrame();

		if (!*pSceneRelated)
			Exe_BeginScene(1u, -1);

		Exe_NormalFont();
		Exe_DrawBackground();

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
	PATCH_PUSH_RET(0x004977D0, PCSHELL_DoMusicAndSoundOptions);
}

void validate_SActionMap(void)
{
	VALIDATE_SIZE(SActionMap, 0x1C);

	VALIDATE(SActionMap, field_0, 0x0);
	VALIDATE(SActionMap, field_4, 0x4);
	VALIDATE(SActionMap, field_14, 0x14);
	VALIDATE(SActionMap, field_18, 0x18);
}
