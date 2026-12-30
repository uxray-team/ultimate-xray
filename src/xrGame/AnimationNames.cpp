#include "StdAfx.h"
#include "AnimationNames.h"

#include <nlohmann/json.hpp>

CStalkerAnimationNames GAnimationNames;

static void LoadCollection(const char* FileName, xr_vector<shared_str>& Result)
{
	Result.clear();

	string_path Path;
	string_path ExFileName = {};
	xr_strconcat(ExFileName, "animations\\collections\\", FileName);

	FS.update_path(Path, "$game_config$", ExFileName);

	IReader* Reader = FS.r_open(Path);

	if (!Reader)
	{
		Msg("! Failed to open animation collection: %s", Path);
		FS.r_close(Reader);
		return;
	}

	xr_string JsonString((const char*)Reader->pointer(), Reader->length());
	nlohmann::json Json = nlohmann::json::parse(JsonString.c_str());;
	
	if (!Json.contains("Items"))
	{
		Msg("! Animation collection '%s' has no Items array", Path);
		FS.r_close(Reader);
		return;
	}

	for (const auto& Item : Json["Items"])
	{
		Result.emplace_back(Item.get<std::string>().c_str());
	}

	FS.r_close(Reader);
}

CStalkerAnimationNames::CStalkerAnimationNames()
{
	Load();
	FillDefaults();
}

void CStalkerAnimationNames::FillDefaults()
{
	if (StateNames.empty())
	{
		StateNames.push_back("cr_");
		StateNames.push_back("norm_");
		StateNames.push_back("dmg_norm_");
	}

	if (WeaponNames.empty())
	{
		WeaponNames.push_back("0_");
		WeaponNames.push_back("1_");
		WeaponNames.push_back("2_");
		WeaponNames.push_back("3_");
		WeaponNames.push_back("4_");
		WeaponNames.push_back("5_");
		WeaponNames.push_back("6_");
		WeaponNames.push_back("7_");
		WeaponNames.push_back("8_");
		WeaponNames.push_back("9_");
		WeaponNames.push_back("10_");
	}

	if (WeaponActionNames.empty())
	{
		WeaponActionNames.push_back("draw_");
		WeaponActionNames.push_back("attack_");
		WeaponActionNames.push_back("drop_");
		WeaponActionNames.push_back("holster_");
		WeaponActionNames.push_back("reload_");
		WeaponActionNames.push_back("pick_");
		WeaponActionNames.push_back("aim_");
		WeaponActionNames.push_back("walk_");
		WeaponActionNames.push_back("run_");
		WeaponActionNames.push_back("idle_");
		WeaponActionNames.push_back("prepare_");
		WeaponActionNames.push_back("strap_");
		WeaponActionNames.push_back("unstrap_");
		WeaponActionNames.push_back("look_beack_ls_");
		WeaponActionNames.push_back("look_beack_rs_");
		WeaponActionNames.push_back("escape_");
	}

	if (MovementNames.empty())
	{
		MovementNames.push_back("walk_");
		MovementNames.push_back("run_");
		MovementNames.push_back("escape_");
	}

	if (MovementActionNames.empty())
	{
		MovementActionNames.push_back("fwd_");
		MovementActionNames.push_back("back_");
		MovementActionNames.push_back("ls_");
		MovementActionNames.push_back("rs_");
		MovementActionNames.push_back("0");
	}

	if (InPlaceNames.empty())
	{
		InPlaceNames.push_back("idle_0");
		InPlaceNames.push_back("idle_1");
		InPlaceNames.push_back("turn_right_0");
		InPlaceNames.push_back("turn_left_0");
		InPlaceNames.push_back("turn_right_1");
		InPlaceNames.push_back("turn_left_1");
		InPlaceNames.push_back("jump_begin");
		InPlaceNames.push_back("jump_idle");
		InPlaceNames.push_back("jump_end");
		InPlaceNames.push_back("jump_end_1");
	}

	if (GlobalNames.empty())
	{
		GlobalNames.push_back("damage_");
		GlobalNames.push_back("escape_");
		GlobalNames.push_back("dead_stop_");
		GlobalNames.push_back("hello_");

		GlobalNames.push_back("1_critical_hit_head_");
		GlobalNames.push_back("1_critical_hit_torso_");
		GlobalNames.push_back("1_critical_hit_hend_left_");
		GlobalNames.push_back("1_critical_hit_hend_right_");
		GlobalNames.push_back("1_critical_hit_legs_left_");
		GlobalNames.push_back("1_critical_hit_legs_right_");

		GlobalNames.push_back("2_critical_hit_head_");
		GlobalNames.push_back("2_critical_hit_torso_");
		GlobalNames.push_back("2_critical_hit_hend_left_");
		GlobalNames.push_back("2_critical_hit_hend_right_");
		GlobalNames.push_back("2_critical_hit_legs_left_");
		GlobalNames.push_back("2_critical_hit_legs_right_");

		GlobalNames.push_back("3_critical_hit_head_");
		GlobalNames.push_back("3_critical_hit_torso_");
		GlobalNames.push_back("3_critical_hit_hend_left_");
		GlobalNames.push_back("3_critical_hit_hend_right_");
		GlobalNames.push_back("3_critical_hit_legs_left_");
		GlobalNames.push_back("3_critical_hit_legs_right_");

		GlobalNames.push_back("panic_stand_");
	}

	if (HeadNames.empty())
	{
		HeadNames.push_back("head_idle_0");
		HeadNames.push_back("head_talk_0");
	}

	if (TorsoNames.empty())
	{
		TorsoNames.push_back("torso_");
	}
}

void CStalkerAnimationNames::Load()
{
	LoadCollection("state_names.json", StateNames);
	LoadCollection("weapon_names.json", WeaponNames);
	LoadCollection("weapon_action_names.json", WeaponActionNames);
	LoadCollection("movement_names.json", MovementNames);
	LoadCollection("movement_action_names.json", MovementActionNames);
	LoadCollection("in_place_names.json", InPlaceNames);
	LoadCollection("global_names.json", GlobalNames);
	LoadCollection("head_names.json", HeadNames);
	LoadCollection("torso_names.json", TorsoNames);

	Msg("* Loaded animation name collections");
}

const xr_vector<shared_str>& CStalkerAnimationNames::GetCollection(ECollectionType Type) const &
{
	switch (Type)
	{
		case ECollectionType::State:			return StateNames;
		case ECollectionType::Weapon:			return WeaponNames;
		case ECollectionType::WeaponAction:		return WeaponActionNames;
		case ECollectionType::Movement:			return MovementNames;
		case ECollectionType::MovementAction:	return MovementActionNames;
		case ECollectionType::InPlace:			return InPlaceNames;
		case ECollectionType::Global:			return GlobalNames;
		case ECollectionType::Head:				return HeadNames;
		case ECollectionType::Torso:			return TorsoNames;
		default:								NODEFAULT; return StateNames;
	}
}
