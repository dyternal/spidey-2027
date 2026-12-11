#include "SpideyUI.h"
#include "modern_input.h"
#include <cstring>
#include <cstdio>
#include <cctype>
#include <cmath>

// DirectInput tus kodlari (modern_input.h ile uyumlu)
#ifndef DIK_ESCAPE
#define DIK_ESCAPE 0x01
#define DIK_RETURN 0x1C
#define DIK_SPACE  0x39
#define DIK_UP     0xC8
#define DIK_LEFT   0xCB
#define DIK_RIGHT  0xCD
#define DIK_DOWN   0xD0
#endif

namespace SpideyUI
{
	namespace
	{
		constexpr f32 kVirtualW = 512.0f;
		constexpr f32 kVirtualH = 240.0f;
		constexpr f32 kBaseFontScale = 0.85f; // .fnt glifleri 2x cozunurlukte saklandigi icin orijinal 0.5x olcek

		struct Context
		{
			bool initialized = false;
			bool inFrame = false;
			bool hasCommands = false;

			u32 screenW = 640;
			u32 screenH = 480;
			f32 dt = 0.016f;

			InputState input = {};
			bool prevUp = false;
			bool prevDown = false;
			bool prevLeft = false;
			bool prevRight = false;
			bool prevAccept = false;
			bool prevBack = false;
			bool prevMouseL = false;
			bool prevMouseR = false;
			f32 repeatTimer = 0.0f;

			FontSheet normalFont = {};
			FontSheet bigFont = {};
			bool hasNormalFont = false;
			bool hasBigFont = false;

			void (*playSfx)(u32, u32, i32) = nullptr;
			const char* activeDescription = nullptr;

			std::vector<UIQuadCmd> commands;

			std::vector<u8> normalFontRgba;
			u32 normalAtlasW = 0, normalAtlasH = 0;
			bool normalAtlasDirty = false;

			std::vector<u8> bigFontRgba;
			u32 bigAtlasW = 0, bigAtlasH = 0;
			bool bigAtlasDirty = false;
		};

		Context gCtx;

		void TriggerSfx(u32 id, u32 vol)
		{
			if (gCtx.playSfx)
				gCtx.playSfx(id, vol, 0);
		}

		void UpdateInput()
		{
			MODERNINPUT_PollKeyboard();

			i32 mdx = 0, mdy = 0;
			MODERNINPUT_PollMouse(&mdx, &mdy);

			i32 joyX = 0, joyY = 0, joyPov = -1;
			MODERNINPUT_PollController(&joyX, &joyY, &joyPov);

			bool povUp    = (joyPov >= 0 && (joyPov >= 31500 || joyPov <= 4500));
			bool povRight = (joyPov >= 4500  && joyPov <= 13500);
			bool povDown  = (joyPov >= 13500 && joyPov <= 22500);
			bool povLeft  = (joyPov >= 22500 && joyPov <= 31500);

			bool curUp     = (MODERNINPUT_GetKeyState(DIK_UP) != 0)    || (joyY < -16000) || povUp;
			bool curDown   = (MODERNINPUT_GetKeyState(DIK_DOWN) != 0)  || (joyY >  16000) || povDown;
			bool curLeft   = (MODERNINPUT_GetKeyState(DIK_LEFT) != 0)  || (joyX < -16000) || povLeft;
			bool curRight  = (MODERNINPUT_GetKeyState(DIK_RIGHT) != 0) || (joyX >  16000) || povRight;
			bool curAccept = (MODERNINPUT_GetKeyState(DIK_RETURN) != 0) ||
			                 (MODERNINPUT_GetKeyState(DIK_SPACE) != 0)  ||
			                 (MODERNINPUT_GetControllerButtonState(0) != 0);
			bool curBack   = (MODERNINPUT_GetKeyState(DIK_ESCAPE) != 0) ||
			                 (MODERNINPUT_GetControllerButtonState(1) != 0);

			// Basili tutma tekrari (hizli cozunurluk/satir gecisi icin)
			bool anyDirHeld = curUp || curDown || curLeft || curRight;
			bool repeatPulse = false;
			if (anyDirHeld)
			{
				gCtx.repeatTimer += gCtx.dt;
				if (gCtx.repeatTimer >= 0.32f)
				{
					gCtx.repeatTimer = 0.22f;
					repeatPulse = true;
				}
			}
			else
			{
				gCtx.repeatTimer = 0.0f;
			}

			gCtx.input.upPressed     = (curUp && (!gCtx.prevUp || repeatPulse));
			gCtx.input.downPressed   = (curDown && (!gCtx.prevDown || repeatPulse));
			gCtx.input.leftPressed   = (curLeft && (!gCtx.prevLeft || repeatPulse));
			gCtx.input.rightPressed  = (curRight && (!gCtx.prevRight || repeatPulse));
			gCtx.input.acceptPressed = (curAccept && !gCtx.prevAccept);
			gCtx.input.backPressed   = (curBack && !gCtx.prevBack);

			gCtx.prevUp     = curUp;
			gCtx.prevDown   = curDown;
			gCtx.prevLeft   = curLeft;
			gCtx.prevRight  = curRight;
			gCtx.prevAccept = curAccept;
			gCtx.prevBack   = curBack;

			// Fare koordinatini sanal 512x240 uzayina tasi
			gCtx.input.mouseMoved = (mdx != 0 || mdy != 0);
			if (gCtx.input.mouseMoved)
			{
				gCtx.input.mouseVirtualX += (f32)mdx * (kVirtualW / (f32)gCtx.screenW);
				gCtx.input.mouseVirtualY += (f32)mdy * (kVirtualH / (f32)gCtx.screenH);
				if (gCtx.input.mouseVirtualX < 0.0f) gCtx.input.mouseVirtualX = 0.0f;
				if (gCtx.input.mouseVirtualX > kVirtualW) gCtx.input.mouseVirtualX = kVirtualW;
				if (gCtx.input.mouseVirtualY < 0.0f) gCtx.input.mouseVirtualY = 0.0f;
				if (gCtx.input.mouseVirtualY > kVirtualH) gCtx.input.mouseVirtualY = kVirtualH;
			}

			bool curMouseL = (MODERNINPUT_GetMouseButtonState(0) != 0);
			bool curMouseR = (MODERNINPUT_GetMouseButtonState(1) != 0);
			gCtx.input.mouseLeftClicked  = (curMouseL && !gCtx.prevMouseL);
			gCtx.input.mouseRightClicked = (curMouseR && !gCtx.prevMouseR);
			gCtx.prevMouseL = curMouseL;
			gCtx.prevMouseR = curMouseR;
		}
	}

	void Init()
	{
		if (gCtx.initialized)
			return;

		gCtx.commands.reserve(1024);
		gCtx.input.mouseVirtualX = kVirtualW * 0.5f;
		gCtx.input.mouseVirtualY = kVirtualH * 0.5f;
		gCtx.initialized = true;
	}

	void Shutdown()
	{
		gCtx.commands.clear();
		gCtx.initialized = false;
		gCtx.inFrame = false;
		gCtx.hasCommands = false;
	}

	void BeginFrame(u32 realScreenW, u32 realScreenH, f32 deltaTime)
	{
		if (!gCtx.initialized)
			Init();

#ifdef _WIN32
		// Exe'nin gercek aktif cozunurlugunu oku (1920x1080 vb. tam ekran olcekleme icin)
		u32 exeW = *reinterpret_cast<u32*>(0x006B78E4);
		u32 exeH = *reinterpret_cast<u32*>(0x006B78E8);
		if (exeW > 0 && exeH > 0)
		{
			realScreenW = exeW;
			realScreenH = exeH;
		}
#endif

		gCtx.screenW = (realScreenW > 0) ? realScreenW : 640;
		gCtx.screenH = (realScreenH > 0) ? realScreenH : 480;
		gCtx.dt = (deltaTime > 0.0001f && deltaTime < 0.25f) ? deltaTime : 0.016f;

		gCtx.commands.clear();
		gCtx.activeDescription = nullptr;
		gCtx.inFrame = true;
		gCtx.hasCommands = false;

		UpdateInput();
	}

	void EndFrame()
	{
		if (!gCtx.inFrame)
			return;

		if (gCtx.activeDescription)
		{
			DrawStatusFooter(gCtx.activeDescription, 185.0f);
		}

		gCtx.inFrame = false;
		gCtx.hasCommands = !gCtx.commands.empty();
	}

	f32 ToScreenX(f32 vx) { return (vx / kVirtualW) * (f32)gCtx.screenW; }
	f32 ToScreenY(f32 vy) { return (vy / kVirtualH) * (f32)gCtx.screenH; }
	f32 ToScreenW(f32 vw) { return (vw / kVirtualW) * (f32)gCtx.screenW; }
	f32 ToScreenH(f32 vh) { return (vh / kVirtualH) * (f32)gCtx.screenH; }

	const InputState& GetInput()
	{
		return gCtx.input;
	}

	void RegisterFont(bool isBigFont, const FontSheet& sheet)
	{
		if (isBigFont)
		{
			gCtx.bigFont = sheet;
			gCtx.hasBigFont = true;
		}
		else
		{
			gCtx.normalFont = sheet;
			gCtx.hasNormalFont = true;
		}
	}

	void RegisterFontAtlas(bool isBigFont, const u8* rgbaPixels, u32 atlasW, u32 atlasH, const FontSheet& sheet)
	{
		RegisterFont(isBigFont, sheet);
		if (!rgbaPixels || atlasW == 0 || atlasH == 0)
			return;

		size_t byteCount = (size_t)atlasW * (size_t)atlasH * 4;
		if (isBigFont)
		{
			gCtx.bigFontRgba.assign(rgbaPixels, rgbaPixels + byteCount);
			gCtx.bigAtlasW = atlasW;
			gCtx.bigAtlasH = atlasH;
			gCtx.bigAtlasDirty = true;
		}
		else
		{
			gCtx.normalFontRgba.assign(rgbaPixels, rgbaPixels + byteCount);
			gCtx.normalAtlasW = atlasW;
			gCtx.normalAtlasH = atlasH;
			gCtx.normalAtlasDirty = true;
		}
	}

	bool ConsumePendingFontAtlas(bool isBigFont, const u8*& outRgba, u32& outW, u32& outH)
	{
		if (isBigFont)
		{
			if (!gCtx.bigAtlasDirty || gCtx.bigFontRgba.empty())
				return false;
			outRgba = gCtx.bigFontRgba.data();
			outW = gCtx.bigAtlasW;
			outH = gCtx.bigAtlasH;
			gCtx.bigAtlasDirty = false;
			return true;
		}
		else
		{
			if (!gCtx.normalAtlasDirty || gCtx.normalFontRgba.empty())
				return false;
			outRgba = gCtx.normalFontRgba.data();
			outW = gCtx.normalAtlasW;
			outH = gCtx.normalAtlasH;
			gCtx.normalAtlasDirty = false;
			return true;
		}
	}

	void SetSfxCallback(void (*fnPlaySfx)(u32 sfxId, u32 vol, i32 pan))
	{
		gCtx.playSfx = fnPlaySfx;
	}

	void DrawQuad(f32 vx, f32 vy, f32 vw, f32 vh, u32 argb, BlendMode blend)
	{
		DrawGradientQuad(vx, vy, vw, vh, argb, argb, argb, argb, blend);
	}

	void DrawGradientQuad(f32 vx, f32 vy, f32 vw, f32 vh,
		u32 colTL, u32 colTR, u32 colBL, u32 colBR, BlendMode blend)
	{
		UIQuadCmd cmd;
		cmd.x0 = ToScreenX(vx);
		cmd.y0 = ToScreenY(vy);
		cmd.x1 = ToScreenX(vx + vw);
		cmd.y1 = ToScreenY(vy + vh);
		cmd.u0 = 0.0f;
		cmd.v0 = 0.0f;
		cmd.u1 = 1.0f;
		cmd.v1 = 1.0f;
		cmd.colTL = colTL;
		cmd.colTR = colTR;
		cmd.colBL = colBL;
		cmd.colBR = colBR;
		cmd.texType = BuiltinTex::White;
		cmd.customSurfaceKey = nullptr;
		cmd.blend = blend;
		gCtx.commands.push_back(cmd);
	}

	void DrawTexturedQuad(f32 vx, f32 vy, f32 vw, f32 vh,
		f32 u0, f32 v0, f32 u1, f32 v1,
		u32 colTop, u32 colBottom,
		BuiltinTex texType, void* customKey, BlendMode blend)
	{
		UIQuadCmd cmd;
		cmd.x0 = std::round(ToScreenX(vx));
		cmd.y0 = std::round(ToScreenY(vy));
		cmd.x1 = std::round(ToScreenX(vx + vw));
		cmd.y1 = std::round(ToScreenY(vy + vh));
		cmd.u0 = u0;
		cmd.v0 = v0;
		cmd.u1 = u1;
		cmd.v1 = v1;
		cmd.colTL = colTop;
		cmd.colTR = colTop;
		cmd.colBL = colBottom;
		cmd.colBR = colBottom;
		cmd.texType = texType;
		cmd.customSurfaceKey = customKey;
		cmd.blend = blend;
		gCtx.commands.push_back(cmd);
	}

	f32 MeasureText(const char* text, bool isBigFont, f32 scale)
	{
		if (!text)
			return 0.0f;

		f32 effectiveScale = scale * kBaseFontScale;
		const FontSheet* font = isBigFont
			? (gCtx.hasBigFont ? &gCtx.bigFont : nullptr)
			: (gCtx.hasNormalFont ? &gCtx.normalFont : nullptr);

		if (!font)
		{
			f32 charAdv = (isBigFont ? 11.0f : 7.5f) * effectiveScale;
			return (f32)std::strlen(text) * charAdv;
		}

		f32 total = 0.0f;
		for (const char* p = text; *p; ++p)
		{
			u8 ch = (u8)*p;
			const GlyphMetric& g = font->glyphs[ch];
			if (g.valid)
				total += g.advance * effectiveScale;
			else
				total += (isBigFont ? 6.0f : 4.0f) * scale;
		}
		return total;
	}

	void DrawText(f32 vx, f32 vy, const char* text, bool isBigFont,
		u32 colTop, u32 colBottom, Align align, f32 scale)
	{
		if (!text || !*text)
			return;

		f32 effectiveScale = scale * kBaseFontScale;
		f32 totalW = MeasureText(text, isBigFont, scale);
		f32 cursorX = vx;
		if (align == Align::Center)
			cursorX -= totalW * 0.5f;
		else if (align == Align::Right)
			cursorX -= totalW;

		const FontSheet* font = isBigFont
			? (gCtx.hasBigFont ? &gCtx.bigFont : nullptr)
			: (gCtx.hasNormalFont ? &gCtx.normalFont : nullptr);

		if (!font)
			return;

		for (const char* p = text; *p; ++p)
		{
			u8 ch = (u8)*p;
			const GlyphMetric& g = font->glyphs[ch];
			if (g.valid)
			{
				f32 gw = g.width * effectiveScale;
				f32 gh = g.height * effectiveScale;
				f32 gy = vy + (g.offsetY * effectiveScale);

				// Orijinal oyundaki siyah golge derinligi (+1px sag-alt)
				DrawTexturedQuad(cursorX + 1.0f, gy + 1.0f, gw, gh,
					g.u0, g.v0, g.u1, g.v1,
					0xD0000000, 0xD0000000,
					font->texType, font->surfaceKey, BlendMode::Alpha);

				// Gradyanli ana karakter
				DrawTexturedQuad(cursorX, gy, gw, gh,
					g.u0, g.v0, g.u1, g.v1,
					colTop, colBottom,
					font->texType, font->surfaceKey, BlendMode::Alpha);

				cursorX += g.advance * effectiveScale;
			}
			else
			{
				cursorX += (isBigFont ? 6.0f : 4.0f) * scale;
			}
		}
	}

void DrawTitleBar(const char* title, f32& currentX, f32 targetX, f32 vy)
	{
		f32 effectiveTargetX = (targetX < 85.0f) ? 90.0f : targetX;
		currentX += (effectiveTargetX - currentX) * (std::min)(1.0f, gCtx.dt * 14.0f);

		// 1. Dikey cizgi izi birakmayan (bindirmesiz) puruzsuz yatay isik huzmesi
		constexpr i32 kSteps  = 64;
		constexpr f32 kTotalW = 430.0f; // Yazinin sonuna kadar uzanir
		constexpr f32 kSegW   = kTotalW / (f32)kSteps;
		f32 centerY = vy + 7.5f;

		for (i32 i = 0; i < kSteps; i++)
		{
			f32 t = (f32)i / (f32)kSteps;
			// Baslangicta tam parlak, saga dogru yumusak sönümleme
			f32 fade = (1.0f - t);
			fade = fade * fade * (1.25f - 0.25f * t);
			if (fade > 1.0f) fade = 1.0f;
			if (fade < 0.0f) fade = 0.0f;

			// Dikey cizgi olusmamasi icin tam bitisik koordinat (bindirme yok)
			f32 x0 = std::floor((f32)i * kSegW);
			f32 x1 = std::floor((f32)(i + 1) * kSegW);
			f32 w  = x1 - x0;
			if (w <= 0.0f) continue;

			u32 aOuter = (u32)(fade * 115.0f);
			u32 aMid   = (u32)(fade * 175.0f);
			u32 aCore  = (u32)(fade * 230.0f);

			// Dis genis mor-mavi hale
			DrawQuad(x0, centerY - 11.0f, w, 22.0f, (aOuter << 24) | 0x3446B8, BlendMode::Alpha);
			// Orta parlak cizgi bandi
			DrawQuad(x0, centerY - 4.5f,  w, 9.0f,  (aMid   << 24) | 0x5A74E6, BlendMode::Alpha);
			// Tam ortadaki ince beyaz-lavanta cekirdek
			DrawQuad(x0, centerY - 1.5f,  w, 3.0f,  (aCore  << 24) | 0xCFD8FF, BlendMode::Alpha);
		}

		// 2. Basligi BUYUK HARFE cevir
		char upperTitle[128];
		size_t len = std::strlen(title);
		if (len >= sizeof(upperTitle)) len = sizeof(upperTitle) - 1;
		for (size_t i = 0; i < len; i++)
		{
			char c = title[i];
			upperTitle[i] = (c >= 'a' && c <= 'z') ? (char)(c - 'a' + 'A') : c;
		}
		upperTitle[len] = '\0';

		// 3. Orijinaldeki gibi keskin sag-alt siyah golge + beyaz yazi
		constexpr f32 kScale = 1.18f;
		DrawText(currentX + 2.0f, vy + 2.0f, upperTitle, false, 0xFF000000, 0xFF000000, Align::Left, kScale);
		DrawText(currentX - 0.8f, vy - 0.8f, upperTitle, false, 0xFF050712, 0xFF050712, Align::Left, kScale);
		DrawText(currentX,        vy,        upperTitle, false, 0xFFFFFFFF, 0xFFE6ECFF, Align::Left, kScale);
	}

	void DrawMenuPanel(f32 vy, f32 vh)
	{
		// Yari saydam lacivert ana dolgu
		DrawQuad(0.0f, vy, kVirtualW, vh, 0x7A161E64, BlendMode::Alpha);

		// Dis parlak acik mavi ust ve alt cerceve cizgileri
		DrawQuad(0.0f, vy, kVirtualW, 1.2f, 0xE094A4F8, BlendMode::Alpha);
		DrawQuad(0.0f, vy + vh - 1.2f, kVirtualW, 1.2f, 0xE094A4F8, BlendMode::Alpha);

		// Ic kisimdaki ince ikinci serit cizgisi
		DrawQuad(0.0f, vy + 2.6f, kVirtualW, 0.8f, 0x806070D0, BlendMode::Alpha);
		DrawQuad(0.0f, vy + vh - 3.4f, kVirtualW, 0.8f, 0x806070D0, BlendMode::Alpha);
	}

	bool OptionCycle(i32 index, i32& selectedIndex, f32 vy,
		const char* label, const char* valueText, const char* description,
		i32& outDelta)
	{
		outDelta = 0;

		constexpr f32 kLabelX = 125.0f; // Sol sutun baslangici
		constexpr f32 kValueX = 265.0f; // Degerlerin alt alta hizalanacagi X konumu

		// Fare uzerine gelme kontrolu
		if (gCtx.input.mouseMoved &&
			gCtx.input.mouseVirtualY >= (vy - 6.0f) &&
			gCtx.input.mouseVirtualY <= (vy + 11.0f))
		{
			if (selectedIndex != index)
			{
				selectedIndex = index;

			}
		}

		bool isSelected = (selectedIndex == index);
		if (isSelected)
		{
			gCtx.activeDescription = description;

			if (gCtx.input.leftPressed)
			{
				outDelta = -1;
			}
			else if (gCtx.input.rightPressed || gCtx.input.acceptPressed || gCtx.input.mouseLeftClicked)
			{
				outDelta = 1;
			}
		}

		u32 colTop = isSelected ? 0xFFFFFFFF : 0xFF7B87C8;
		u32 colBot = isSelected ? 0xFFAAB6F2 : 0xFF495288;

		char labelBuf[64];
		std::snprintf(labelBuf, sizeof(labelBuf), "%s:", label);

		// 1. Etiket (sola hizali)
		DrawText(kLabelX, vy, labelBuf, false, colTop, colBot, Align::Left, 1.0f);

		// 2. Deger (alt alta sabit X hizasinda sola hizali)
		if (valueText && *valueText)
			DrawText(kValueX, vy, valueText, false, colTop, colBot, Align::Left, 1.0f);

		return (outDelta != 0);
	}

	bool ActionItem(i32 index, i32& selectedIndex, f32 vy,
			const char* label, const char* description)
	{
		if (gCtx.input.mouseMoved &&
			gCtx.input.mouseVirtualY >= (vy - 6.0f) &&
			gCtx.input.mouseVirtualY <= (vy + 11.0f))
		{
			if (selectedIndex != index)
			{
				selectedIndex = index;
				TriggerSfx(0x1D, 0x1800);
			}
		}

		bool isSelected = (selectedIndex == index);
		bool activated = false;

		if (isSelected)
		{
			gCtx.activeDescription = description;
			if (gCtx.input.acceptPressed || gCtx.input.mouseLeftClicked)
			{
				TriggerSfx(0x1D, 0x2000);
				activated = true;
			}
		}

		u32 colTop = isSelected ? 0xFFFFFFFF : 0xFF7B87C8;
		u32 colBot = isSelected ? 0xFFAAB6F2 : 0xFF495288;

		DrawText(256.0f, vy, label, false, colTop, colBot, Align::Center, 1.0f);
		return activated;
	}

	void DrawStatusFooter(const char* description, f32 vy)
	{
		if (!description || !*description)
			return;

		DrawText(256.0f, vy, description, false, 0xFF8A96D8, 0xFF545E96, Align::Center, 0.88f);
	}
	
	void PlayNavSfx()     { TriggerSfx(0x1D, 0x1800); }
	void PlayConfirmSfx() { TriggerSfx(0x1D, 0x2000); }
	void PlayBackSfx()    { TriggerSfx(0x23, 0x2000); }

	bool OptionSlider(i32 index, i32& selectedIndex, f32 vy,
		const char* label, i32& value, i32 minVal, i32 maxVal, i32 step,
		const char* description)
	{
		constexpr f32 kRowX   = 116.0f;
		constexpr f32 kRowW   = 378.0f;
		constexpr f32 kLabelX = 126.0f;
		constexpr f32 kBarX   = 292.0f;
		constexpr f32 kBarW   = 140.0f;
		constexpr f32 kBarH   = 6.0f;

		// Metin merkezi (vy + 7.5f) ile tam ortali satir kutusu
		f32 rowY = vy - 2.0f;
		f32 rowH = 19.0f;

		if (gCtx.input.mouseMoved &&
			gCtx.input.mouseVirtualY >= rowY &&
			gCtx.input.mouseVirtualY <= (rowY + rowH))
		{
			if (selectedIndex != index)
			{
				selectedIndex = index;
				TriggerSfx(0x1D, 0x1800);
			}
		}

		bool isSelected = (selectedIndex == index);
		i32 prevVal = value;

		bool inBarY = (gCtx.input.mouseVirtualY >= rowY && gCtx.input.mouseVirtualY <= (rowY + rowH));
		bool inBarX = (gCtx.input.mouseVirtualX >= (kBarX - 6.0f) && gCtx.input.mouseVirtualX <= (kBarX + kBarW + 6.0f));

		if (isSelected)
		{
			gCtx.activeDescription = description;

			if (gCtx.input.leftPressed)
				value -= step;
			else if (gCtx.input.rightPressed)
				value += step;
			else if (gCtx.input.mouseLeftClicked && inBarX && inBarY)
			{
				f32 ratio = (gCtx.input.mouseVirtualX - kBarX) / kBarW;
				if (ratio < 0.0f) ratio = 0.0f;
				if (ratio > 1.0f) ratio = 1.0f;
				i32 raw = minVal + (i32)std::round(ratio * (f32)(maxVal - minVal));
				value = ((raw + step / 2) / step) * step;
			}

			if (value < minVal) value = minVal;
			if (value > maxVal) value = maxVal;
		}

		// 1. Secili satir icin gorunur vurgu kutusu ve sol kirmizi serit
		if (isSelected)
		{
			DrawQuad(kRowX, rowY, kRowW, rowH, 0x483B58B8, BlendMode::Alpha);
			DrawQuad(kRowX, rowY, kRowW, 1.0f, 0x447C98F0, BlendMode::Alpha);
			DrawQuad(kRowX, rowY + rowH - 1.0f, kRowW, 1.0f, 0x447C98F0, BlendMode::Alpha);
			DrawQuad(kRowX, rowY, 2.5f, rowH, 0xFFE62429, BlendMode::Alpha);
		}

		// 2. Etiket yazisi
		u32 colTop = isSelected ? 0xFFFFFFFF : 0xFF8390CF;
		u32 colBot = isSelected ? 0xFFB8C4F8 : 0xFF4F5A92;
		DrawText(kLabelX, vy, label, false, colTop, colBot, Align::Left, 1.0f);

		// 3. Slider kanali (metnin dikey ortasina hizali: vy + 4.5f)
		f32 barY = vy + 4.5f;
		DrawQuad(kBarX - 1.0f, barY - 1.0f, kBarW + 2.0f, kBarH + 2.0f,
			isSelected ? 0xCC6B82D6 : 0x88354275, BlendMode::Alpha);
		DrawQuad(kBarX, barY, kBarW, kBarH, 0xEE060918, BlendMode::Alpha);

		for (i32 q = 1; q <= 3; q++)
		{
			f32 tickX = kBarX + (kBarW * (f32)q * 0.25f);
			DrawQuad(tickX, barY + 1.0f, 1.0f, kBarH - 2.0f, 0x446E82C8, BlendMode::Alpha);
		}

		// 4. Dolgu cubugu
		f32 t = (maxVal > minVal) ? ((f32)(value - minVal) / (f32)(maxVal - minVal)) : 0.0f;
		f32 fillW = kBarW * t;
		if (fillW > 0.5f)
		{
			u32 fillTop = isSelected ? 0xFFF03232 : 0xFF8A2832;
			u32 fillBot = isSelected ? 0xFFA6161A : 0xFF591820;
			DrawQuad(kBarX, barY, fillW, kBarH * 0.5f, fillTop, BlendMode::Alpha);
			DrawQuad(kBarX, barY + kBarH * 0.5f, fillW, kBarH * 0.5f, fillBot, BlendMode::Alpha);
		}

		// 5. Slider imleci
		f32 thumbW = 6.0f;
		f32 thumbH = kBarH + 6.0f;
		f32 thumbX = kBarX + fillW - (thumbW * 0.5f);
		f32 thumbY = barY - 3.0f;

		DrawQuad(thumbX - 1.0f, thumbY - 1.0f, thumbW + 2.0f, thumbH + 2.0f, 0xEE040610, BlendMode::Alpha);
		DrawQuad(thumbX, thumbY, thumbW, thumbH,
			isSelected ? 0xFFFFFFFF : 0xFF9AA8E0, BlendMode::Alpha);
		if (isSelected)
		{
			DrawQuad(thumbX + 2.0f, thumbY + 2.0f, 2.0f, thumbH - 4.0f, 0xFFE62429, BlendMode::Alpha);
		}

		// 6. Yuzde degeri
		char valBuf[16];
		std::snprintf(valBuf, sizeof(valBuf), "%d%%", value);
		DrawText(kBarX + kBarW + 14.0f, vy, valBuf, false, colTop, colBot, Align::Left, 0.95f);

		return (value != prevVal);
	}

	const std::vector<UIQuadCmd>& GetDrawCommands()
	{
		return gCtx.commands;
	}

	bool HasActiveFrame()
	{
		return gCtx.hasCommands;
	}
}