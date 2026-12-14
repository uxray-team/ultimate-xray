
#include "stdafx.h"
#include "GameFont.h"
#include "string_table.h"
#include "IGame_Persistent.h"
#include "../xrCore/API/xrAPI.h"
#include "../Include/xrRender/RenderFactory.h"
#include "../Include/xrRender/FontRender.h"
#include <freetype/freetype.h>
#include <freetype/ftfntfmt.h>

#define DI2PX(x) float(iFloor((x + 1) * float(Device.TargetWidth) * 0.5f))
#define DI2PY(y) float(iFloor((y + 1) * float(Device.TargetHeight) * 0.5f))

CGameFont::CGameFont(const char* section, u32 flags) : Name(section), LineSpacing(1.f), LetterSpacing(0.f)
{
#ifdef DEBUG
	Msg("* Init font %s", section);
#endif

	uFlags = flags;

	// Read font name
	if (pSettings->line_exist(section, "name"))
		Data.Name = xr_strdup(xr_strlwr((char*)pSettings->r_string(section, "name")));

	if (!Data.Name || !xr_strlen(Data.Name))
		Data.Name = xr_strdup(section);

	// Set font shader and style
	Data.Shader = xr_strdup(pSettings->r_string(section, "shader"));

	// Read font size
	Data.Size = 14;
	if (pSettings->line_exist(section, "size"))
		Data.Size = pSettings->r_u32(section, "size");
	
	if (pSettings->line_exist(section, "opentype"))
		Data.OpenType = pSettings->r_bool(section, "opentype");

	if (pSettings->line_exist(section, "letter_spacing"))
		SetLetterSpacing(pSettings->r_float(section, "letter_spacing"));

	if (pSettings->line_exist(section, "line_spacing"))
		SetLineSpacing(pSettings->r_float(section, "line_spacing"));

	// Init
	pFontRender = RenderFactory->CreateFontRender();
	Prepare(Data.Name, Data.Shader, Data.Size);
}

CGameFont::~CGameFont()
{
	// Shading
	RenderFactory->DestroyFontRender(pFontRender);
	pFontRender = nullptr;

	xr_free(Data.Shader);
	xr_free(Data.Name);
}

void CGameFont::ReInit()
{
	Prepare(Data.Name, Data.Shader, Data.Size);
}

wchar_t TranslateSymbolUsingCP1251(char Symbol);

xr_vector<xr_string> split(const xr_string& s, char delim)
{
	xr_vector<xr_string> elems;
	std::stringstream ss(s);
	xr_string item;
	while (std::getline(ss, item, delim))
	{
		elems.push_back(item);
	}
	return elems;
}

bool GetDisplayMetricsSDL3(float& width_mm, float& height_mm, float& width_px, float& height_px) 
{
	SDL_DisplayID* displays = SDL_GetDisplays(nullptr);
	if (!displays)
	{
		return false;
	}

	SDL_DisplayID display_id = displays[0];
	SDL_free(displays);

	float scale = SDL_GetDisplayContentScale(display_id);
	float dpi = scale * 96.0f;  // scale в DPI

	float dpi_horizontal = scale * 96.0f;
	float dpi_vertical = scale * 96.0f;

	const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(display_id);
	if (mode)
	{
		width_px = static_cast<float>(mode->w);
		height_px = static_cast<float>(mode->h);
	}
	else
	{
		width_px = 1920.0f;
		height_px = 1080.0f;
	}

	width_mm = (width_px / dpi_horizontal) * 25.4f;
	height_mm = (height_px / dpi_vertical) * 25.4f;

	return true;
}

void CGameFont::Prepare(const char* name, const char* shader, u32 size)
{
	string128 textureName;
	xr_sprintf(textureName, "$user$%s", name);

	// есть кучу способов высчитать размер шрифта для скейлинга
	// 1. основываясь на DPI(PPI), однако, как не вычисляй его он всегда считается исходя из разрешения моника(системы) и 23 дюймов(мб с дровами на моник - из реальных дюймов)
	// 2. основываясь на том, как ПЫС делают скейлинг из UI_BASE_HEIGHT/UI_BASE_WIDTH и тд...
	float Hmm = 0.f;
	float Wmm = 0.f;
	float Hpx = 0.f;
	float Wpx = 0.f;

	GetDisplayMetricsSDL3(Wmm, Hmm, Wpx, Hpx);

	auto is_res_depend = !!READ_IF_EXISTS(pSettings, r_bool, Name, "res_depend", true);
	auto is_dpi_depend = !!READ_IF_EXISTS(pSettings, r_bool, Name, "dpi_depend", !is_res_depend);

	auto ppi = int(25.4f * sqrt(Hpx * Hpx + Wpx * Wpx) / sqrt(Hmm * Hmm + Wmm * Wmm));

	auto res_scale = is_res_depend ? float(Device.TargetHeight) / 900.0f : 1.0f;
	auto ppi_scale = is_dpi_depend ? float(ppi) / 92.0f : 1.0f;

	auto fHeight = float(size * res_scale * ppi_scale);
	fCurrentHeight = fHeight;

	if (g_FontManager->FontAtlases.contains(textureName))
	{
		currentAtlas = g_FontManager->FontAtlases[textureName];
		pFontRender->CreateFontAtlas(currentAtlas.bitmapSize.x, currentAtlas.bitmapSize.y, textureName, currentAtlas.bitmap.data());
		pFontRender->Initialize(shader, textureName);
		return;
	}
	xr_string NameWithExt = CStringTable::LangName() + "\\" + name + ".ttf";

	string_path FullPath;
	FS.update_path(FullPath, _game_fonts_, NameWithExt.c_str());

	IReader* FontFile = FS.r_open(FullPath);
	if (FontFile == nullptr)
	{
		Msg("! Can't open font file %s", name);

		string_path DefPath;
		NameWithExt = CStringTable::LangName() + "\\default.ttf";
		FS.update_path(DefPath, _game_fonts_, NameWithExt.c_str());
		FontFile = FS.r_open(DefPath);

		R_ASSERT3(FontFile != nullptr, "Can't find default font: %s", DefPath);
	}

	currentAtlas.handle = msdfgen::loadFontData(g_FontManager->ftHandle, (msdfgen::byte*)FontFile->pointer(), FontFile->length());

	Charset currentCharset;
	msdfgen::GlyphIndex glyphID;

	u32 glyphsCount = 0;
	msdfgen::getGlyphCount(glyphsCount, currentAtlas.handle);

	for (u32 idx = 0; idx < GAMEPAD_GLYPH_START; idx++)
	{
		u32 symbol = idx;
		if (Data.OpenType)
		{
			symbol = TranslateSymbolUsingCP1251((char)idx);
		}

		if (getGlyphIndex(glyphID, currentAtlas.handle, symbol))
		{
			currentCharset.add(symbol);
		}
	}

	// Storage for glyph geometry and their coordinates in the atlas;
	// FontGeometry is a helper class that loads a set of glyphs from a single font.
	// It can also be used to get additional font metrics, kerning information, etc.
	std::vector<GlyphGeometry> glyphGeomList;
	currentAtlas.fontGeom = new FontGeometry(&glyphGeomList);
	currentAtlas.fontGeom->loadCharset(currentAtlas.handle, 1.0, currentCharset);
	// Apply MSDF edge coloring. See edge-coloring.h for other coloring strategies.
	const double maxCornerAngle = 3.0;
	for (GlyphGeometry& glyph : glyphGeomList)
	{
		glyph.edgeColoring(&msdfgen::edgeColoringInkTrap, maxCornerAngle, CPU::GetCLK());
	}

	TightAtlasPacker packer;
	packer.setDimensionsConstraint(DimensionsConstraint::POWER_OF_TWO_RECTANGLE);
	packer.setMinimumScale(24.0);
	packer.setPixelRange(2.0);
	packer.setMiterLimit(2.0);
	packer.pack(glyphGeomList.data(), glyphGeomList.size());
	int width = 0, height = 0;
	packer.getDimensions(width, height);

	ImmediateAtlasGenerator<float, 3, // number of atlas color channels
		msdfGenerator, // function to generate bitmaps for individual glyphs
		BitmapAtlasStorage<byte, 3> // class that stores the atlas bitmap
		// For example, a custom atlas storage class that stores it in VRAM can be used.
	> generator(width, height);
	GeneratorAttributes attributes;
	generator.setAttributes(attributes);
	generator.setThreadCount(4);
	generator.generate(glyphGeomList.data(), glyphGeomList.size());
	msdfgen::BitmapConstSection<byte, 3> bitmap = generator.atlasStorage();

	currentAtlas.bitmap.resize(width * height);
	currentAtlas.bitmapSize.set(width, height);
	for (u32 y = 0; y < height; y++)
	{
		for (u32 x = 0; x < width; x++)
		{
			for (const byte* p = bitmap(0, y), *end = p + 3 * x; p < end; p += 3)
			{
				u8 Alpha = 255;
				u8 Red = p[0];
				u8 Green = p[1];
				u8 Blue = p[2];

				u32 FinalPixel = Blue;
				FinalPixel |= (u32(Green) << 8);
				FinalPixel |= (u32(Red) << 16);
				FinalPixel |= (u32(Alpha) << 24);

				currentAtlas.bitmap[(y * width) + (x + 1)] = FinalPixel;
			}
		}
	}

	for (GlyphGeometry glyph : glyphGeomList)
	{
		u32 cp = glyph.getCodepoint();
		bool isSpace = cp == ' ';
		bool isTab = cp == '\t';

		double l, b, r, t = 0.0;
		if (!isSpace && !isTab)
		{
			glyph.getQuadAtlasBounds(l, b, r, t);
		}
		Frect rectUV{ (float)l, (float)b, (float)r, (float)t };

		Fvector2 bearing{}, size{};
		if (!isSpace && !isTab)
		{
			glyph.getQuadPlaneBounds(l, b, r, t);
			size.x = r - l;
			size.y = t - b;

			bearing.x = l;
			bearing.y = -t;
		}
		double spaceAdvance, tabAdvance = 0.0;
		if (msdfgen::getFontWhitespaceWidth(spaceAdvance, tabAdvance, currentAtlas.handle, msdfgen::FONT_SCALING_EM_NORMALIZED))
		{
			if (isSpace)
			{
				size.x = spaceAdvance;
			}
			else if (isTab)
			{
				size.x = tabAdvance;
			}
		}

		currentAtlas.glyphData[cp] = { glyph, rectUV, size, bearing };
	}
	pFontRender->CreateFontAtlas(currentAtlas.bitmapSize.x, currentAtlas.bitmapSize.y, textureName, currentAtlas.bitmap.data());

	FS.r_close(FontFile);
	pFontRender->Initialize(shader, textureName);
	g_FontManager->FontAtlases[textureName] = currentAtlas;
}

void CGameFont::OutSet(float x, float y)
{
	fCurrentX = x;
	fCurrentY = y;
}

void CGameFont::OutSetI(float x, float y)
{
	OutSet(DI2PX(x), DI2PY(y));
}

void CGameFont::OnRender()
{
	PROF_EVENT("Render Font");
	xrCriticalSectionGuard g(&s_cs);
	if (!strings.empty())
	{
		pFontRender->OnRender(*this);
		strings.clear();
	}
}

void CGameFont::MasterOut(
	bool bCheckDevice, bool bUseCoords, bool bScaleCoords, bool bUseSkip,
	float _x, float _y, float _skip, const char* fmt, va_list p)
{
	if (bCheckDevice && (!Device.b_is_Active))
		return;
	
	String rs;

	rs.x = (bUseCoords ? (bScaleCoords ? (DI2PX(_x)) : _x) : fCurrentX);
	rs.y = (bUseCoords ? (bScaleCoords ? (DI2PY(_y)) : _y) : fCurrentY);
	rs.c = dwCurrentColor;
	rs.gradientColor = dwGradientColor;
	rs.height = fCurrentHeight;
	rs.align = eCurrentAlignment;
	rs.gradient = bGradientEnabled;
	rs.gradientMode = eGradientMode;
	rs.iconSizeCoef = fIconSizeCoef;
	int vs_sz = vsprintf(rs.string, fmt, p);

	if (!IsUTF8(rs.string))
	{
		rs.string_utf8 = Platform::ANSI_TO_UTF8(rs.string);
	}
	
	rs.string[sizeof(rs.string) - 1] = 0;
	if (vs_sz == -1)
	{
		return;
	}

	if (vs_sz)
	{
		xrCriticalSectionGuard g(&s_cs);

		if (fOutlineEnabled && fOutlineOffset > 0.f)
		{
			static constexpr float outline_offsets[8][2] =
			{
				{ -1.f, 0.f }, { 1.f, 0.f }, { 0.f, -1.f }, { 0.f, 1.f },
				{ -1.f, -1.f }, { -1.f, 1.f }, { 1.f, -1.f }, { 1.f, 1.f }
			};

			String outline = rs;
			outline.c = dwOutlineColor;
			outline.gradient = false;

			for (const auto& [dx, dy] : outline_offsets)
			{
				outline.x = rs.x + dx * fOutlineOffset;
				outline.y = rs.y + dy * fOutlineOffset;
				strings.push_back(outline);
			}
		}

		strings.push_back(rs);
	}

	if (bUseSkip)
		OutSkip(_skip);
}

#define MASTER_OUT(CHECK_DEVICE,USE_COORDS,SCALE_COORDS,USE_SKIP,X,Y,SKIP,FMT) \
	{ va_list p; va_start ( p , fmt ); \
	  MasterOut( CHECK_DEVICE , USE_COORDS , SCALE_COORDS , USE_SKIP , X , Y , SKIP , FMT, p ); \
	  va_end( p ); }

void CGameFont::OutI(float _x, float _y, const char* fmt, ...)
{
	MASTER_OUT(false, true, true, false, _x, _y, 0.0f, fmt);
}

void CGameFont::Out(float _x, float _y, const char* fmt, ...)
{
	MASTER_OUT(true, true, false, false, _x, _y, 0.0f, fmt);
}

void CGameFont::OutNext(const char* fmt, ...)
{
	MASTER_OUT(true, false, false, true, 0.0f, 0.0f, LineSpacing, fmt);
}

void CGameFont::OutLeft(float x)
{
	fCurrentX = 0 + x;
}

void CGameFont::OutRight(float x)
{
	float max_str_size_in_px = 0.f;
	
	for (const String& str : strings)
		max_str_size_in_px = std::max(max_str_size_in_px, WidthOf(str.string, str.iconSizeCoef));
	
	fCurrentX = static_cast<float>(Device.TargetWidth) - max_str_size_in_px - x;
}

void CGameFont::OutTop(float y)
{
	fCurrentY = 0 + y;
}

void CGameFont::OutBottom(float y)
{
	fCurrentY = static_cast<float>(Device.TargetHeight) - GetHeight() * static_cast<float>(strings.size()) - y;
}

void CGameFont::OutSkip(float val)
{
	fCurrentY += val * GetHeight();
}

void CGameFont::SetHeight(float S)
{
	if (uFlags & fsDeviceIndependent)
	{
		fCurrentHeight = S;
	}
}

const CGameFont::Glyph* CGameFont::GetGlyphInfo(int ch)
{
	auto symbolInfoIterator = currentAtlas.glyphData.find(ch);
	if (symbolInfoIterator == currentAtlas.glyphData.end())
	{
		return nullptr;
	}

	return &symbolInfoIterator->second;
}

bool CGameFont::GetAtlasTexSize(u32& outW, u32& outH) const
{
	if (pFontRender == nullptr)
	{
		return false;
	}

	return pFontRender->GetAtlasTexSize(outW, outH);
}

float CGameFont::WidthOf(int ch)
{
	if (ch == '\t' || ch == '\n')
		return 0.f;

	const Glyph* glyphInfo = GetGlyphInfo(ch);
	if (!glyphInfo)
	{
		glyphInfo = GetGlyphInfo(TranslateSymbolUsingCP1251(ch));
	}

	if (glyphInfo)
	{
		double l, t, r, b = 0.0;
		glyphInfo->geometry.getQuadPlaneBounds(l, b, r, t);
		return float((glyphInfo->size.x * fCurrentHeight * GetWidthCoef()) + glyphInfo->geometry.getAdvance());
	}

	if (currentAtlas.handle)
	{
		double tabWidth, spaceWidth = 0.0;
		msdfgen::getFontWhitespaceWidth(tabWidth, spaceWidth, currentAtlas.handle, msdfgen::FONT_SCALING_EM_NORMALIZED);
		return float((spaceWidth * fCurrentHeight * GetWidthCoef()) + glyphInfo->geometry.getAdvance());
	}
	return 0.f;
}

template <typename T>
size_t DynamicFontLen(T String)
{
	if constexpr (std::is_same_v<T, const char*>)
	{
		return std::strlen(String);
	}
	else
	{
		return std::wcslen(String);
	}
}

float CGameFont::WidthOf(const char* str, float icon_size_coef)
{
	if (!str || !str[0]) return 0;

	float size = 0;
	int length = 0;
	const float spacing = GetLetterSpacing();

	if (IsUTF8(str)) 
	{
		auto wideStr = Platform::ANSI_TO_TCHAR(str);
		length = DynamicFontLen(wideStr);
		for (int i = 0; i < length; i++)
		{
			float icon_sz = GetGamepadIconSize(wideStr[i], icon_size_coef);
			if (!fis_zero(icon_sz))
			{
				size += icon_sz;
			}
			else
			{
				size += WidthOf(wideStr[i]);
			}
			size += spacing;
		}

		size -= spacing;
	}
	else
	{
		length = xr_strlen(str);
		for (int i = 0; i < length; i++)
		{
			const unsigned char* s = (const unsigned char*)&str[i];

			if (s[0] == 0xEE && (s[1] >= 0x80 && s[1] <= 0x82) &&
				(s[2] >= 0x80 && s[2] <= 0xFF))
			{
				u32 cp = 0xE000 + (s[1] - 0x80 == 0 ? 0 : s[1] - 0x41) + (s[2] - 0x80);
				float icon_sz = GetGamepadIconSize(cp, icon_size_coef);
				if (!fis_zero(icon_sz))
				{
					size += icon_sz;
					i += 2;
				}
			}
			else
			{
				size += WidthOf((u8)str[i]);
				size += spacing;
			}
		}

		size -= spacing;
	}

	return size;
}

Fvector2 CGameFont::sizeOfImage(Frect rect, float coef)
{
	float sc = fCurrentHeight / rect.height() * coef;
	return { rect.width() * sc, rect.height() * sc };
}

wchar_t CP1251ConvertationTable[] =
{
	0x0402, // Ђ
	0x0403, // Ѓ
	0x201A, // ‚
	0x0453, // ѓ
	0x201E, // „
	0x2026, // …
	0x2020, // †
	0x2021, // ‡
	0x20AC, // €
	0x2030, // ‰
	0x0409, // Љ
	0x2039, // ‹
	0x040A, // Њ
	0x040C, // Ќ
	0x040B, // Ћ
	0x040F, // Џ

	0x0452, // ђ
	0x2018, // ‘
	0x2019, // ’
	0x201C, // “
	0x201D, // ”
	0x2022, // •
	0x2013, // –
	0x2014, // —
	0x0,    // empty (0x98)
	0x2122, // ™
	0x0459, // љ
	0x203A, // ›
	0x045A, // њ
	0x045C, // ќ
	0x045B, // ћ
	0x045F, // џ

	0x00A0, //  
	0x040E, // Ў
	0x045E, // ў
	0x0408, // Ј
	0x00A4, // ¤
	0x0490, // Ґ
	0x00A6, // ¦
	0x00A7, // §
	0x0401, // Ё
	0x00A9, // ©
	0x0404, // Є
	0x00AB, // «
	0x00AC, // ¬
	0x00AD, // 
	0x00AE, // ®
	0x0407, // Ї

	0x00B0, // °
	0x00B1, // ±
	0x0406, // І
	0x0456, // і
	0x0491, // ґ
	0x00B5, // µ
	0x00B6, // ¶
	0x00B7, // ·
	0x0451, // ё
	0x2116, // №
	0x0454, // є
	0x00BB, // »
	0x0458, // ј
	0x0405, // Ѕ
	0x0455, // ѕ
	0x0457, // ї
};

wchar_t TranslateSymbolUsingCP1251(char Symbol)
{
	unsigned char RawSymbol = *(unsigned char*)&Symbol;

	if (RawSymbol < 0x80)
	{
		return wchar_t(RawSymbol);
	}

	if (RawSymbol < 0xc0)
	{
		return CP1251ConvertationTable[RawSymbol - 0x80];
	}

	return wchar_t(RawSymbol - 0xc0) + 0x410;
}

float CGameFont::GetGamepadIconSize(int code, float icon_size_coef)
{
	if (g_FontManager->GamepadButtonMappings[code] &&
		code >= GAMEPAD_GLYPH_START && code <= GAMEPAD_GLYPH_END)
	{
		Frect rect;
		shared_str fn;
		g_pGamePersistent->GetTextureParams(g_FontManager->GamepadButtonMappings[code], rect, fn);
		return sizeOfImage(rect, icon_size_coef).x;
	}
	return 0.f;
}