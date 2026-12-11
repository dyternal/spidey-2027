#pragma once

#include "my_types.h"
#include <vector>

namespace SpideyUI
{
	enum class Align : u8
	{
		Left = 0,
		Center = 1,
		Right = 2
	};

	enum class BlendMode : u8
	{
		Alpha = 0,    // Standart yari saydam karisim
		Additive = 1  // Parilti / isik efektleri icin toplamsal karisim
	};

	// Orijinal oyun dokulari veya yerlesik dokular icin kimlik
	enum class BuiltinTex : u8
	{
		White = 0,
		FontMain = 1,
		FontBig = 2,
		CustomSurface = 3
	};

	struct UIQuadCmd
	{
		f32 x0, y0, x1, y1;
		f32 u0, v0, u1, v1;
		u32 colTL, colTR, colBL, colBR; // ARGB formatinda kose renkleri
		BuiltinTex texType;
		void* customSurfaceKey;
		BlendMode blend;
	};

	struct GlyphMetric
	{
		f32 u0, v0, u1, v1;
		f32 width;
		f32 height;
		f32 advance;
		f32 offsetY;
		bool valid;
	};

	struct FontSheet
	{
		BuiltinTex texType;
		void* surfaceKey;
		f32 lineHeight;
		GlyphMetric glyphs[256];
	};

	struct InputState
	{
		bool upPressed;
		bool downPressed;
		bool leftPressed;
		bool rightPressed;
		bool acceptPressed;
		bool backPressed;

		f32 mouseVirtualX;
		f32 mouseVirtualY;
		bool mouseMoved;
		bool mouseLeftClicked;
		bool mouseRightClicked;
	};

	// Yasam dongusu
	void Init();
	void Shutdown();
	void BeginFrame(u32 realScreenW, u32 realScreenH, f32 deltaTime);
	void EndFrame();

	// Koordinat donusumu (Sanal 512x240 <-> Gercek Ekran Cozunurlugu)
	f32 ToScreenX(f32 vx);
	f32 ToScreenY(f32 vy);
	f32 ToScreenW(f32 vw);
	f32 ToScreenH(f32 vh);

	// Girdi durumu
	const InputState& GetInput();

	// Font ve doku kaydi (Adim 2'de orijinal oyun varliklari buraya baglanacak)
	void RegisterFont(bool isBigFont, const FontSheet& sheet);
	void RegisterFontAtlas(bool isBigFont, const u8* rgbaPixels, u32 atlasW, u32 atlasH, const FontSheet& sheet);
	bool ConsumePendingFontAtlas(bool isBigFont, const u8*& outRgba, u32& outW, u32& outH);
	void SetSfxCallback(void (*fnPlaySfx)(u32 sfxId, u32 vol, i32 pan));

	// Alt seviye 2D cizim komutlari
	void DrawQuad(f32 vx, f32 vy, f32 vw, f32 vh, u32 argb, BlendMode blend = BlendMode::Alpha);
	void DrawGradientQuad(f32 vx, f32 vy, f32 vw, f32 vh,
		u32 colTL, u32 colTR, u32 colBL, u32 colBR,
		BlendMode blend = BlendMode::Alpha);
	void DrawTexturedQuad(f32 vx, f32 vy, f32 vw, f32 vh,
		f32 u0, f32 v0, f32 u1, f32 v1,
		u32 colTop, u32 colBottom,
		BuiltinTex texType, void* customKey = nullptr,
		BlendMode blend = BlendMode::Alpha);

	// Metin olcum ve cizim
	f32 MeasureText(const char* text, bool isBigFont, f32 scale = 1.0f);
	void DrawText(f32 vx, f32 vy, const char* text, bool isBigFont,
		u32 colTop, u32 colBottom, Align align = Align::Center, f32 scale = 1.0f);

	// Yuksek seviye Spider-Man menu bilesenleri
	void DrawTitleBar(const char* title, f32& currentX, f32 targetX, f32 vy = 22.0f);
	void DrawMenuPanel(f32 vy = 74.0f, f32 vh = 90.0f);
	bool OptionCycle(i32 index, i32& selectedIndex, f32 vy,
		const char* label, const char* valueText, const char* description,
		i32& outDelta);
	bool ActionItem(i32 index, i32& selectedIndex, f32 vy,
		const char* label, const char* description);
	void DrawStatusFooter(const char* description, f32 vy = 185.0f);
	
	void PlayNavSfx();
	void PlayConfirmSfx();
	void PlayBackSfx();

	bool OptionSlider(i32 index, i32& selectedIndex, f32 vy,
		const char* label, i32& value, i32 minVal, i32 maxVal, i32 step,
		const char* description);

	// VulkanBackend tarafindan okunacak komut listesi
	const std::vector<UIQuadCmd>& GetDrawCommands();
	bool HasActiveFrame();
}