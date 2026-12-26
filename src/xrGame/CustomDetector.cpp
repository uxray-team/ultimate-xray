#include "StdAfx.h"
#include "CustomDetector.h"
#include "Inventory.h"
#include "Actor.h"

CCustomDetector::~CCustomDetector()
{
	m_artefacts.destroy();
	m_zones.destroy();
	TurnDetectorInternal(false);
	xr_delete(m_ui);
}

void CCustomDetector::Load(const char* section)
{
    m_animation_slot = 7;
	inherited::Load(section);

	m_fAfDetectRadius = READ_IF_EXISTS(pSettings, r_float, section, "af_radius", READ_IF_EXISTS(pSettings, r_float, section, "radius", 30.0f));
	m_fAfVisRadius = READ_IF_EXISTS(pSettings, r_float, section, "af_vis_radius", 2.0f);
	m_artefacts.load(section, "af");

	SpatialComponent->type |= ESPATIAL_TYPE::ANOMALY_DETECTOR;

	IPowerManager::SetSelfObject(cast_inventory_item(), H_Parent());
	IPowerManager::Load(section, cast_inventory_item());
	// For SoC, always try to load zones map
	// Otherwise try to load for CScientificDetector only
	if (!hud_sect.size())
	{
		m_zones.load(section, "zone", true);
	}
}

void CCustomDetector::shedule_Update(u32 dt)
{
	PROF_EVENT(__FUNCTION__)

	inherited::shedule_Update(dt);

	IPowerManager::SetEnabled(m_bWorking);

	bool isInHands = false;
	if (attachable_hud_item* itm = g_player_hud->attached_item(1))
	{
		if (itm->m_parent_hud_item == this)
		{
			isInHands = true;
		}
	}

	if (isInHands && IPowerManager::IsAllow())
	{
		if (IPowerManager::GetLeftPowerValue() <= 0)
		{
			m_need_refresh = true;
			m_bWorking = false;
		}
		else
		{
			if (m_need_refresh)
			{
				m_bWorking = true;
				m_need_refresh = false;
			}
		}
	}

	if (!IsWorking())
	{
		return;
	}

	Fvector	P;
	P.set(H_Parent()->Position());
	m_artefacts.feel_touch_update(P, m_fAfDetectRadius);
	m_zones.feel_touch_update(P, m_fAfDetectRadius);
}


void CCustomDetector::UpdateWork()
{
	if (!IsWorking() || !m_ui)
	{
		return;
	}

	UpdateAf();
	UpdateAnomaliesLegacy();
	m_ui->update();
}

void CCustomDetector::UpdateAnomaliesLegacy()
{
	// SoC only
	if (hud_sect.size())
	{
		return;
	}

	CZoneList::ItemsMapIt zit_b = m_zones.m_ItemInfos.begin();
	CZoneList::ItemsMapIt zit_e = m_zones.m_ItemInfos.end();
	CZoneList::ItemsMapIt zit = zit_b;

	for (; zit_b != zit_e; ++zit_b)
	{
		CAnomalyZone* pZone = zit_b->first;

		string16 temp{};
		CLSID2TEXT(pZone->CLS_ID, temp);
		xr_string clsid_text = temp;
		clsid_text = clsid_text.RemoveWhitespaces();

		ITEM_INFO& zone_info = zit_b->second;
		//такой тип зон не обнаруживается
		if (m_zones.m_TypesMap.find(clsid_text.c_str()) == m_zones.m_TypesMap.end() ||
			!pZone->VisibleByDetector())
			continue;

		ITEM_TYPE& zone_type = m_zones.m_TypesMap[clsid_text.c_str()];

		float dist_to_zone = H_Parent()->Position().distance_to(pZone->Position()) - 0.8f * pZone->Radius();
		if (dist_to_zone < 0) dist_to_zone = 0;

		float fRelPow = 1.f - dist_to_zone / m_fAfDetectRadius;
		clamp(fRelPow, 0.f, 1.f);

		//определить текущую частоту срабатывания сигнала
		zone_info.cur_period = zone_type.freq.x +
			(zone_type.freq.y - zone_type.freq.x) * fRelPow * fRelPow * fRelPow * fRelPow;

		float current_snd_time = 1000.f * 1.f / zone_info.cur_period;

		if ((float)zone_info.snd_time > current_snd_time)
		{
			zone_info.snd_time = 0;
			HUD_SOUND_ITEM::PlaySound(zone_type.detect_snds, Fvector().set(0, 0, 0), this, true, false);

		}
		else
			zone_info.snd_time += Device.dwTimeDelta;
	}
}

void CCustomDetector::OnH_B_Independent(bool just_before_destroy)
{
	inherited::OnH_B_Independent(just_before_destroy);

	m_artefacts.clear();
	m_zones.clear();
}

void CCustomDetector::TurnDetectorInternal(bool b)
{
	m_bWorking = b;
	m_zones.UpdateMapLocations(b);

	if (IPowerManager::IsAllow() && IPowerManager::GetLeftPowerValue() <= 0)
	{
		m_bWorking = false;
	}

	if (b && m_ui == nullptr)
	{
		CreateUI();
	}
}

void CCustomDetector::save(NET_Packet& output_packet)
{
	inherited::save(output_packet);
	IPowerManager::net_save(output_packet);
}

void CCustomDetector::load(IReader& input_packet)
{
	inherited::load(input_packet);
	IPowerManager::net_load(input_packet);
}

void CCustomDetector::OnMoveToBelt(const SInvItemPlace& prev)
{
	inherited::OnMoveToBelt(prev);
	if (!hud_sect.size())
	{
		TurnDetectorInternal(true);
	}
}
