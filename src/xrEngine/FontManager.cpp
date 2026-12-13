#include "stdafx.h"
#include "FontManager.h"
#include "../xrCore/FormatParsers/XML/xrXMLParser.h"
#include "Render.h"

ENGINE_API CFontManager* g_FontManager = nullptr;

bool enumFont(void* data, int idx, const char** item)
{
	xr_vector<shared_str>* fontsVec = (xr_vector<shared_str>*)data;
	*item = (*fontsVec)[idx].c_str();
	return true;
}

CFontManager::CFontManager()
{
	PROF_EVENT("CFontManager::CFontManager");
	g_FontManager = this;
	ftHandle = msdfgen::initializeFreetype();

	CXml xml;
	if (xml.Load(CONFIG_PATH, UI_PATH, "ascii_mappings\\controller_mapping.xml"))
	{
		for (int i = 0; i < xml.GetNodesNum("", 0, "mapping"); i++)
		{
			u16 id = xml.ReadAttribInt("mapping", i, "ascii");
			GamepadButtonMappings[id] = xml.ReadAttrib("mapping", i, "texture_id");
		}
	}
	Device.seqDeviceReset.Add(this, REG_PRIORITY_HIGH);
	pFontDI = nullptr;
	pFontMedium = nullptr;
	pFontSystem = nullptr;
	pFontSystem16 = nullptr;
	pFontStat = nullptr;

	CImGuiManager::Instance().Subscribe("FontDebug", CImGuiManager::ERenderPriority::eMedium, [this]()
		{
			if (!Engine.External.EditorStates[static_cast<std::uint8_t>(EditorUI::Font)])
			{
				return;
			}

			if (!ImGui::Begin("FontDebug", &Engine.External.EditorStates[static_cast<std::uint8_t>(EditorUI::Shaders)], ImGuiWindowFlags_None)) {
				ImGui::End();
				return;
			}

			static int currIdx = -1;
			xr_vector<shared_str> fontsVec;
			for (const auto& el : Fonts)
			{
				fontsVec.push_back(el.first);
			}
			if (ImGui::Combo("Current Font", &currIdx, enumFont, &fontsVec, fontsVec.size()))
			{
			}
			if (currIdx != -1)
			{
				CGameFont* font = GetFont(fontsVec[currIdx]);
				if (ImGui::CollapsingHeader("Font Atlas"))
				{
					const char* fontName = xr_strlwr((char*)READ_IF_EXISTS(pSettings, r_string, font->GetName(), "name", font->GetName()));
					u32 fontSize = READ_IF_EXISTS(pSettings, r_u32, font->GetName(), "size", 14);

					string128 surface{};
					xr_sprintf(surface, "$user$%s-%u", fontName, fontSize);

					const auto surfaceParams = ::Render->getSurface(surface);
					ImGui::Image(surfaceParams.Surface, { surfaceParams.w, surfaceParams.h });
					ImGui::SetItemTooltip("Atlas info:\nName: %s\nWidth: %0.f\nHeight: %0.f", surface, surfaceParams.w, surfaceParams.h);
				}
			}
			ImGui::End();
		});
}

CFontManager::~CFontManager()
{
	Device.seqDeviceReset.Remove(this);

	CImGuiManager::Instance().Unsubscribe("FontDebug");

	for (auto& fontPair : Fonts) 
	{
		xr_delete(fontPair.second);
	}
	Fonts.clear();
	for (auto& glyphPair : FontGlyphs)
	{
		destroyFont(glyphPair.second.OurFont);
	}
	Fonts.clear();
	GamepadButtonMappings.clear();
	deinitializeFreetype(ftHandle);
}

void CFontManager::InitializeFonts()
{
	PROF_EVENT("InitializeFonts");
	pFontDI = GetFont(FontConsoleName); //hud_font_di
	pFontMedium = GetFont(FontMediumName);
	pFontSystem = GetFont(FontSystemName);
	pFontSystem16 = GetFont(FontSystem16Name);
	pFontStat = GetFont(FontStatName);

}

void CFontManager::Render()
{
	for (const auto& [FontName, Font] : Fonts)
		Font->OnRender();
}

CGameFont* CFontManager::GetFont(const shared_str& name, u32 flags /*= 0*/)
{
	auto FontIter = Fonts.find(name);
	if (FontIter == Fonts.end())
	{
		CGameFont* NewFont = new CGameFont(name.c_str(), flags);
		Fonts[name] = NewFont;
		return NewFont;
	}

	return FontIter->second;
}

CGameFont* CFontManager::CloneFont(const shared_str& name)
{
	auto it = Fonts.find(name);
	if (it != Fonts.end())
	{
		CGameFont* font = new CGameFont(name.c_str(), 0);
		shared_str newName;
		newName.printf("%s_cloned", name.c_str());
		Fonts[newName] = font;
		return font;
	}

	FATAL("Failed to clone font which wasn't initialized");
	return nullptr;
}

void CFontManager::OnDeviceReset()
{
	// Removed old fonts
	for (auto& [Name, Font] : Fonts)
		Font->ReInit();

	InitializeFonts();
}