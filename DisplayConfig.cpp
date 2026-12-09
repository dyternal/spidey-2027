#include "DisplayConfig.h"
#include "my_types.h"
#include <cstdio>
#include <cstring>

int gDisplayMode = DISPLAY_WINDOWED;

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