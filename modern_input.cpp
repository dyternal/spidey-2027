#include "modern_input.h"

#include "SpideyDX.h"

#include <cstring>

#include <cstdio>

#include <cstdarg>



struct XINPUT_GAMEPAD_COMPAT {

	WORD wButtons;

	BYTE bLeftTrigger;

	BYTE bRightTrigger;

	SHORT sThumbLX;

	SHORT sThumbLY;

	SHORT sThumbRX;

	SHORT sThumbRY;

};



struct XINPUT_STATE_COMPAT {

	DWORD dwPacketNumber;

	XINPUT_GAMEPAD_COMPAT Gamepad;

};



typedef DWORD(WINAPI* PFN_XInputGetState)(DWORD, XINPUT_STATE_COMPAT*);



static HMODULE g_hXInput = nullptr;

static PFN_XInputGetState g_pfnXInputGetState = nullptr;

static HWND g_inputHwnd = nullptr;



static u8 g_keyState[256] = {};

static u8 g_mouseBtnState[8] = {};

static u8 g_padBtnState[32] = {};

static POINT g_lastCursor = {};

static bool g_hasLastCursor = false;

static bool g_lastFocused = false;

static bool g_lastPadConnected = false;



static void InputLog(const char* fmt, ...)

{

	char buf[512];

	va_list args;

	va_start(args, fmt);

	vsnprintf(buf, sizeof(buf), fmt, args);

	va_end(args);



	DXERR_printf("[ModernInput] %s\n", buf);



	char logPath[MAX_PATH];
	DWORD n = GetTempPathA(MAX_PATH, logPath);
	if (n > 0 && n < MAX_PATH - 20)
		strcat(logPath, "spidey_input.log");
	else
		strcpy(logPath, "spidey_input.log");

	FILE* f = fopen(logPath, "a");

	if (f)

	{

		fprintf(f, "[%lu] %s\n", GetTickCount(), buf);

		fclose(f);

	}

}



static u8 UpdateTransition(u8 prevState, bool isDown)

{

	bool wasDown = (prevState == 0xFF || prevState == 0x01);

	if (isDown)

		return wasDown ? 0x01 : 0xFF;

	return wasDown ? 0x80 : 0x00;

}



void MODERNINPUT_Init(HWND hwnd)

{

	FILE* f = fopen("modern_input.log", "w");

	if (f) fclose(f);



	g_inputHwnd = hwnd;

	memset(g_keyState, 0, sizeof(g_keyState));

	memset(g_mouseBtnState, 0, sizeof(g_mouseBtnState));

	memset(g_padBtnState, 0, sizeof(g_padBtnState));

	g_hasLastCursor = false;

	g_lastFocused = false;

	g_lastPadConnected = false;



	if (!g_pfnXInputGetState)

	{

		g_hXInput = LoadLibraryA("xinput1_4.dll");

		if (!g_hXInput)

			g_hXInput = LoadLibraryA("xinput9_1_0.dll");

		if (g_hXInput)

			g_pfnXInputGetState = reinterpret_cast<PFN_XInputGetState>(

				GetProcAddress(g_hXInput, "XInputGetState"));

	}



	InputLog("ModernInput is started! hwnd=0x%p, xinput=%s",

		hwnd, g_pfnXInputGetState ? "LOADED" : "NOT_FOUND");

}



void MODERNINPUT_Shutdown(void)

{

	InputLog("ModernInput shutdown.");

	if (g_hXInput)

	{

		FreeLibrary(g_hXInput);

		g_hXInput = nullptr;

		g_pfnXInputGetState = nullptr;

	}

}



u8 MODERNINPUT_PollKeyboard(void)

{

	if (!g_inputHwnd || !IsWindow(g_inputHwnd))

	{

		HWND h = *reinterpret_cast<HWND*>(0x006B58D0);

		if (!h) h = FindWindowA("Spiderman PC", nullptr);

		if (h)

		{

			g_inputHwnd = h;

			InputLog("Captured game HWND = 0x%p", g_inputHwnd);

		}

	}



	HWND fg = GetForegroundWindow();

	bool focused = (fg != nullptr && (fg == g_inputHwnd || IsChild(fg, g_inputHwnd)));



	if (focused != g_lastFocused)

	{

		InputLog("Focus changed -> %s (fg=0x%p, gameHwnd=0x%p)",

			focused ? "FOCUSED" : "UNFOCUSED (Alt+Tab)", fg, g_inputHwnd);

		g_lastFocused = focused;

	}



	bool downMap[256] = {};

	if (focused)

	{

		for (int vk = 1; vk < 255; ++vk)

		{

			if (GetAsyncKeyState(vk) & 0x8000)

			{

				UINT sc = MapVirtualKeyA(vk, MAPVK_VK_TO_VSC);

				if (vk == VK_UP || vk == VK_DOWN || vk == VK_LEFT || vk == VK_RIGHT ||

					vk == VK_INSERT || vk == VK_DELETE || vk == VK_HOME || vk == VK_END ||

					vk == VK_PRIOR || vk == VK_NEXT || vk == VK_RCONTROL || vk == VK_RMENU ||

					vk == VK_DIVIDE)

				{

					sc |= 0x80;

				}

				if (sc > 0 && sc < 256)

					downMap[sc] = true;

			}

		}

	}



	for (int i = 0; i < 256; ++i)

	{

		u8 next = UpdateTransition(g_keyState[i], downMap[i]);

		if (next == 0xFF)

		{

			InputLog("Key PRESSED: DIK=0x%02X", i);

		}

		g_keyState[i] = next;

	}



	return 1;

}



u8 MODERNINPUT_GetKeyState(u8 dik)

{

	return g_keyState[dik];

}



void MODERNINPUT_SetKeyState(u8 dik, u8 state)

{

	g_keyState[dik] = state;

}



u8 MODERNINPUT_PollMouse(i32* outDx, i32* outDy)

{

	*outDx = 0;

	*outDy = 0;



	HWND fg = GetForegroundWindow();

	bool focused = (fg != nullptr && (fg == g_inputHwnd || IsChild(fg, g_inputHwnd)));



	const int vks[3] = { VK_LBUTTON, VK_RBUTTON, VK_MBUTTON };

	for (int i = 0; i < 3; ++i)

	{

		bool down = focused && ((GetAsyncKeyState(vks[i]) & 0x8000) != 0);

		u8 next = UpdateTransition(g_mouseBtnState[i], down);

		if (next == 0xFF)

		{

			InputLog("Mouse button PRESSED: btn=%d", i);

		}

		g_mouseBtnState[i] = next;

	}



	if (!focused)

	{

		g_hasLastCursor = false;

		return 0;

	}



	POINT pt;

	if (GetCursorPos(&pt))

	{

		if (g_hasLastCursor)

		{

			*outDx = pt.y - g_lastCursor.y;

			*outDy = pt.x - g_lastCursor.x;

		}

		g_lastCursor = pt;

		g_hasLastCursor = true;

	}

	return 1;

}



u8 MODERNINPUT_GetMouseButtonState(u8 btn)

{

	return (btn < 8) ? g_mouseBtnState[btn] : 0;

}



void MODERNINPUT_SetMouseButtonState(u8 btn, u8 state)

{

	if (btn < 8)

		g_mouseBtnState[btn] = state;

}



u8 MODERNINPUT_PollController(i32* outX, i32* outY, i32* outPov)

{

	*outX = 0;

	*outY = 0;

	*outPov = -1;



	if (!g_pfnXInputGetState)

		return 0;



	XINPUT_STATE_COMPAT st = {};

	bool connected = (g_pfnXInputGetState(0, &st) == ERROR_SUCCESS);

	if (connected != g_lastPadConnected)

	{

		InputLog("XInput controller %s", connected ? "CONNECTED" : "DISCONNECTED");

		g_lastPadConnected = connected;

	}



	if (!connected)

		return 0;



	const int deadzone = 7849;

	int lx = st.Gamepad.sThumbLX;

	int ly = st.Gamepad.sThumbLY;

	if (lx > deadzone || lx < -deadzone)

		*outX = (lx * 1000) / 32767;

	if (ly > deadzone || ly < -deadzone)

		*outY = (-ly * 1000) / 32767;



	WORD b = st.Gamepad.wButtons;

	bool up = (b & 0x0001) != 0;

	bool dn = (b & 0x0002) != 0;

	bool lt = (b & 0x0004) != 0;

	bool rt = (b & 0x0008) != 0;

	if (up && rt) *outPov = 4500;

	else if (rt && dn) *outPov = 13500;

	else if (dn && lt) *outPov = 22500;

	else if (lt && up) *outPov = 31500;

	else if (up) *outPov = 0;

	else if (rt) *outPov = 9000;

	else if (dn) *outPov = 18000;

	else if (lt) *outPov = 27000;



	bool btns[12] = {

		(b & 0x1000) != 0,

		(b & 0x2000) != 0,

		(b & 0x4000) != 0,

		(b & 0x8000) != 0,

		(b & 0x0100) != 0,

		(b & 0x0200) != 0,

		st.Gamepad.bLeftTrigger > 64,

		st.Gamepad.bRightTrigger > 64,

		(b & 0x0020) != 0,

		(b & 0x0010) != 0,

		(b & 0x0040) != 0,

		(b & 0x0080) != 0

	};



	for (int i = 0; i < 12; ++i)

	{

		u8 next = UpdateTransition(g_padBtnState[i], btns[i]);

		if (next == 0xFF)

		{

			InputLog("Controller button PRESSED: btn=%d", i);

		}

		g_padBtnState[i] = next;

	}



	return 1;

}



u8 MODERNINPUT_GetControllerButtonState(u8 btn)

{

	return (btn < 32) ? g_padBtnState[btn] : 0;

}



i32 MODERNINPUT_GetNumControllerButtons(void)

{

	return 12;

}