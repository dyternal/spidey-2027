#include "DisplayConfig.h"
#include <cstdio>
#include <cstring>

int gDisplayMode = DISPLAY_WINDOWED;

static void GetSpiderIniPath(char* outPath, size_t size)
{
	GetModuleFileNameA(NULL, outPath, (DWORD)size);
	char* lastSlash = strrchr(outPath, '\\');
	if (lastSlash)
		*(lastSlash + 1) = '\0';
	strncat_s(outPath, size, "spider.ini", _TRUNCATE);
}

void LoadDisplayConfig()
{
	char iniPath[MAX_PATH];
	GetSpiderIniPath(iniPath, sizeof(iniPath));

	gDisplayMode = GetPrivateProfileIntA("Display", "DisplayMode", DISPLAY_WINDOWED, iniPath);
	if (gDisplayMode < DISPLAY_FULLSCREEN || gDisplayMode > DISPLAY_BORDERLESS)
		gDisplayMode = DISPLAY_WINDOWED;

	SaveDisplayConfig();
}

void SaveDisplayConfig()
{
	char iniPath[MAX_PATH];
	GetSpiderIniPath(iniPath, sizeof(iniPath));

	char buf[16];
	sprintf_s(buf, "%d", gDisplayMode);
	WritePrivateProfileStringA("Display", "DisplayMode", buf, iniPath);
}

const char* GetDisplayModeLabel(int mode)
{
	switch (mode)
	{
		case DISPLAY_FULLSCREEN: return "fullscreen";
		case DISPLAY_WINDOWED:   return "windowed";
		case DISPLAY_BORDERLESS: return "borderless";
		default:                 return "borderless";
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
