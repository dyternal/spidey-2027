#include "DisplayConfig.h"
#include "my_types.h"
#include "my_bink.h"
#include <cstdio>
#include <cstring>

// ps2lowsfx.cpp ve oyun motoru icindeki global ses degiskenleri
extern i16 gGameState[];
extern bool gBootRomSoundMode;

int gDisplayMode   = DISPLAY_WINDOWED;
int gMusicSfxLevel = 100;
int gVoiceLevel    = 100;
int gMovieLevel    = 100;
int gAudioMono     = 0; // 0 = STEREO, 1 = MONO
i32 gFpsLimit = 60; // Varsayilan 60 FPS (spidey2077.ini icinden okunur)

static i32 SanitizeFpsLimit(i32 fps)
{
	if (fps == 30 || fps == 60 || fps == 120)
		return fps;
	return 60;
}

static int ClampAudioPercent(int val)
{
	if (val < 0) return 0;
	if (val > 100) return 100;
	return val;
}

static void GetSpiderIniPath(char* outPath, size_t size)
{
	char appData[MAX_PATH] = {};
	if (GetEnvironmentVariableA("APPDATA", appData, MAX_PATH) > 0)
	{
		char dirPath[MAX_PATH] = {};
		sprintf_s(dirPath, "%s\\Spider-Man", appData);
		CreateDirectoryA(dirPath, NULL);
		sprintf_s(outPath, size, "%s\\spidey2077.ini", dirPath);
	}
	else
	{
		GetModuleFileNameA(NULL, outPath, (DWORD)size);
		char* lastSlash = strrchr(outPath, '\\');
		if (lastSlash)
			*(lastSlash + 1) = '\0';
		strncat_s(outPath, size, "spidey2077.ini", _TRUNCATE);
	}
}

void ApplyAudioConfig()
{
	gMusicSfxLevel = ClampAudioPercent(gMusicSfxLevel);
	gVoiceLevel    = ClampAudioPercent(gVoiceLevel);
	gMovieLevel    = ClampAudioPercent(gMovieLevel);
	gAudioMono     = (gAudioMono != 0) ? 1 : 0;

	i16 sfxVol   = static_cast<i16>((gMusicSfxLevel * 0x4000) / 100); // 0..16384
	i16 voiceVol = static_cast<i16>((gVoiceLevel    * 255)    / 100); // 0..255
	i16 movieVol = static_cast<i16>((gMovieLevel    * 255)    / 100); // 0..255

	// 1. SpideyPC.exe icindeki gercek ses bellek adresleri
	*reinterpret_cast<i16*>(0x006B482C) = sfxVol;
	*reinterpret_cast<i16*>(0x006B482E) = voiceVol;
	*reinterpret_cast<i16*>(0x006B482A) = movieVol;
	*reinterpret_cast<u8*>(0x0061919D)  = static_cast<u8>(gAudioMono);

	// 2. spider.dll icindeki SFX_Play kopyalari
	gGameState[12]    = sfxVol;
	gGameState[13]    = voiceVol;
	gGameState[14]    = movieVol;
	gBootRomSoundMode = (gAudioMono != 0);

	// 3. Arka planda calan Bink muziginin (0x00AC1020) sesini anlik guncelle
	HBINK exeMusicBink = *reinterpret_cast<HBINK*>(0x00AC1020);
	if (exeMusicBink)
	{
		// BinkSetVolume 0 (sessiz) ile 49152 (tam ses) araligini kullanir
		i32 binkVol = (gMusicSfxLevel * 49152) / 100;
		BinkSetVolume(exeMusicBink, binkVol);
		BinkSetPan(exeMusicBink, 0x8000);
	}
}

const char* GetAudioModeLabel(int mono)
{
	return (mono != 0) ? "MONO" : "STEREO";
}

void LoadDisplayConfig()
{
	char iniPath[MAX_PATH];
	GetSpiderIniPath(iniPath, sizeof(iniPath));

	gDisplayMode = GetPrivateProfileIntA("Display", "DisplayMode", DISPLAY_WINDOWED, iniPath);
	if (gDisplayMode < DISPLAY_FULLSCREEN || gDisplayMode > DISPLAY_BORDERLESS)
		gDisplayMode = DISPLAY_WINDOWED;

	u32 width  = (u32)GetPrivateProfileIntA("Display", "Width",  640, iniPath);
	u32 height = (u32)GetPrivateProfileIntA("Display", "Height", 480, iniPath);
	u32 bpp    = (u32)GetPrivateProfileIntA("Display", "Bpp",    32,  iniPath);

	if (width < 640)  width = 640;
	if (height < 480) height = 480;
	if (bpp != 16 && bpp != 32) bpp = 32;

	*reinterpret_cast<u32*>(0x006B78E4) = width;
	*reinterpret_cast<u32*>(0x006B78E8) = height;
	*reinterpret_cast<u32*>(0x006B78EC) = bpp;

	// Audio ayarlarini yukle ve motora uygula
	gMusicSfxLevel = ClampAudioPercent(GetPrivateProfileIntA("Audio", "MusicAndSfxLevel", 100, iniPath));
	gVoiceLevel    = ClampAudioPercent(GetPrivateProfileIntA("Audio", "VoiceLevel",       100, iniPath));
	gMovieLevel    = ClampAudioPercent(GetPrivateProfileIntA("Audio", "MovieLevel",       100, iniPath));
	gAudioMono     = GetPrivateProfileIntA("Audio", "AudioMode", 0, iniPath) ? 1 : 0;

	ApplyAudioConfig();
	SaveDisplayConfig();
}

void SaveDisplayConfig()
{
	char iniPath[MAX_PATH];
	GetSpiderIniPath(iniPath, sizeof(iniPath));

	u32 width  = *reinterpret_cast<u32*>(0x006B78E4);
	u32 height = *reinterpret_cast<u32*>(0x006B78E8);
	u32 bpp    = *reinterpret_cast<u32*>(0x006B78EC);

	if (width < 640)  width = 640;
	if (height < 480) height = 480;
	if (bpp != 16 && bpp != 32) bpp = 32;

	char buf[16];
	sprintf_s(buf, "%d", gDisplayMode);
	WritePrivateProfileStringA("Display", "DisplayMode", buf, iniPath);

	sprintf_s(buf, "%u", width);
	WritePrivateProfileStringA("Display", "Width", buf, iniPath);

	sprintf_s(buf, "%u", height);
	WritePrivateProfileStringA("Display", "Height", buf, iniPath);

	sprintf_s(buf, "%u", bpp);
	WritePrivateProfileStringA("Display", "Bpp", buf, iniPath);

	// Audio ayarlarini kaydet
	sprintf_s(buf, "%d", ClampAudioPercent(gMusicSfxLevel));
	WritePrivateProfileStringA("Audio", "MusicAndSfxLevel", buf, iniPath);

	sprintf_s(buf, "%d", ClampAudioPercent(gVoiceLevel));
	WritePrivateProfileStringA("Audio", "VoiceLevel", buf, iniPath);

	sprintf_s(buf, "%d", ClampAudioPercent(gMovieLevel));
	WritePrivateProfileStringA("Audio", "MovieLevel", buf, iniPath);

	sprintf_s(buf, "%d", gAudioMono ? 1 : 0);
	WritePrivateProfileStringA("Audio", "AudioMode", buf, iniPath);
}

const char* GetDisplayModeLabel(int mode)
{
	switch (mode)
	{
		case DISPLAY_FULLSCREEN: return "FULLSCREEN";
		case DISPLAY_WINDOWED:   return "WINDOWED";
		case DISPLAY_BORDERLESS: return "BORDERLESS";
		default:                 return "WINDOWED";
	}
}

void ApplyDisplayMode(HWND hwnd, int mode, int width, int height)
{
	if (!hwnd) return;

	gDisplayMode = mode;
	SaveDisplayConfig();

	int screenW = GetSystemMetrics(SM_CXSCREEN);
	int screenH = GetSystemMetrics(SM_CYSCREEN);

	if (width <= 0) width = 640;
	if (height <= 0) height = 480;

	if (mode == DISPLAY_WINDOWED)
	{
		DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
		SetWindowLongA(hwnd, GWL_STYLE, style);

		RECT rc = { 0, 0, width, height };
		AdjustWindowRect(&rc, style, FALSE);

		int winW = rc.right - rc.left;
		int winH = rc.bottom - rc.top;
		int posX = (screenW - winW) / 2;
		int posY = (screenH - winH) / 2;

		SetWindowPos(hwnd, HWND_NOTOPMOST, posX, posY, winW, winH, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
	}
	else
	{
		DWORD style = WS_POPUP | WS_VISIBLE;
		SetWindowLongA(hwnd, GWL_STYLE, style);
		SetWindowPos(hwnd, HWND_TOP, 0, 0, screenW, screenH, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
	}
}