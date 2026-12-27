#include "stdafx.h"
#include "UIGamepadLegend.h"
#include "UIStatic.h"
#include "../../xrEngine/xr_input.h"
#include "../../xrEngine/IInputReceiver.h"

void CUIGamepadLegend::Draw()
{
	if (!psGamepadLegendEnabled || !pInput->GetControllerMode())
		return;

	xrCriticalSectionGuard guard(csUi);

	float totalWidth = 0.0f;
	for (CUIWindow* W : m_ChildWndList)
	{
		if (!W || !W->IsShown())
		{
			continue;
		}
		if (W->ui_cast_static())
		{
			W->ui_cast_static()->TextItemControl()->SetGamepadIconSize(1.25f);
			W->ui_cast_static()->AdjustWidthToText();
		}
		totalWidth += W->GetWndSize().x;
		totalWidth += Spacing;
	}

	float x = (GetWidth() / 2.0f) - (totalWidth / 2.0f);
	for (CUIWindow* W : m_ChildWndList)
	{
		if (!W || !W->IsShown() || W->GetCustomDraw())
		{
			continue;
		}

		W->SetWndPos(Fvector2().set(x, 0.f));
		x += W->GetWndSize().x;
		x += Spacing;

		W->Draw();
	}
}

void CUIGamepadLegend::ReloadLegend() 
{
	for (CUIWindow* W : m_ChildWndList)
	{
		if (!W || !W->ui_cast_static())
		{
			continue;
		}

		W->ui_cast_static()->ReloadText();
	}
}