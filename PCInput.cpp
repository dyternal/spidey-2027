#include "PCInput.h"
#include "SpideyDX.h"
#include "DXsound.h"
#include "non_win32.h"
#include "DXinit.h"
#include "modern_input.h"
#include "my_patch.h"

#include <cstring>
#include <cstdio>

#include "validate.h"

EXPORT u8 gMouseStatus;

EXPORT i32 gMouseBoundOne;
EXPORT i32 gMouseBoundTwo;
EXPORT i32 gMouseBoundThree;
EXPORT i32 gMouseBoundFour;

EXPORT i32 gMouseX;
EXPORT i32 gMouseY;

EXPORT i32 gMouseHotSpotX;
EXPORT i32 gMouseHotSpotY;

EXPORT u32 gPcInputTickRelated;

EXPORT i32 gOldMouseX;
EXPORT i32 gOldMouseY;

EXPORT i32 gControllerX;
EXPORT i32 gControllerY;

EXPORT u8 gDefaultKeyboardMappings[0x70] =
{
  0x01, 0x00, 0x00, 0x00, 0xC8, 0x00, 0x00, 0x00, 0x02, 0x00, 
  0x00, 0x00, 0xD0, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 
  0xCB, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0xCD, 0x00, 
  0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 
  0x20, 0x00, 0x00, 0x00, 0x4D, 0x00, 0x00, 0x00, 0x40, 0x00, 
  0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 
  0x48, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x47, 0x00, 
  0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00, 
  0x00, 0x04, 0x00, 0x00, 0x49, 0x00, 0x00, 0x00, 0x00, 0x10, 
  0x00, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 
  0x0F, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 
  0x00, 0x00
};

EXPORT u8 gKeyboardMappings[0x70] =
{
  0x01, 0x00, 0x00, 0x00, 0xC8, 0x00, 0x00, 0x00, 0x02, 0x00, 
  0x00, 0x00, 0xD0, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 
  0xCB, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0xCD, 0x00, 
  0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x50, 0x00, 0x00, 0x00, 
  0x20, 0x00, 0x00, 0x00, 0x4D, 0x00, 0x00, 0x00, 0x40, 0x00, 
  0x00, 0x00, 0x4B, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 
  0x48, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x47, 0x00, 
  0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x51, 0x00, 0x00, 0x00, 
  0x00, 0x04, 0x00, 0x00, 0x49, 0x00, 0x00, 0x00, 0x00, 0x10, 
  0x00, 0x00, 0x1C, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 
  0x0F, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 
  0x00, 0x00
};

EXPORT u8 gControllerMappings[0x70] =
{
  0x01, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x02, 0x00, 
  0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 
  0x00, 0x40, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x40, 
  0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 
  0x20, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x40, 0x00, 
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 
  0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x06, 0x00, 
  0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 
  0x00, 0x04, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x10, 
  0x00, 0x00, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 
  0x00, 0x40, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 
  0x00, 0x00
};

EXPORT u8 gDefaultControllerMappings[0x70] =
{
  0x01, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x02, 0x00, 
  0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 
  0x00, 0x40, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x40, 
  0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 
  0x20, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x40, 0x00, 
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 
  0x01, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x06, 0x00, 
  0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 
  0x00, 0x04, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00, 0x00, 0x10, 
  0x00, 0x00, 0x0B, 0x00, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 
  0x00, 0x40, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 
  0x00, 0x00
};

static u8* g_pActiveKbMappings = gKeyboardMappings;
static u8* g_pActivePadMappings = gControllerMappings;

static u8 g_prevKeyPressed[256] = {};
static u8 g_currKeyPressed[256] = {};
static u8 g_prevPadPressed[256] = {};
static u8 g_currPadPressed[256] = {};

int PCINPUT_GetMouseStatus(void)
{
	return gMouseStatus;
}

void PCINPUT_SetMouseBounds(int a1, int a2, int a3, int a4)
{
	gMouseBoundOne = a1;
	gMouseBoundTwo = a2;
	gMouseBoundThree = a3;
	gMouseBoundFour = a4;
}

void PCINPUT_GetMousePosition(int *x, int *y)
{
	*x = gMouseX;
	*y = gMouseY;
}

EXPORT u8 gControllerAxesRelatedOne;
EXPORT i32 gControllerAxesRelatedTwo = -1;

void PCINPUT_FreezeControllerAxes(void)
{
	gControllerAxesRelatedOne = 1;
	gControllerAxesRelatedTwo = -1;
}

INLINE void PCINPUT_ClearKeyState(u8 a1)
{
	MODERNINPUT_SetKeyState(a1, 0);
	g_currKeyPressed[a1] = 0;
	g_prevKeyPressed[a1] = 0;
}

void PCINPUT_ClearMouseState(u8 a1)
{
	MODERNINPUT_SetMouseButtonState(a1, 0);
}

u8 PCINPUT_GetControllerDirections(void)
{
  u8 result = 0;

  if (!gControllerAxesRelatedOne)
  {
    if (gControllerX < -250)
      result = 4;
    if (gControllerX > 250)
      result |= 8u;
    if (gControllerY < -250)
      result |= 1u;
    if (gControllerY > 250)
      result |= 2u;
  }

  if (gControllerAxesRelatedTwo != -1)
  {
    if (gControllerAxesRelatedTwo > 18000)
      result |= 4u;

    if (gControllerAxesRelatedTwo > 0 && gControllerAxesRelatedTwo < 18000)
      result |= 8u;

    if (gControllerAxesRelatedTwo < 9000 || gControllerAxesRelatedTwo > 27000)
      result |= 1u;

    if (gControllerAxesRelatedTwo > 9000 && gControllerAxesRelatedTwo < 27000)
      result |= 2;
  }

  return result;
}

void PCINPUT_GetControllerMappingForAction(u32 a1, u32* a2)
{
	SMapping* mappings = reinterpret_cast<SMapping*>(g_pActivePadMappings);
	for(i32 i = 0;; i++)
	{
		if (mappings[i].field_0 == 0x8000)
			break;

		if (a1 == mappings[i].field_0)
		{
			*a2 = mappings[i].field_4;
			return;
		}
	}

	*a2 = 0x4000;
}

void PCINPUT_GetKeyboardMappingForAction(
		u32 a1,
		u32* a2)
{
	SMapping* mappings = reinterpret_cast<SMapping*>(g_pActiveKbMappings);
	for(i32 i = 0;; i++)
	{
		if (mappings[i].field_0 == 0x8000)
			break;

		if (a1 == mappings[i].field_0)
		{
			*a2 = mappings[i].field_4;
			return;
		}
	}

	*a2 = 0x4000;
}

void PCINPUT_GetMappedStates(u32* a1, u32* a2)
{
	*a1 = 0;
	*a2 = 0;

	SMapping* kbMappings = reinterpret_cast<SMapping*>(g_pActiveKbMappings);
	if (PCINPUT_PollKeyboard())
	{
		for (i32 i = 0; ; i++)
		{
			if (kbMappings[i].field_0 == 0x8000)
				break;
			
			if (kbMappings[i].field_4 == 0x4000)
				continue;

			u8 key = static_cast<u8>(kbMappings[i].field_4);
			if (PCINPUT_IsKeyPressed(key, 0))
				*a1 |= kbMappings[i].field_0;

			if (PCINPUT_IsKeyPressed(key, 1))
				*a2 |= kbMappings[i].field_0;
		}
	}

	SMapping* controllerMappings = reinterpret_cast<SMapping*>(g_pActivePadMappings);
	if (PCINPUT_PollController())
	{
		u8 dirs = PCINPUT_GetControllerDirections();
		*a1 |= dirs;

		for (i32 j = 0; ; j++)
		{
			if (controllerMappings[j].field_0 == 0x8000)
				break;
			
			if (controllerMappings[j].field_4 == 0x4000)
				continue;

			u8 btn = static_cast<u8>(controllerMappings[j].field_4);
			if (PCINPUT_IsControllerButtonPressed(btn, 0))
				*a1 |= controllerMappings[j].field_0;

			if (PCINPUT_IsControllerButtonPressed(btn, 1))
				*a2 |= controllerMappings[j].field_0;
		}
	}

	static u32 s_lastLoggedState = 0;
	if (*a1 != s_lastLoggedState)
	{
		s_lastLoggedState = *a1;
		char logPath[MAX_PATH];
		if (GetTempPathA(MAX_PATH, logPath))
		{
			strcat(logPath, "spidey_input.log");
			if (FILE* f = fopen(logPath, "a"))
			{
				fprintf(f, "[%lu] MappedStates -> held=0x%04X, edge=0x%04X\n", GetTickCount(), *a1, *a2);
				fclose(f);
			}
		}
	}
	// Ekrana anlik test yazisi bas (Enter = 0x1000)
	if (*a1 & 0x1000)
	{
		HWND hw = *reinterpret_cast<HWND*>(0x006B58D0);
		if (!hw) hw = gHwnd;
		if (hw)
		{
			HDC hdc = GetDC(hw);
			if (hdc)
			{
				RECT rc;
				GetClientRect(hw, &rc);
				SetBkMode(hdc, OPAQUE);
				SetBkColor(hdc, RGB(0, 0, 0));
				SetTextColor(hdc, RGB(0, 255, 0));
				const char* msg = "  ENTER PRESSED! (0x1000)  ";
				TextOutA(hdc, (rc.right / 2) - 90, rc.bottom / 2, msg, (int)strlen(msg));
				ReleaseDC(hw, hdc);
			}
		}
	}
}

void PCINPUT_GetMouseHotspotPosition(i32* a1, i32* a2)
{
	*a1 = gMouseX + gMouseHotSpotX * gGameResolutionX / 640;
	*a2 = gMouseY + gMouseHotSpotY * gGameResolutionY / 480;
}

i32 PCINPUT_GetNumControllerButtons(void)
{
	return MODERNINPUT_GetNumControllerButtons();
}

u8 PCINPUT_Initialize(void)
{
#ifdef _WIN32
	HWND hwnd = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hwnd) hwnd = gHwnd;
	MODERNINPUT_Init(hwnd);
#else
	MODERNINPUT_Init(gHwnd);
#endif

	if ((gRenderTest & 0x10) == 0)
	{
		gMouseStatus = 1;
	}

	return 1;
}

static u32 s_lastKbPollTick = 0;
static u32 s_lastPadPollTick = 0;

i32 PCINPUT_IsControllerButtonPressed(u8 a1, i32 a2)
{
	if (GetTickCount() - s_lastPadPollTick > 50)
		PCINPUT_PollController();
	if (a2)
		return (g_currPadPressed[a1] != 0 && g_prevPadPressed[a1] == 0) ? 1 : 0;
	else
		return g_currPadPressed[a1] != 0 ? 1 : 0;
}

INLINE i32 PCINPUT_IsKeyPressed(u8 a1, i32 a2)
{
	if (GetTickCount() - s_lastKbPollTick > 50)
		PCINPUT_PollKeyboard();
	if (a2)
		return (g_currKeyPressed[a1] != 0 && g_prevKeyPressed[a1] == 0) ? 1 : 0;
	else
		return g_currKeyPressed[a1] != 0 ? 1 : 0;
}

i32 PCINPUT_IsMouseButtonPressed(u8 a1, i32 a2)
{
	u8 st = MODERNINPUT_GetMouseButtonState(a1);
	if (a2)
		return (st == 0xFF) ? 1 : 0;
	else
		return (st & 0x01) != 0 ? 1 : 0;
}

i32 PCINPUT_IsMouseButtonReleased(u8 button)
{
	return MODERNINPUT_GetMouseButtonState(button) == 0x80;
}

i32 PCINPUT_IsMouseOver(
		i32 a1,
		i32 a2,
		i32 a3,
		i32 a4)
{
	i32 mouseX = gMouseX + gMouseHotSpotX * gGameResolutionX / 640;
	i32 mouseY = gMouseY + gMouseHotSpotY * gGameResolutionY / 480;

	return mouseX > a1 && mouseX < a3 && mouseY > a2 && mouseY < a4;
}

INLINE u8 PCINPUT_PollController(void)
{
	HWND fg = GetForegroundWindow();
	HWND hw = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hw) hw = gHwnd;
	if (hw && fg != hw && !IsChild(fg, hw))
	{
		memset(g_prevPadPressed, 0, sizeof(g_prevPadPressed));
		memset(g_currPadPressed, 0, sizeof(g_currPadPressed));
		return 0;
	}

	u32 now = GetTickCount();
	if (now - s_lastPadPollTick < 8)
		return 1;
	s_lastPadPollTick = now;

	memcpy(g_prevPadPressed, g_currPadPressed, sizeof(g_currPadPressed));
	if (MODERNINPUT_PollController(&gControllerX, &gControllerY, &gControllerAxesRelatedTwo))
	{
		for (int i = 0; i < 256; ++i)
		{
			g_currPadPressed[i] = (MODERNINPUT_GetControllerButtonState(static_cast<u8>(i)) & 0x01) ? 1 : 0;
		}
	}

	if (gControllerAxesRelatedOne &&
			gControllerX < 250 &&
			gControllerX > -250 &&
			gControllerY < 250 &&
			gControllerY > -250)
	{
		gControllerAxesRelatedOne = 0;
	}

	return 1;
}

INLINE u8 PCINPUT_PollKeyboard(void)
{
	HWND fg = GetForegroundWindow();
	HWND hw = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hw) hw = gHwnd;
	if (hw && fg != hw && !IsChild(fg, hw))
	{
		memset(g_prevKeyPressed, 0, sizeof(g_prevKeyPressed));
		memset(g_currKeyPressed, 0, sizeof(g_currKeyPressed));
		return 0;
	}

	u32 now = GetTickCount();
	if (now - s_lastKbPollTick < 8)
		return 1;
	s_lastKbPollTick = now;

	memcpy(g_prevKeyPressed, g_currKeyPressed, sizeof(g_currKeyPressed));
	if (MODERNINPUT_PollKeyboard())
	{
		for (int i = 0; i < 256; ++i)
		{
			g_currKeyPressed[i] = (MODERNINPUT_GetKeyState(static_cast<u8>(i)) & 0x01) ? 1 : 0;
		}
	}

	checkDebugKeypress();
	return 1;
}

void PCINPUT_RestoreDefaultControllerSettings(void)
{
	memcpy(g_pActivePadMappings, gDefaultControllerMappings, sizeof(gControllerMappings));
}

void PCINPUT_RestoreDefaultKeyboardSettings(void)
{
	memcpy(g_pActiveKbMappings, gDefaultKeyboardMappings, sizeof(gKeyboardMappings));
}

void PCINPUT_SetControllerMappingForAction(u32 a1, u32 a2)
{
	SMapping* mappings = reinterpret_cast<SMapping*>(g_pActivePadMappings);
	for(i32 i = 0;; i++)
	{
		if (mappings[i].field_0 == 0x8000)
			break;

		if (a1 == mappings[i].field_0)
		{
			mappings[i].field_4 = a2;
			return;
		}
	}
}

void PCINPUT_SetKeyboardMappingForAction(u32 a1, u32 a2)
{
	SMapping* mappings = reinterpret_cast<SMapping*>(g_pActiveKbMappings);
	for(i32 i = 0;; i++)
	{
		if (mappings[i].field_0 == 0x8000)
			break;

		if (a1 == mappings[i].field_0)
		{
			mappings[i].field_4 = a2;
			return;
		}
	}
}

void PCINPUT_SetMouseHotspot(
		i32 a1,
		i32 a2)
{
	gMouseHotSpotX = a1;
	gMouseHotSpotY = a2;
}

INLINE void PCINPUT_SetMousePosition(
		i32 newMouseX,
		i32 newMouseY)
{
	i32 adjustedX;
	i32 adjustedY;

	adjustedX = newMouseX;
	if ( newMouseX < gMouseBoundOne )
		adjustedX = gMouseBoundOne;
	if ( adjustedX > gMouseBoundThree )
		adjustedX = gMouseBoundThree;

	adjustedY = newMouseY;
	if ( adjustedY < gMouseBoundTwo )
		adjustedY = gMouseBoundTwo;
	if ( adjustedY > gMouseBoundFour )
		adjustedY = gMouseBoundFour;

	gMouseX = adjustedX;
	gMouseY = adjustedY;
}

u8 PCINPUT_SetupForceFeedbackSineEffect(i32, f32)
{
	return 1;
}

void PCINPUT_Shutdown(void)
{
	MODERNINPUT_Shutdown();
}

u8 PCINPUT_StartForceFeedbackEffect(void)
{
	return 1;
}

u8 PCINPUT_StopForceFeedbackEffect(void)
{
	return 1;
}

EXPORT f32 ONE_FLOAT = 1.0f;

u8 PCINPUT_UpdateMouse(void)
{
	i32 v5 = 0;
	i32 v6 = 0;
	if ( !gMouseStatus || !MODERNINPUT_PollMouse(&v5, &v6) )
		return 0;

	gOldMouseX = gMouseX;
	gOldMouseY = gMouseY;

	gMouseX += (i32)(v6 * ONE_FLOAT);
	gMouseY += (i32)(v5 * ONE_FLOAT);

	PCINPUT_SetMousePosition(gMouseX, gMouseY);

	return gOldMouseX != gMouseX || gOldMouseY != gMouseY;
}

INLINE void checkDebugKeypress(void)
{
	if (GetTickCount() >= gPcInputTickRelated &&
			PCINPUT_IsKeyPressed(0x43, 0))
	{
		DXPOLY_SaveScreen();
		PCINPUT_ClearKeyState(0x1F);
		gPcInputTickRelated = GetTickCount() + 500;
	}
}

void validate_SMapping(void)
{
	VALIDATE_SIZE(SMapping, 0x8);

	VALIDATE(SMapping, field_0, 0x0);
	VALIDATE(SMapping, field_4, 0x4);
}

#ifdef _WIN32
static u32 FindBytes(u32 start, u32 end, const u8* pat, size_t len)
{
	for (u32 addr = start; addr + len <= end; ++addr)
	{
		if (memcmp(reinterpret_cast<void*>(addr), pat, len) == 0)
			return addr;
	}
	return 0;
}

static u32 FindFunctionStart(u32 refAddr)
{
	for (u32 p = refAddr; p > refAddr - 0x200 && p > 0x00401000; --p)
	{
		u8 prev = *reinterpret_cast<u8*>(p - 1);
		if ((prev == 0xCC || prev == 0xC3 || prev == 0x90) && ((p & 0xF) == 0))
			return p;
	}
	for (u32 p = refAddr; p > refAddr - 0x200 && p > 0x00401000; --p)
	{
		u8 prev = *reinterpret_cast<u8*>(p - 1);
		if (prev == 0xCC)
			return p;
	}
	return 0;
}

static u32 FindFuncReferencingImm32(u32 start, u32 end, u32 imm)
{
	u8 bytes[4];
	memcpy(bytes, &imm, 4);
	u32 ref = FindBytes(start, end, bytes, 4);
	if (!ref) return 0;
	return FindFunctionStart(ref);
}

static u32 ExtractInputCall(u32 fnStart, int callIndex)
{
	int count = 0;
	for (u32 p = fnStart; p < fnStart + 0x260; ++p)
	{
		u8 op = *reinterpret_cast<u8*>(p);
		if (op == 0xCC) break;
		if (op == 0xE8)
		{
			i32 rel = *reinterpret_cast<i32*>(p + 1);
			u32 target = p + 5 + rel;
			if (target >= 0x0050A000 && target <= 0x0050AD00)
			{
				if (count == callIndex)
					return target;
				count++;
			}
			p += 4;
		}
	}
	return 0;
}

static u32 FindCallInRange(u32 fnStart, u32 rangeMin, u32 rangeMax, int callIndex)
{
	int count = 0;
	for (u32 p = fnStart; p < fnStart + 0x260; ++p)
	{
		u8 op = *reinterpret_cast<u8*>(p);
		if (op == 0xCC) break;
		if (op == 0xE8)
		{
			i32 rel = *reinterpret_cast<i32*>(p + 1);
			u32 target = p + 5 + rel;
			if (target >= rangeMin && target <= rangeMax)
			{
				if (count == callIndex)
					return target;
				count++;
			}
			p += 4;
		}
	}
	return 0;
}

static u8 __cdecl Hook_DXINPUT_PollKeyboard(void)
{
	return PCINPUT_PollKeyboard();
}

static u8 __cdecl Hook_DXINPUT_GetKeyState(u8 dik)
{
	return PCINPUT_IsKeyPressed(dik, 0) ? 0x80 : 0x00;
}

static u8 __cdecl Hook_DXINPUT_PollController(void)
{
	return PCINPUT_PollController();
}

static u8 __cdecl Hook_DXINPUT_PollMouse(void)
{
	return PCINPUT_UpdateMouse();
}

void patch_PCInput(void)
{
	char logPath[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, logPath);
	if (n > 0 && n < MAX_PATH - 20)
		strcat(logPath, "spidey_input.log");
	else
		strcpy(logPath, "spidey_input.log");

	FILE* lf = fopen(logPath, "w");
	if (lf)
	{
		fprintf(lf, "=== patch_PCInput started ===\n");
		fflush(lf);
	}

	g_pActiveKbMappings  = reinterpret_cast<u8*>(0x00568398);
	g_pActivePadMappings = reinterpret_cast<u8*>(0x00568408);

	auto HookAddr = [&](const char* name, u32 addr, void* dest) {
		if (addr)
		{
			PATCH_PUSH_RET(addr, dest);
			if (lf) fprintf(lf, "HOOKED %-38s at 0x%08X\n", name, addr);
		}
		else
		{
			if (lf) fprintf(lf, "MISS   %-38s\n", name);
		}
	};

	g_pActiveKbMappings = reinterpret_cast<u8*>(0x00568398);
	g_pActivePadMappings = reinterpret_cast<u8*>(0x00568408);

	HookAddr("PCINPUT_GetMappedStates",                  0x0050A190,    (void*)PCINPUT_GetMappedStates);
	HookAddr("PCINPUT_GetKeyboardMappingForAction",      0x0050A400,    (void*)PCINPUT_GetKeyboardMappingForAction);
	HookAddr("PCINPUT_GetControllerMappingForAction",    0x0050A450,    (void*)PCINPUT_GetControllerMappingForAction);
	HookAddr("PCINPUT_RestoreDefaultKeyboardSettings",   0x0050A520,    (void*)PCINPUT_RestoreDefaultKeyboardSettings);
	HookAddr("PCINPUT_RestoreDefaultControllerSettings", 0x0050A540,    (void*)PCINPUT_RestoreDefaultControllerSettings);
	HookAddr("PCINPUT_Initialize",                       0x0050A560,    (void*)PCINPUT_Initialize);
	HookAddr("PCINPUT_IsKeyPressed",                     0x0050A650,    (void*)PCINPUT_IsKeyPressed);
	HookAddr("PCINPUT_IsControllerButtonPressed",        0x0050A680,    (void*)PCINPUT_IsControllerButtonPressed);
	HookAddr("PCINPUT_GetMouseHotspotPosition",          0x0050A770,    (void*)PCINPUT_GetMouseHotspotPosition);
	HookAddr("PCINPUT_IsMouseButtonPressed",             0x0050A7D0,    (void*)PCINPUT_IsMouseButtonPressed);
	HookAddr("PCINPUT_IsMouseButtonReleased",            0x0050A800,    (void*)PCINPUT_IsMouseButtonReleased);
	HookAddr("PCINPUT_IsMouseOver",                      0x0050A820,    (void*)PCINPUT_IsMouseOver);
	HookAddr("PCINPUT_UpdateMouse",                      0x0050A8A0,    (void*)PCINPUT_UpdateMouse);

	HWND hwnd = *reinterpret_cast<HWND*>(0x006B58D0);
	if (!hwnd) hwnd = gHwnd;
	MODERNINPUT_Init(hwnd);

	if (lf)
	{
		fflush(lf);
		fclose(lf);
	}
}
#else
void patch_PCInput(void)
{
}
#endif