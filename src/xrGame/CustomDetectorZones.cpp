#include "StdAfx.h"
#include "CustomDetectorZones.h"
#include "Level.h"
#include "map_manager.h"

////////////////////////////////////////////////////////////////////////
// CAfList

bool CAfList::feel_touch_contact(CObject* O)
{
	TypesMapIt it = m_TypesMap.find(O->cNameSect());

	bool res = (it != m_TypesMap.end());
	if (res)
	{
		CArtefact* pAf = O && O->cast_game_object() ? O->cast_game_object()->cast_artefact() : nullptr;

		if (pAf != nullptr && pAf->GetAfRank() > m_af_rank)
		{
			res = false;
		}
	}

	return res;
}

////////////////////////////////////////////////////////////////////////
// CZoneList

bool CZoneList::feel_touch_contact(CObject* O)
{
	xr_string sect = O->cNameSect_str();
	if (m_use_clsid)
	{
		string16 clsid_text{};
		CLSID2TEXT(O->CLS_ID, clsid_text);
		sect = clsid_text;
	}
	TypesMapIt it = m_TypesMap.find(sect.RemoveWhitespaces().c_str());
	bool res = (it != m_TypesMap.end());

	CAnomalyZone* pZone = O && O->cast_game_object() ? O->cast_game_object()->cast_anomaly_zone() : nullptr;
	if (pZone != nullptr && !pZone->IsEnabled())
	{
		res = false;
	}

	return res;
}

CZoneList::~CZoneList()
{
	clear();
	destroy();
}

void CZoneList::AddRemoveMapSpot(CAnomalyZone* pZone, bool bAdd)
{
	string16 temp{};
	CLSID2TEXT(pZone->CLS_ID, temp);
	xr_string clsid_text = temp;
	clsid_text = clsid_text.RemoveWhitespaces();
	if(m_TypesMap.find(clsid_text.c_str()) == m_TypesMap.end() )return;
	
	if ( bAdd && !pZone->VisibleByDetector() ) return;
		

	ITEM_TYPE& zone_type = m_TypesMap[clsid_text.c_str()];
	if( zone_type.map_location.size() ){
		if( bAdd )
			Level().MapManager().AddMapLocation(*zone_type.map_location,pZone->ID());
		else
			Level().MapManager().RemoveMapLocation(*zone_type.map_location,pZone->ID());
	}
}

void CZoneList::UpdateMapLocations(bool working) // called on turn on/off only
{
	ItemsMapIt it;
	for(it = m_ItemInfos.begin(); it != m_ItemInfos.end(); ++it)
		AddRemoveMapSpot(it->first,working);
}

void CZoneList::feel_touch_new(CObject* O)
{
	inherited::feel_touch_new(O);
	CAnomalyZone* pZone = smart_cast<CAnomalyZone*>(O);
	if (pZone)
	{
		AddRemoveMapSpot(pZone, true);
	}
}

void CZoneList::feel_touch_delete(CObject* O)
{
	inherited::feel_touch_delete(O);
	CAnomalyZone* pZone = smart_cast<CAnomalyZone*>(O);
	if (pZone)
	{
		AddRemoveMapSpot(pZone, false);
	}
}
