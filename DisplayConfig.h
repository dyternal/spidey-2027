#pragma once

#ifndef DISPLAY_CONFIG_H
#define DISPLAY_CONFIG_H

#include <windows.h>

enum EDisplayMode
{
    DISPLAY_FULLSCREEN = 0,
    DISPLAY_WINDOWED   = 1,
    DISPLAY_BORDERLESS = 2
};

extern int gDisplayMode;

void LoadDisplayConfig();
void SaveDisplayConfig();
void ApplyDisplayMode(HWND hwnd, int mode, int width, int height);
const char* GetDisplayModeLabel(int mode);

#endif
