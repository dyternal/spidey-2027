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

// Audio ayarlari (0 - 100 arasi yuzdelik degerler, Mono: 0 = Stereo, 1 = Mono)
extern int gMusicSfxLevel;
extern int gVoiceLevel;
extern int gMovieLevel;
extern int gAudioMono;
extern int gFpsLimit; // 30, 60 veya 120

void LoadDisplayConfig();
void SaveDisplayConfig();
void ApplyDisplayMode(HWND hwnd, int mode, int width, int height);
const char* GetDisplayModeLabel(int mode);

void ApplyAudioConfig();
const char* GetAudioModeLabel(int mono);

#endif