////////////////////////////////////////////////////////////////////////////
//	Module 		: UIActorMenu_script.cpp
//	Created 	: 18.04.2008
//	Author		: Evgeniy Sokolov
//	Description : UI ActorMenu script implementation
////////////////////////////////////////////////////////////////////////////

#include "StdAfx.h"
#include "pch_script.h"
#include "UIActorMenu.h"
#include "UIGameCustom.h"
#include "UIInventoryWnd.h"
#include "../../xrUI/Widgets/UIWindow.h"
#include "UICellItemFactory.h"
#include "UIDragDropListEx.h"
#include "UIDragDropReferenceList.h"
#include "UICellCustomItems.h"
#include "UICarBodyWnd.h"
#include "../Actor.h"
#include "../inventory_item.h"
#include "UICellItem.h"
#include "../ai_space.h"
#include "../../xrScripts/script_engine.h"
#include "eatable_item.h"
#include "UIUpgradeWnd.h"
#include "UIPdaWnd.h"
#include "../../xrUI/Widgets/UITabControl.h"
#include "UIInventoryUpgradeWnd.h"
#include "../../xrUI/Widgets/UI3tButton.h"
#include "UIMainIngameWnd.h"
#include "UIZoneMap.h"
#include "UICompassBar.h"
#include "UIMotionIcon.h"
#include "UIHudStatesWnd.h"
#include "UITradeWnd.h"
#include "../InventoryBox.h"
#include "UIActorMenuBase.h"

using namespace luabind;

CUIActorMenu* GetActorMenu()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->ActorMenu();
}

CUIInventoryWnd* GetInventoryWindow()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->InventoryWnd();
}

CUICarBodyWnd* GetCarBodyWindow()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->CarBodyWnd();
}

CUITradeWnd* GetTradeWindow()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->TradeWnd();
}

CUIUpgradeWnd* GetLegacyUpgradeWindow()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->UpgradeWnd();
}

CUIPdaWnd* GetPDAMenu()
{
	if (!CurrentGameUI())
	{
		return nullptr;
	}
	return CurrentGameUI()->PdaMenu();
}

CUIMainIngameWnd* GetMainGameMenu()
{
	if (CUIGameCustom* ui = CurrentGameUI())
	{
		return ui->UIMainIngameWnd;
	}
	return nullptr;
}

u8 GrabMenuMode()
{
	if (!CurrentGameUI() || !CurrentGameUI()->GetActiveInventoryWindow())
	{
		return 0;
	}

	return (u8)(CurrentGameUI()->GetActiveInventoryWindow()->GetMenuMode());
}

void ActorMenuSetPartner_script(CUIActorMenu* menu, CScriptGameObject* GO)
{
	CInventoryOwner* io = GO->object().cast_inventory_owner();
	if (io)
	{
		menu->SetPartner(io);
	}
}

void ActorMenuSetInvbox_script(CUIActorMenu* menu, CScriptGameObject* GO)
{
	CInventoryBox* inv_box = GO->object().cast_inventory_box();
	if (inv_box)
	{
		menu->SetInvBox(inv_box);
	}
}

void ActorMenuSetActor_script(CUIActorMenu* menu, CScriptGameObject* GO)
{
	R_ASSERT2(menu, "Actor menu must be initialized before calling SetActor()");
	menu->SetActor(Actor()->cast_inventory_owner());
}

CScriptGameObject* ActorMenuGetPartner_script(CUIActorMenu* menu)
{
	CInventoryOwner* io = menu->GetPartner();
	if (io != nullptr)
	{
		CGameObject* GO = io->cast_game_object();
		return GO->lua_game_object();
	}

	return 0;
}

CScriptGameObject* ActorMenuGetInvbox_script(CUIActorMenu* menu)
{
	CInventoryBox* inv_box = menu->GetInvBox();
	if (inv_box)
	{
		CGameObject* GO = inv_box->cast_game_object();
		return GO->lua_game_object();
	}
	return (0);
}

CScriptGameObject* CUIActorMenuBase::GetCurrentItemAsGameObject()
{
	CGameObject* GO = CurrentIItem() != nullptr ? CurrentIItem()->cast_game_object() : nullptr;
	if (GO != nullptr)
	{
		return GO->lua_game_object();
	}

	return 0;
}

void CUIActorMenuBase::HighlightForEachInSlot(const luabind::functor<bool>& functor, u8 type, u16 slot_id)
{
	if (!functor)
		return;

	CUIDragDropListEx* slot_list = GetActorList();
	switch (type)
	{
	case EDDListType::iActorBag:
		slot_list = GetActorList();
		break;
	case EDDListType::iActorBelt:
		slot_list = GetBeltList();
		break;
	case EDDListType::iActorSlot:
		slot_list = GetSlotList(slot_id);
		break;
	case EDDListType::iActorTrade:
		slot_list = GetTradeActorBagList();
		break;
	case EDDListType::iDeadBodyBag:
		slot_list = GetPartnerList();
		break;
	case EDDListType::iPartnerTrade:
		slot_list = GetTradePartnerList();
		break;
	case EDDListType::iPartnerTradeBag:
		slot_list = GetTradePartnerBagList();
		break;
	case EDDListType::iQuickSlot:
		slot_list = m_pQuickSlot;
		break;
	case EDDListType::iTrashSlot:
		slot_list = m_pTrashList;
		break;
	}

	if (!slot_list)
		return;

	u32 const cnt = slot_list->ItemsCount();
	for (u32 i = 0; i < cnt; ++i)
	{
		CUICellItem* ci = slot_list->GetItemIdx(i);
		PIItem item = (PIItem)ci->m_pData;
		if (!item)
			continue;

		if (functor(item->object().cast_game_object()->lua_game_object()) == false)
			continue;

		ci->m_select_armament = true;
	}

	m_highlight_clear = false;
}

void CUIActorMenu::TryDisassembleItem(CUIWindow* w, void* d)
{
	PIItem item = get_upgrade_item();
	if (!item)
		return;

	const char* partner = m_pPartnerInvOwner ? m_pPartnerInvOwner->CharacterInfo().Profile().c_str() : Actor()->CharacterInfo().Profile().c_str();

	luabind::functor<bool> funct;
	if (m_isCanDisassembleItem)
	{
		R_ASSERT2(
			ai().script_engine().functor(m_onCanDisassembleItem, funct),
			make_string<const char*>("Failed to get functor OnCanDisassembleItem, item = %s", item->m_section_id.c_str())
		);
	}
	else
	{
		Msg("! Trying to disassemble item [%s], but functor OnCanDisassembleItem isn't set!", item->m_section_id.c_str());
		return;
	}

	bool can_disassemble = funct(item->m_section_id.c_str(), item->GetCondition(), partner);

	luabind::functor<const char*> funct2;

	if (m_isQuestionDisassembleItem)
	{
		R_ASSERT2(
			ai().script_engine().functor(m_onQuestionDisassembleItem, funct2),
			make_string<const char*>("Failed to get functor OnQuestionDisassembleItem, item = %s", item->m_section_id.c_str())
		);
	}
	else
	{
		Msg("! Trying to disassemble item [%s], but functor OnQuestionDisassembleItem isn't set!", item->m_section_id.c_str());
		return;
	}

	const char* question = funct2(item->m_section_id.c_str(), item->GetCondition(), can_disassemble, partner);

	if (can_disassemble)
	{
		m_repair_mode = 2;
		CallMessageBoxYesNo(question);
	}
	else
		CallMessageBoxOK(question);
}

void CUIActorMenu::PerformDisassemble()
{
	PIItem item = CurrentIItem();
	if (!item)
		return;

	const char* partner = m_pPartnerInvOwner ? m_pPartnerInvOwner->CharacterInfo().Profile().c_str() : Actor()->CharacterInfo().Profile().c_str();
	luabind::functor<void> funct;

	if (m_isEffectDisassemble)
	{
		R_ASSERT2(
			ai().script_engine().functor(m_onEffectDisassemble, funct),
			make_string<const char*>("Failed to get functor <onEffectDisassemble>, item = %s", item->m_section_id.c_str())
		);
	}
	else
	{
		Msg("! Trying to disassemble item [%s], but functor OnEffectDisassemble isn't set!", item->m_section_id.c_str());
		return;
	}
	funct(item->m_section_id.c_str(), item->GetCondition(), partner);

	m_pUpgradeWnd->set_info_cur_upgrade(nullptr);

	if (m_pUpgradeWnd->m_item != nullptr)
	{
		m_pUpgradeWnd->m_item->DetachAll();
		m_pUpgradeWnd->m_item->Show(false);
	}

	m_pUpgradeWnd->m_scheme_wnd->DetachAll();
	m_pUpgradeWnd->m_scheme_wnd->Show(false);

	m_pUpgradeWnd->m_btn_repair->Enable(false);
	m_pUpgradeWnd->m_btn_disassemble->Enable(false);

	m_pUpgradeWnd->m_inv_item = nullptr;

	SetCurrentItem(nullptr);
	item->object().DestroyObject();
}

void CUIActorMenu::CurModeToScript()
{
	int mode = (int)m_currMenuMode;
	luabind::functor<void>	funct;
	if (ai().script_engine().functor("actor_menu.actor_menu_mode", funct))
	{
		funct(mode);
	}
}

void CUIActorMenuBase::HighlightSectionInSlot(const char* section, u8 type, u16 slot_id)
{
	CUIDragDropListEx* slot_list = GetActorList();
	switch (type)
	{
	case EDDListType::iActorBag:
		slot_list = GetActorList();
		break;
	case EDDListType::iActorBelt:
		slot_list = GetBeltList();
		break;
	case EDDListType::iActorSlot:
		slot_list = GetSlotList(slot_id);
		break;
	case EDDListType::iActorTrade:
		slot_list = GetTradeActorBagList();
		break;
	case EDDListType::iDeadBodyBag:
		slot_list = GetPartnerList();
		break;
	case EDDListType::iPartnerTrade:
		slot_list = GetTradePartnerList();
		break;
	case EDDListType::iPartnerTradeBag:
		slot_list = GetTradePartnerBagList();
		break;
	case EDDListType::iQuickSlot:
		slot_list = m_pQuickSlot;
		break;
	case EDDListType::iTrashSlot:
		slot_list = m_pTrashList;
		break;
	}

	if (!slot_list)
		return;

	u32 const cnt = slot_list->ItemsCount();
	for (u32 i = 0; i < cnt; ++i)
	{
		CUICellItem* ci = slot_list->GetItemIdx(i);
		PIItem item = (PIItem)ci->m_pData;
		if (!item)
			continue;

		if (xr_strcmp(section, item->m_section_id.c_str()))
			continue;

		ci->m_select_armament = true;
	}

	m_highlight_clear = false;
}

void pda_show(CUIPdaWnd* pda, bool hide_indik)
{
	if (Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator() != nullptr)
	{
		Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator()->SwitchAnimator();
	}
	else
	{
		pda->ShowDialog(hide_indik);
	}
}

void pda_hide(CUIPdaWnd* pda)
{
	if (Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator() != nullptr)
	{
		Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator()->HideStateAnimator();
	}
	else
	{
		pda->HideDialog();
	}
}

void pda_switch_zoom(CUIPdaWnd* pda)
{
	if (Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator() != nullptr)
	{
		Level().CurrentEntity()->cast_actor()->HudAnimator()->PdaAnimator()->SwitchZoom();
	}
	else
	{
		Msg("Can't switch zoom on PDA without animator :(");
	}
}

void ActorMenu_ShowGamepadLegend(CUIActorMenuBase* menu, bool b)
{
	if (!menu)
	{
		return;
	}
	menu->m_should_show_gamepad_legend = b;
}

#pragma optimize("s",on)
void CUIActorMenu::script_register(lua_State *L)
{
	module(L)
	[
		class_< enum_exporter<EDDListType> >("EDDListType")
			.enum_("EDDListType")
			[
				value("iActorBag", int(EDDListType::iActorBag)),
				value("iActorBelt", int(EDDListType::iActorBelt)),
				value("iActorSlot", int(EDDListType::iActorSlot)),
				value("iActorTrade", int(EDDListType::iActorTrade)),
				value("iDeadBodyBag", int(EDDListType::iDeadBodyBag)),
				value("iInvalid", int(EDDListType::iInvalid)),
				value("iPartnerTrade", int(EDDListType::iPartnerTrade)),
				value("iPartnerTradeBag", int(EDDListType::iPartnerTradeBag)),
				value("iQuickSlot", int(EDDListType::iQuickSlot)),
				value("iTrashSlot", int(EDDListType::iTrashSlot))
			],

			class_< CUIActorMenuBase, CUIDialogWnd>("CUIActorMenuBase")
				.def(constructor<>())
				.def("highlight_section_in_slot", &CUIActorMenuBase::HighlightSectionInSlot)
				.def("highlight_for_each_in_slot", &CUIActorMenuBase::HighlightForEachInSlot)
				.def("get_drag_item", &CUIActorMenuBase::GetCurrentItemAsGameObject)
				.def("refresh_current_cell_item", &CUIActorMenuBase::RefreshCurrentItemCell)
				.def("UpdateConditionProgressBars", &CUIActorMenuBase::UpdateConditionProgressBars)
				.def("CallMessageBoxYesNo", &CUIActorMenuBase::CallMessageBoxYesNo)
				.def("CallMessageBoxOK", &CUIActorMenuBase::CallMessageBoxOK)
				.def("IsShown", &CUIActorMenuBase::IsShown)
				.def("ShowDialog", &CUIActorMenuBase::ShowDialog)
				.def("HideDialog", &CUIActorMenuBase::HideDialog)
				.def("ToSlot", &CUIActorMenuBase::ToSlotScript)
				.def("ToBelt", &CUIActorMenuBase::ToBeltScript)
				.def("GetMenuMode", &CUIActorMenuBase::GetMenuMode)
				.def("ShowGamepadLegend", &ActorMenu_ShowGamepadLegend)
				.def("SetInventorySortSystem", &CUIActorMenuBase::SetInventorySortSystemScript)
				.def("GetInventorySortSystem", &CUIActorMenuBase::GetInventorySortSystemScript),

			class_< CUIActorMenu, CUIActorMenuBase, CUIWndCallback>("CUIActorMenu")
				.def(constructor<>())
				.def("SetMenuMode", &CUIActorMenu::SetMenuMode)
				.def("GetPartner", &ActorMenuGetPartner_script)
				.def("GetInvBox", &ActorMenuGetInvbox_script)
				.def("SetPartner", &ActorMenuSetPartner_script)
				.def("SetInvBox", &ActorMenuSetInvbox_script)
				.def("SetActor", &ActorMenuSetActor_script),
			
			class_< CUIInventoryWnd, CUIActorMenuBase>("CUIInventoryWnd")
				.def(constructor<>()),

			class_< CUICarBodyWnd, CUIActorMenuBase>("CUICarBodyWnd")
				.def(constructor<>()),

			class_< CUITradeWnd, CUIActorMenuBase>("CUITradeWnd")
				.def(constructor<>()),

			class_< CUIUpgradeWnd, CUIActorMenuBase>("CUIUpgradeWnd")
				.def(constructor<>()),

			class_< CUIPdaWnd, CUIDialogWnd>("CUIPdaWnd")
				.def(constructor<>())
				.def("IsShown", &CUIPdaWnd::IsShown)
				.def("ShowDialog", &pda_show)
				.def("HideDialog", &pda_hide)
				.def("SetActiveSubdialog", &CUIPdaWnd::SetActiveSubdialog_script)
				.def("SetActiveDialog", &CUIPdaWnd::SetActiveDialog)
				.def("GetActiveDialog", &CUIPdaWnd::GetActiveDialog)
				.def("GetActiveSection", &CUIPdaWnd::GetActiveSection)
				.def("GetTabControl", &CUIPdaWnd::GetTabControl)
				.def("SwitchZoom", &pda_switch_zoom),

				class_< CUIMainIngameWnd, CUIWindow>("CUIMainIngameWnd")
				.def(constructor<>())
				.def_readonly("UIStaticDiskIO", &CUIMainIngameWnd::UIStaticDiskIO)
				.def_readonly("UIStaticQuickHelp", &CUIMainIngameWnd::UIStaticQuickHelp)
				.def_readonly("UIMotionIcon", &CUIMainIngameWnd::UIMotionIcon)
				.def_readonly("UIZoneMap", &CUIMainIngameWnd::UIZoneMap)
				.def_readonly("UICompassBar", &CUIMainIngameWnd::UICompassBar)
				.def("SetNavigationMode", &CUIMainIngameWnd::SetNavigationModeBool)
				.def("IsCompassBarMode", &CUIMainIngameWnd::IsCompassBarMode)
				.def_readonly("m_ui_hud_states", &CUIMainIngameWnd::m_ui_hud_states)
				.def_readonly("m_ind_bleeding", &CUIMainIngameWnd::m_ind_bleeding)
				.def_readonly("m_ind_radiation", &CUIMainIngameWnd::m_ind_radiation)
				.def_readonly("m_ind_starvation", &CUIMainIngameWnd::m_ind_starvation)
				.def_readonly("m_ind_weapon_broken", &CUIMainIngameWnd::m_ind_weapon_broken)
				.def_readonly("m_ind_helmet_broken", &CUIMainIngameWnd::m_ind_helmet_broken)
				.def_readonly("m_ind_outfit_broken", &CUIMainIngameWnd::m_ind_outfit_broken)
				.def_readonly("m_ind_overweight", &CUIMainIngameWnd::m_ind_overweight)
				.def_readonly("m_ind_overvolume", &CUIMainIngameWnd::m_ind_overvolume)
				.def_readonly("m_ind_boost_psy", &CUIMainIngameWnd::m_ind_boost_psy)
				.def_readonly("m_ind_boost_radia", &CUIMainIngameWnd::m_ind_boost_radia)
				.def_readonly("m_ind_boost_chem", &CUIMainIngameWnd::m_ind_boost_chem)
				.def_readonly("m_ind_boost_wound", &CUIMainIngameWnd::m_ind_boost_wound)
				.def_readonly("m_ind_boost_weight", &CUIMainIngameWnd::m_ind_boost_weight)
				.def_readonly("m_ind_boost_health", &CUIMainIngameWnd::m_ind_boost_health)
				.def_readonly("m_ind_boost_power", &CUIMainIngameWnd::m_ind_boost_power)
				.def_readonly("m_ind_boost_rad", &CUIMainIngameWnd::m_ind_boost_rad),

				class_< CUIZoneMap >("CUIZoneMap")
				.def(constructor<>())
				.def_readwrite("disabled", &CUIZoneMap::disabled)
				.def_readonly("visible", &CUIZoneMap::visible)
				.def("MapFrame", &CUIZoneMap::MapFrame)
				.def("Background", &CUIZoneMap::Background),

				class_< CUICompassBar >("CUICompassBar")
				.def(constructor<>())
				.property("visible", &CUICompassBar::GetHudVisible, &CUICompassBar::SetHudVisible)
				.def("Background", &CUICompassBar::Background)
				.def("GetFrame", &CUICompassBar::GetFrame),

				class_< CUIMotionIcon, CUIWindow>("CUIMotionIcon")
				.def(constructor<>()),

				class_< CUIHudStatesWnd, CUIWindow>("CUIHudStatesWnd")
				.def(constructor<>())
				.def_readonly("m_back", &CUIHudStatesWnd::m_back)
				.def_readonly("m_ui_weapon_ammo_color_active", &CUIHudStatesWnd::m_ui_weapon_ammo_color_active)
				.def_readonly("m_ui_weapon_ammo_color_inactive", &CUIHudStatesWnd::m_ui_weapon_ammo_color_inactive)
				.def_readonly("m_ui_weapon_cur_ammo", &CUIHudStatesWnd::m_ui_weapon_cur_ammo)
				.def_readonly("m_ui_weapon_fmj_ammo", &CUIHudStatesWnd::m_ui_weapon_fmj_ammo)
				.def_readonly("m_ui_weapon_ap_ammo", &CUIHudStatesWnd::m_ui_weapon_ap_ammo)
				.def_readonly("m_ui_weapon_third_ammo", &CUIHudStatesWnd::m_ui_weapon_third_ammo)
				.def_readonly("m_fire_mode", &CUIHudStatesWnd::m_fire_mode)
				.def_readonly("m_ui_grenade", &CUIHudStatesWnd::m_ui_grenade)
				.def_readonly("m_ui_weapon_icon", &CUIHudStatesWnd::m_ui_weapon_icon)
				.def_readonly("m_ui_health_bar", &CUIHudStatesWnd::m_ui_health_bar)
				.def_readonly("m_ui_stamina_bar", &CUIHudStatesWnd::m_ui_stamina_bar)
				.def_readonly("m_radia_damage", &CUIHudStatesWnd::m_radia_damage)
				
	];
	module(L, "ActorMenu")
	[
		def("get_pda_menu", &GetPDAMenu),
		def("get_inventory_window", &GetInventoryWindow),
		def("get_carbody_window", &GetCarBodyWindow),
		def("get_trade_window", &GetTradeWindow),
		def("get_upgrade_window", &GetLegacyUpgradeWindow),
		def("get_actor_menu", &GetActorMenu),
		def("get_menu_mode", &GrabMenuMode),
		def("get_maingame",&GetMainGameMenu)
	];
}