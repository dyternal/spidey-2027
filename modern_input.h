#pragma once

#include "export.h"

#include <windows.h>



void MODERNINPUT_Init(HWND hwnd);

void MODERNINPUT_Shutdown(void);



u8 MODERNINPUT_PollKeyboard(void);

u8 MODERNINPUT_GetKeyState(u8 dik);

void MODERNINPUT_SetKeyState(u8 dik, u8 state);



u8 MODERNINPUT_PollMouse(i32* outDx, i32* outDy);

u8 MODERNINPUT_GetMouseButtonState(u8 btn);

void MODERNINPUT_SetMouseButtonState(u8 btn, u8 state);



u8 MODERNINPUT_PollController(i32* outX, i32* outY, i32* outPov);

u8 MODERNINPUT_GetControllerButtonState(u8 btn);

i32 MODERNINPUT_GetNumControllerButtons(void);