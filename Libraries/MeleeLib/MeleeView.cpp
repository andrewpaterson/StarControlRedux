/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela MeleeLib

Codaphela MeleeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela MeleeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela MeleeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/StringHelper.h"
#include "BaseLib/Timer.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "WindowLib/Window.h"
#include "MeleeView.h"


static const SMeleeKey	gasMeleeKeys[] =
{
	{ "A",				0,	MK_Left },
	{ "D",				0,	MK_Right },
	{ "W",				0,	MK_Thrust },
	{ "Space",			0,	MK_Primary },
	{ "S",				0,	MK_Secondary },
	{ "Cursor Left",	1,	MK_Left },
	{ "Cursor Right",	1,	MK_Right },
	{ "Cursor Up",		1,	MK_Thrust },
	{ "Cursor Down",	1,	MK_Primary },
	{ "/",				1,	MK_Secondary },
	{ "1",				0,	MK_Computer },
	{ "2",				1,	MK_Computer },
	{ "Enter",			0,	MK_Restart },
	{ "V",				0,	MK_Renderer },
};


#define MELEE_NUM_KEYS	(sizeof(gasMeleeKeys) / sizeof(SMeleeKey))


//////////////////////////////////////////////////////////////////////////
//
// A battle, ready to be flown, in a canvas that fills what it's given.
// With bVulkan it's drawn with Vulkan if there's a device for it;
// without, by the rasteriser, and no device is looked for.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, bool bVulkan)
{
	Ptr<CMeleeScene>	pScene;

	PreInit();

	mpGame = OTMalloc<CMeleeGame>();
	mpDraw = OTMalloc<CMeleeCanvasDraw>(pTheme);
	CCanvas::Init(pWindow, mpDraw);
	miLastAdvance = 0;
	mfKeySeconds = MELEE_VIEW_KEY_SECONDS;
	memset(mabDown, 0, sizeof(mabDown));
	memset(mafKeep, 0, sizeof(mafKeep));

	pScene = mpGame->GetScene();
	mpDraw->UseVulkan(bVulkan);
	mpDraw->SetScene(pScene->GetScene(), "Melee");
	mpDraw->SetSpan(pScene->GetHalfAcross(), pScene->GetHalfUp(), 0.0f);

	SetAlignment(CSH_Stretch, CSV_Stretch);
	SetCanGetFocus(true);
	AddInputAction(IAF_AnyKeyDown, NULL, this, &CMeleeView::KeyDownAction);
	AddInputAction(IAF_AnyKeyUp, NULL, this, &CMeleeView::KeyUpAction);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::Class(void)
{
	CCanvas::Class();

	M_Pointer(mpGame);
	M_Pointer(mpDraw);
	U_Int64(miLastAdvance);
	U_Float32(mfKeySeconds);
	U_BoolArray(mabDown, MELEE_SHIPS * MELEE_VIEW_CONTROLS);
	U_Float32Array(mafKeep, MELEE_SHIPS * MELEE_VIEW_CONTROLS);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::Free(void)
{
	CCanvas::Free();
}


//////////////////////////////////////////////////////////////////////////
//
// The battle moved on by the time since this was last called, none the
// first time, and none while it's paused.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::Advance(void)
{
	int64	iNow;
	float32	fSeconds;

	iNow = GetDebugTickCount();
	fSeconds = ((miLastAdvance != 0) && !IsPaused()) ? (float32)(iNow - miLastAdvance) / 1000.0f : 0.0f;
	miLastAdvance = iNow;
	AdvanceBy(fSeconds);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the battle is standing still because its window isn't the
// active one: no key reaches it then, so a player couldn't fly.
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeView::IsPaused(void)
{
	return !GetWindow()->GetFocus()->IsActive();
}


//////////////////////////////////////////////////////////////////////////
//
// The battle moved on by fSeconds, and the canvas drawn again showing
// both ships.  Controls kept on after their keys came up are let go when
// their time is over.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::AdvanceBy(float32 fSeconds)
{
	Ptr<CMeleeScene>	pScene;

	mpGame->Advance(fSeconds);
	ReleaseKept(fSeconds);
	pScene = mpGame->GetScene();
	mpDraw->SetSpan(pScene->GetHalfAcross(), pScene->GetHalfUp(), fSeconds);
	mpDraw->Redraw();
	Invalidate();
}


//////////////////////////////////////////////////////////////////////////
//
// The field of a ship's controls that a control's key holds.
//
//////////////////////////////////////////////////////////////////////////
static bool* MeleeViewHeld(SMeleeControls* psHeld, EMeleeKey eControl)
{
	switch (eControl)
	{
	case MK_Left:
		return &psHeld->bLeft;
	case MK_Right:
		return &psHeld->bRight;
	case MK_Thrust:
		return &psHeld->bThrust;
	case MK_Primary:
		return &psHeld->bPrimary;
	default:
		return &psHeld->bSecondary;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A control's key has gone down or come up.  Down, the control is on, and
// stays on for at least the key seconds.  Up, it goes off unless it's
// still being kept on, when ReleaseKept turns it off in its time.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::Control(int32 iShip, EMeleeKey eControl, bool bDown)
{
	size	uiControl;
	bool*	pbHeld;

	uiControl = (size)iShip * MELEE_VIEW_CONTROLS + (size)eControl;
	pbHeld = MeleeViewHeld(mpGame->GetHeld(iShip), eControl);
	mabDown[uiControl] = bDown;
	if (bDown)
	{
		*pbHeld = true;
		mafKeep[uiControl] = mfKeySeconds;
	}
	else if (mafKeep[uiControl] <= 0.0f)
	{
		*pbHeld = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// fSeconds of the battle have gone by with the controls as they were: a
// control that was only being kept on, its key up, goes off once it has
// been on for long enough.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::ReleaseKept(float32 fSeconds)
{
	int32	iShip;
	int32	iControl;
	size	uiControl;

	for (iShip = 0; iShip < MELEE_SHIPS; iShip++)
	{
		for (iControl = 0; iControl < MELEE_VIEW_CONTROLS; iControl++)
		{
			uiControl = (size)iShip * MELEE_VIEW_CONTROLS + (size)iControl;
			if (mafKeep[uiControl] > 0.0f)
			{
				mafKeep[uiControl] -= fSeconds;
				if ((mafKeep[uiControl] <= 0.0f) && !mabDown[uiControl])
				{
					*MeleeViewHeld(mpGame->GetHeld(iShip), (EMeleeKey)iControl) = false;
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// How long a control stays on for once its key is pressed, however soon
// the key comes up: none for a control that's on only while its key is
// down.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::SetKeySeconds(float32 fSeconds)
{
	mfKeySeconds = fSeconds;
}


//////////////////////////////////////////////////////////////////////////
//
// Once the view is in its window, so its keys work without clicking it
// first.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::FocusView(void)
{
	GetWindow()->GetFocus()->SetFocus(this);
}


//////////////////////////////////////////////////////////////////////////
//
// A key that isn't one of the battle's goes on to whatever else wants it.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::KeyDownAction(SComponentInputEvent* psEvent)
{
	psEvent->bPass = !Key(psEvent->szName, true);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeView::KeyUpAction(SComponentInputEvent* psEvent)
{
	psEvent->bPass = !Key(psEvent->szName, false);
}


//////////////////////////////////////////////////////////////////////////
//
// What the key named does, as it goes down or comes up: a control is
// held while its key is down, and the others act as they go down.  A
// control pressed for a ship a player flies begins a battle that's
// waiting, and so does Enter, which otherwise starts the battle again.
// False if it isn't one of the battle's keys.
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeView::Key(const char* szName, bool bDown)
{
	const SMeleeKey*	psKey;
	size				i;

	if (szName == NULL)
	{
		return false;
	}

	for (i = 0; i < MELEE_NUM_KEYS; i++)
	{
		psKey = &gasMeleeKeys[i];
		if (StringCompare(psKey->szName, szName) == 0)
		{
			if (psKey->eKey <= MK_Secondary)
			{
				if (bDown && !mpGame->IsComputer(psKey->iShip))
				{
					mpGame->Begin();
				}
				Control(psKey->iShip, psKey->eKey, bDown);
				return true;
			}

			switch (psKey->eKey)
			{
			case MK_Computer:
				if (bDown)
				{
					mpGame->SetComputer(psKey->iShip, !mpGame->IsComputer(psKey->iShip));
				}
				break;
			case MK_Restart:
				if (bDown && mpGame->IsWaiting())
				{
					mpGame->Begin();
				}
				else if (bDown)
				{
					mpGame->Restart();
				}
				break;
			case MK_Renderer:
				if (bDown)
				{
					mpDraw->SwitchRenderer();
				}
				break;
			default:
				break;
			}
			return true;
		}
	}
	return false;
}


Ptr<CMeleeGame> CMeleeView::GetGame(void) const { return mpGame; }
Ptr<CMeleeCanvasDraw> CMeleeView::GetDraw(void) const { return mpDraw; }

