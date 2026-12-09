#include "SpideyUIFontAdapter.h"
#include "SpideyUI.h"
#include "FontTools.h"
#include "dcfileio.h"
#include "mem.h"
#include <vector>
#include <cstdio>
#include <cstring>
#include <cctype>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"

#define EXE_FONT_TAB (reinterpret_cast<Font**>(0x005FAD5C))

namespace SpideyUI
{
	namespace
	{
		bool gNormalLoaded = false;
		bool gBigLoaded = false;

		bool ReadFileToBuffer(const char* path, std::vector<u8>& outBuf)
		{
			if (!path || !*path)
				return false;

			FILE* f = nullptr;
			if (fopen_s(&f, path, "rb") != 0 || !f)
				return false;

			fseek(f, 0, SEEK_END);
			long sz = ftell(f);
			fseek(f, 0, SEEK_SET);

			if (sz <= 0 || sz > 32 * 1024 * 1024)
			{
				fclose(f);
				return false;
			}

			outBuf.resize((size_t)sz);
			size_t readBytes = fread(outBuf.data(), 1, (size_t)sz, f);
			fclose(f);
			return readBytes == (size_t)sz;
		}

		bool BuildAtlasFromTtfFile(const char* ttfPath, bool isBigFont)
		{
			std::vector<u8> ttfData;
			if (!ReadFileToBuffer(ttfPath, ttfData))
				return false;

			stbtt_fontinfo info;
			if (!stbtt_InitFont(&info, ttfData.data(), stbtt_GetFontOffsetForIndex(ttfData.data(), 0)))
				return false;

			// 1024x1024 atlas icinde 64px yukseklikte HD glif uretimi
			const u32 atlasW = 1024;
			const u32 atlasH = 1024;
			const u32 pad = 4;
			const f32 bakePx = isBigFont ? 72.0f : 56.0f;

			// SpideyUI icindeki 0.5f baz olcegine gore sanal 512x240 hedef yuksekligi
			const f32 targetVirtualLineH = isBigFont ? 32.0f : 20.0f;
			const f32 metricScale = targetVirtualLineH / bakePx;

			f32 bakeScale = stbtt_ScaleForPixelHeight(&info, bakePx);
			int ascent = 0, descent = 0, lineGap = 0;
			stbtt_GetFontVMetrics(&info, &ascent, &descent, &lineGap);
			f32 scaledAscent = (f32)ascent * bakeScale;

			std::vector<u8> rgba((size_t)atlasW * (size_t)atlasH * 4, 0);
			std::vector<u8> glyphBitmap;

			FontSheet sheet = {};
			sheet.texType = isBigFont ? BuiltinTex::FontBig : BuiltinTex::FontMain;
			sheet.surfaceKey = nullptr;
			sheet.lineHeight = targetVirtualLineH;

			u32 curX = pad;
			u32 curY = pad;
			u32 rowMaxH = 0;

			for (int ch = 32; ch <= 126; ch++)
			{
				int advW = 0, lsb = 0;
				stbtt_GetCodepointHMetrics(&info, ch, &advW, &lsb);

				int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
				stbtt_GetCodepointBitmapBox(&info, ch, bakeScale, bakeScale, &x0, &y0, &x1, &y1);

				int gw = x1 - x0;
				int gh = y1 - y0;

				GlyphMetric& gm = sheet.glyphs[(u8)ch];
				gm.advance = ((f32)advW * bakeScale) * metricScale;

				if (gw <= 0 || gh <= 0)
				{
					gm.width = 0.0f;
					gm.height = 0.0f;
					gm.offsetY = 0.0f;
					gm.valid = true;
					continue;
				}

				if (curX + (u32)gw + pad > atlasW)
				{
					curX = pad;
					curY += rowMaxH + pad;
					rowMaxH = 0;
				}

				if (curY + (u32)gh + pad > atlasH)
					break;

				glyphBitmap.resize((size_t)gw * (size_t)gh);
				stbtt_MakeCodepointBitmap(&info, glyphBitmap.data(), gw, gh, gw, bakeScale, bakeScale, ch);

				for (int y = 0; y < gh; y++)
				{
					for (int x = 0; x < gw; x++)
					{
						u8 alpha = glyphBitmap[(size_t)y * (size_t)gw + (size_t)x];
						if (alpha > 0)
						{
							u32 dstOff = ((curY + (u32)y) * atlasW + (curX + (u32)x)) * 4;
							rgba[dstOff + 0] = 255;
							rgba[dstOff + 1] = 255;
							rgba[dstOff + 2] = 255;
							rgba[dstOff + 3] = alpha;
						}
					}
				}

				gm.u0 = (f32)curX / (f32)atlasW;
				gm.v0 = (f32)curY / (f32)atlasH;
				gm.u1 = (f32)(curX + (u32)gw) / (f32)atlasW;
				gm.v1 = (f32)(curY + (u32)gh) / (f32)atlasH;
				gm.width = (f32)gw * metricScale;
				gm.height = (f32)gh * metricScale;
				gm.offsetY = (scaledAscent + (f32)y0) * metricScale;
				gm.valid = true;

				curX += (u32)gw + pad;
				if ((u32)gh > rowMaxH)
					rowMaxH = (u32)gh;
			}

			RegisterFontAtlas(isBigFont, rgba.data(), atlasW, atlasH, sheet);
			return true;
		}

		bool TryLoadTrueTypeFont(bool isBigFont)
		{
#ifdef _WIN32
			char exeDir[MAX_PATH] = {};
			GetModuleFileNameA(NULL, exeDir, MAX_PATH);
			char* slash = strrchr(exeDir, '\\');
			if (slash)
				*(slash + 1) = '\0';

			char appData[MAX_PATH] = {};
			GetEnvironmentVariableA("APPDATA", appData, MAX_PATH);

			char customExe[MAX_PATH] = {};
			char customApp[MAX_PATH] = {};
			const char* fileName = isBigFont ? "spidey_big.ttf" : "spidey_normal.ttf";

			sprintf_s(customExe, "%sfonts\\%s", exeDir, fileName);
			if (BuildAtlasFromTtfFile(customExe, isBigFont))
				return true;

			if (appData[0])
			{
				sprintf_s(customApp, "%s\\Spider-Man\\fonts\\%s", appData, fileName);
				if (BuildAtlasFromTtfFile(customApp, isBigFont))
					return true;
			}

			// Ozel .ttf yoksa Spider-Man arayuzune uygun kalin-italik Windows sistem fontlari
			const char* fallbackFonts[] = {
				"C:\\Windows\\Fonts\\arialbi.ttf",
				"C:\\Windows\\Fonts\\calibriz.ttf",
				"C:\\Windows\\Fonts\\verdanaz.ttf",
				"C:\\Windows\\Fonts\\bahnschrift.ttf",
				"C:\\Windows\\Fonts\\arialbd.ttf"
			};

			for (const char* sysFont : fallbackFonts)
			{
				if (BuildAtlasFromTtfFile(sysFont, isBigFont))
					return true;
			}
#endif
			return false;
		}

		Font* FindExistingFont(const char* fontName)
		{
			for (i32 i = 0; i < NUM_FONTS_TAB; i++)
			{
				if (FontManager::FontTab[i] &&
					_stricmp(FontManager::FontTab[i]->field_38, fontName) == 0)
				{
					return FontManager::FontTab[i];
				}
			}

			Font** exeTab = EXE_FONT_TAB;
			if (exeTab)
			{
				for (i32 i = 0; i < NUM_FONTS_TAB; i++)
				{
					if (exeTab[i] &&
						_stricmp(exeTab[i]->field_38, fontName) == 0)
					{
						return exeTab[i];
					}
				}
			}
			return nullptr;
		}

		bool BuildAtlasFromRawFnt(
			const u8* fntData,
			i32 dataSize,
			const u8* charMapOverride,
			i32 extraSpacing,
			bool isBigFont)
		{
			if (!fntData || dataSize <= 40)
				return false;

			i32 numChars = *reinterpret_cast<const i32*>(fntData);
			if (numChars <= 0 || numChars > 512)
				return false;

			i32 headerBytes = 4 + (16 * numChars) + 32;
			if (dataSize <= headerBytes)
				return false;

			const SDataGlyph* glyphs = reinterpret_cast<const SDataGlyph*>(fntData + 4);
			const u16* clut = reinterpret_cast<const u16*>(fntData + 4 + (16 * numChars));

			u8 clutAlpha[16] = {};
			for (i32 c = 0; c < 16; c++)
			{
				u16 col = clut[c];
				if (c == 0 || (col & 0x7FFF) == 0)
				{
					clutAlpha[c] = 0;
				}
				else
				{
					u8 r = (u8)(((col) & 0x1F) * 255 / 31);
					u8 g = (u8)(((col >> 5) & 0x1F) * 255 / 31);
					u8 b = (u8)(((col >> 10) & 0x1F) * 255 / 31);
					u8 lum = (std::max)(r, (std::max)(g, b));
					clutAlpha[c] = (lum < 32) ? 32 : lum;
				}
			}

			const u32 atlasW = 512;
			const u32 pad = 2;
			u32 curX = pad;
			u32 curY = pad;
			u32 rowMaxH = 0;
			i32 maxLineH = 0;
			i32 maxBaseline = 0;

			struct PackedRect { u32 x, y, w, h; };
			std::vector<PackedRect> rects(numChars);

			for (i32 j = 0; j < numChars; j++)
			{
				u32 gw = (glyphs[j].mWidth > 0) ? (u32)glyphs[j].mWidth : 1;
				u32 gh = (glyphs[j].mHeight > 0) ? (u32)glyphs[j].mHeight : 1;

				if (curX + gw + pad > atlasW)
				{
					curX = pad;
					curY += rowMaxH + pad;
					rowMaxH = 0;
				}

				rects[j] = { curX, curY, gw, gh };
				curX += gw + pad;
				if (gh > rowMaxH) rowMaxH = gh;
				if (glyphs[j].mHeight > maxLineH) maxLineH = glyphs[j].mHeight;
				if (glyphs[j].mBaseline > maxBaseline) maxBaseline = glyphs[j].mBaseline;
			}

			u32 rawH = curY + rowMaxH + pad;
			u32 atlasH = 64;
			while (atlasH < rawH)
				atlasH <<= 1;

			std::vector<u8> rgba((size_t)atlasW * (size_t)atlasH * 4, 0);

			const u8* pData = fntData + headerBytes;
			const u8* pEnd = fntData + dataSize;

			for (i32 j = 0; j < numChars; j++)
			{
				i32 sliceW = glyphs[j].mSliceWidth;
				i32 gh = glyphs[j].mHeight;
				i32 gw = glyphs[j].mWidth;

				i32 strideBytes = sliceW * 2;
				i32 sizeUnits = sliceW * gh;
				i32 padBytes = (sizeUnits & 1) ? 2 : 0;
				i32 totalGlyphBytes = sizeUnits * 2 + padBytes;

				if (pData + totalGlyphBytes > pEnd)
					break;

				const PackedRect& rc = rects[j];
				for (i32 y = 0; y < gh; y++)
				{
					const u8* rowSrc = pData + (y * strideBytes);
					for (i32 x = 0; x < gw && x < (sliceW * 4); x++)
					{
						u8 packed = rowSrc[x >> 1];
						u8 nibble = (x & 1) ? ((packed >> 4) & 0x0F) : (packed & 0x0F);
						u8 alpha = clutAlpha[nibble];
						if (alpha > 0)
						{
							u32 dstOff = ((rc.y + (u32)y) * atlasW + (rc.x + (u32)x)) * 4;
							rgba[dstOff + 0] = 255;
							rgba[dstOff + 1] = 255;
							rgba[dstOff + 2] = 255;
							rgba[dstOff + 3] = alpha;
						}
					}
				}

				pData += totalGlyphBytes;
			}

			FontSheet sheet = {};
			sheet.texType = isBigFont ? BuiltinTex::FontBig : BuiltinTex::FontMain;
			sheet.surfaceKey = nullptr;
			sheet.lineHeight = (f32)(maxLineH > 0 ? maxLineH : (isBigFont ? 18 : 12));

			auto bindAsciiToGlyph = [&](u8 ascii, i32 gIdx) {
				if (gIdx < 0 || gIdx >= numChars)
					return;
				const PackedRect& rc = rects[gIdx];
				GlyphMetric& gm = sheet.glyphs[ascii];
				gm.u0 = (f32)rc.x / (f32)atlasW;
				gm.v0 = (f32)rc.y / (f32)atlasH;
				gm.u1 = (f32)(rc.x + rc.w) / (f32)atlasW;
				gm.v1 = (f32)(rc.y + rc.h) / (f32)atlasH;
				constexpr f32 kBaseFontScale = 0.5f;
				gm.width   = (f32)glyphs[gIdx].mWidth * kBaseFontScale;
				gm.height  = (f32)glyphs[gIdx].mHeight * kBaseFontScale;
				gm.advance = (f32)(glyphs[gIdx].mWidth + extraSpacing) * kBaseFontScale;
				gm.offsetY = (f32)(maxBaseline - glyphs[gIdx].mBaseline) * kBaseFontScale;
				gm.valid = true;
			};

			if (charMapOverride)
			{
				for (i32 c = 0; c < 256; c++)
				{
					u8 idx = charMapOverride[c];
					if (idx != 0xFF && idx < numChars)
						bindAsciiToGlyph((u8)c, idx);
				}
			}
			else
			{
				for (i32 d = 0; d < 10 && d < numChars; d++)
					bindAsciiToGlyph((u8)('0' + d), d);
				for (i32 a = 0; a < 26 && (10 + a) < numChars; a++)
				{
					bindAsciiToGlyph((u8)('A' + a), 10 + a);
					bindAsciiToGlyph((u8)('a' + a), 10 + a);
				}
			}

			if (!sheet.glyphs[' '].valid)
				sheet.glyphs[' '].valid = false;

			RegisterFontAtlas(isBigFont, rgba.data(), atlasW, atlasH, sheet);
			return true;
		}

		bool LoadSingleGameFont(const char* fontName, bool isBigFont)
		{
			if (TryLoadTrueTypeFont(isBigFont))
				return true;

			Font* existing = FindExistingFont(fontName);
			if (existing && existing->field_160)
			{
				if (BuildAtlasFromRawFnt(existing->field_160, 262144, existing->field_5F, existing->field_C, isBigFont))
					return true;
			}

			i32 fileSize = FileIO_Open(fontName);
			if (fileSize <= 40)
				return false;

			u8* rawBuf = static_cast<u8*>(DCMem_New(fileSize, 0, 1, 0, 1));
			if (!rawBuf)
				return false;

			FileIO_Load(rawBuf);
			FileIO_Sync();

			const u8* mapPtr = existing ? existing->field_5F : nullptr;
			i32 spacing = existing ? existing->field_C : 2;
			bool ok = BuildAtlasFromRawFnt(rawBuf, fileSize, mapPtr, spacing, isBigFont);

			Mem_Delete(rawBuf);
			return ok;
		}
	}

	bool EnsureGameFontsLoaded()
	{
		if (!gNormalLoaded)
			gNormalLoaded = LoadSingleGameFont("sp_fnt00.fnt", false);

		if (!gBigLoaded)
			gBigLoaded = LoadSingleGameFont("font_big.fnt", true);

		return gNormalLoaded && gBigLoaded;
	}

	void ResetGameFontsState()
	{
		gNormalLoaded = false;
		gBigLoaded = false;
	}
}