#include "PCTimer.h"
#include "non_win32.h"
#include "utils.h"
#include "my_patch.h"

#include "validate.h"

EXPORT i32 gPcTimerPaused;

EXPORT u32 gTimerInitOne;
EXPORT u32 gTimerInitTwo;

#ifndef _WIN32
#define LPTIMECALLBACK void*
#endif
EXPORT LPTIMECALLBACK fptc;

EXPORT f64 gTimerMsInterval;

EXPORT STimerInfo gTimerInfo;
EXPORT f64 gTimerVblankRelated;

// @FIXME
#ifndef _WIN32

struct TIMECAPS
{
	u32 wPeriodMin;
	u32 wPeriodMax;
};

void onexit(...)
{
}

void timeKillEvent(UINT)
{
}

u32 timeSetEvent(...)
{
	return 69;
}

void timeBeginPeriod(...)
{
}

bool timeGetDevCaps(...)
{
}
#endif

TIMECAPS ptc;

#ifdef _WIN32
static LARGE_INTEGER g_qpcFreq;
static LARGE_INTEGER g_qpcLast;
static f64 g_qpcVblankAccum = 0.0;
static UINT g_60fpsTimerId = 0;

static void CALLBACK Timer60HzCallback(UINT, UINT, DWORD_PTR, DWORD_PTR, DWORD_PTR)
{
	if (*reinterpret_cast<i32*>(0x00ADB4D8)) // gPcTimerPaused
		return;

	LARGE_INTEGER now;
	QueryPerformanceCounter(&now);
	f64 dt = (f64)(now.QuadPart - g_qpcLast.QuadPart) / (f64)g_qpcFreq.QuadPart;
	g_qpcLast = now;
	if (dt < 0.0 || dt > 0.25) dt = 1.0 / 60.0;

	g_qpcVblankAccum += dt * 60.0;
	typedef void (*MyVSyncFn)(void);
	MyVSyncFn myVSync = reinterpret_cast<MyVSyncFn>(0x004E5CF0);
	while (g_qpcVblankAccum >= 1.0)
	{
		myVSync();
		g_qpcVblankAccum -= 1.0;
	}
}

static void WaitVblanks60(u32 count)
{
	u32 target = G_VBLANKS + count;
	DWORD start = GetTickCount();
	DWORD maxMs = count * 25 + 250;
	while ((i32)(G_VBLANKS - target) < 0)
	{
		if (*reinterpret_cast<i32*>(0x00ADB4D8)) break;
		if (GetTickCount() - start > maxMs) break;
		Sleep(1);
	}
}
#endif

// @Ok
void PCTIMER_Init(void)
{
#ifdef _WIN32
	QueryPerformanceFrequency(&g_qpcFreq);
	QueryPerformanceCounter(&g_qpcLast);
	g_qpcVblankAccum = 0.0;
	timeBeginPeriod(1);
	g_60fpsTimerId = timeSetEvent(1, 1, (LPTIMECALLBACK)Timer60HzCallback, 0, TIME_PERIODIC);
	*reinterpret_cast<UINT*>(0x00ADB450) = g_60fpsTimerId;
	return;
#endif
	gTimerInfo.uTimerID = 0;
	gTimerInfo.field_4 = 0;
	ptc.wPeriodMin = 0;
	gTimerInfo.uPeriod = 0;
	gTimerInfo.field_C = 0;
	ptc.wPeriodMax = 0;
	fptc = 0;

	if (timeGetDevCaps(&ptc, sizeof(ptc)))
	{
		gTimerInfo.uTimerID = 0;
		print_if_false(0, "\t\tD3DTimer init error!");
		return;
	}

	UINT wPeriodMin = ptc.wPeriodMin;
	if (wPeriodMin <= 16)
		wPeriodMin = 16;

	UINT wPeriodMax;
	if (wPeriodMin < ptc.wPeriodMax)
	{
		if (ptc.wPeriodMin > 16)
		{
			wPeriodMax = ptc.wPeriodMin;
		}
		else
		{
			wPeriodMax = 16;
		}
	}
	else
	{
		wPeriodMax = ptc.wPeriodMax;
	}

	gTimerInfo.uPeriod = wPeriodMax;

	printf(
		"t\tPCTimer - Min: %i, Max: %i, Ideal: %i, Used:%i\r\n",
		ptc.wPeriodMin,
		ptc.wPeriodMax,
		16,
		wPeriodMax);

	u32 uResolution = gTimerInfo.uPeriod;
    u32 uDelay = 16;

	gTimerInfo.field_4 = 16;

	// make clang happy :)
#ifdef _WIN32
	fptc = TimerCallback;
#else
	fptc = reinterpret_cast<void*>(TimerCallback);
#endif

	if (gTimerInfo.uPeriod > 0x10)
	{
		print_if_false(0, "Timer low resolution error!");
		uResolution = gTimerInfo.uPeriod;
		uDelay = gTimerInfo.uPeriod;
		gTimerInfo.field_4 = gTimerInfo.uPeriod;
	}

	gTimerInfo.uTimerID = timeSetEvent(uDelay, uResolution, fptc, (DWORD)&gTimerInfo, 1);

	gTimerMsInterval = (f64)gTimerInfo.field_4 * 60.0 / 1000.0;
	timeBeginPeriod(gTimerInfo.uPeriod);

	onexit(PCTIMER_Kill);
}

// @Ok
// @Matching
i32 PCTIMER_Kill(void)
{
#ifdef _WIN32
	if (g_60fpsTimerId)
	{
		timeKillEvent(g_60fpsTimerId);
		timeEndPeriod(1);
		g_60fpsTimerId = 0;
		*reinterpret_cast<UINT*>(0x00ADB450) = 0;
	}
	return 0;
#endif
	if (gTimerInfo.uTimerID)
	{
		timeKillEvent(gTimerInfo.uTimerID);
		gTimerInfo.uTimerID = 0;
	}

	return 0;
}

void patch_PCTimer(void)
{
	PATCH_PUSH_RET(0x00510FE0, PCTIMER_Init);
	PATCH_PUSH_RET(0x00510FC0, PCTIMER_Kill);
	PATCH_PUSH_RET(0x004E5D60, WaitVblanks60);
}

// @Ok
// @Matching
void PCTIMER_Pause(void)
{
	gPcTimerPaused = 1;
}

// @Ok
// @Matching
void PCTIMER_Resume(void)
{
	gPcTimerPaused = 0;
}

// @Ok
// @Matching
void CALLBACK TimerCallback(
	UINT uTimerID,
	UINT uMsg,
	unsigned long dwUser,
	unsigned long dw1,
	unsigned long dw2)
{
	STimerInfo* pTimeInfo = reinterpret_cast<STimerInfo*>(dwUser);

	if (!gPcTimerPaused)
	{
		gTimerMsInterval = (f64)pTimeInfo->field_4 * 60.0 / 1000.0;
		pTimeInfo->field_C += pTimeInfo->field_4;
		gTimerVblankRelated += gTimerMsInterval;

		u32 newTime = gTimerVblankRelated;
		while ( newTime > Vblanks )
			MyVSync();
	}
	
}

void validate_STimerInfo(void)
{
	VALIDATE_SIZE(STimerInfo, 0x10);

	VALIDATE(STimerInfo, uTimerID, 0x0);
	VALIDATE(STimerInfo, field_4, 0x4);
	VALIDATE(STimerInfo, uPeriod, 0x8);
	VALIDATE(STimerInfo, field_C, 0xC);
}
