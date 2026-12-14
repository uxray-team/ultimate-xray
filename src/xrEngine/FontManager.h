#pragma once
#include "GameFont.h"

class ENGINE_API CFontManager final :
	public pureDeviceReset
{
public:
	// Hud font
	CGameFont* pFontDI;
	CGameFont* pFontMedium;
	CGameFont* pFontSystem;
	CGameFont* pFontSystem16;
	CGameFont* pFontStat;

	xr_map<shared_str, CGameFont*> Fonts;
	xr_map<shared_str, CGameFont::FontAtlas> FontAtlases;
	xr_map<u16, shared_str> GamepadButtonMappings;

	msdfgen::FreetypeHandle* ftHandle = nullptr;

	CFontManager();
	virtual ~CFontManager();

	void InitializeFonts();

	void Render();
	virtual void OnDeviceReset();

	CGameFont* GetFont(const shared_str& name, u32 flags = 0);
	CGameFont* CloneFont(const shared_str& name);
protected:

	shared_str FontConsoleName = "di";
	shared_str FontMediumName = "medium";
	shared_str FontSystem16Name = "letterica16";
	shared_str FontSystemName = "letterica18";
	shared_str FontStatName = "small";
};

extern ENGINE_API CFontManager* g_FontManager;