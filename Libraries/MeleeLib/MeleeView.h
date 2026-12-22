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
#ifndef __MELEE_VIEW_H__
#define __MELEE_VIEW_H__
#include "WindowLib/Canvas.h"
#include "MeleeCanvasDraw.h"
#include "MeleeGame.h"


#define MELEE_VIEW_CONTROLS			5		//A ship's controls: the first of EMeleeKey.
#define MELEE_VIEW_KEY_SECONDS	0.13f	//The least a control stays on for once its key is pressed.


//What a key does in a battle.
enum EMeleeKey
{
	MK_Left,		//A ship's controls, held while the key is: these five come first.
	MK_Right,
	MK_Thrust,
	MK_Primary,
	MK_Secondary,
	MK_Computer,	//The computer flies the ship, or stops flying it.
	MK_Restart,		//The battle starts again, or begins if it's waiting to.
	MK_Renderer,	//Drawn by the other renderer.
};


//A key, by the name its keyboard gives it, and what it does to which ship.
struct SMeleeKey
{
	const char*	szName;
	int32		iShip;
	EMeleeKey	eKey;
};


//A canvas showing a battle, with the keys that fly it.  The first ship is flown with A and D to turn, W to thrust,
//Space for its primary weapon and S for its secondary; the second with the cursor keys left, right and up, and the
//cursor's down for its primary and / for its secondary.  1 and 2 hand the first and the second ship to the computer
//or take it back, Enter starts the battle again, and V goes between Vulkan and the rasteriser.  None of them is a
//shift, control or alt, as a key pressed with one of those held is a chord and not that key.
//
//Advance moves the battle on by the time since it was last called, and has the canvas drawn again: the window's tick
//calls it.  It's the view's keys that are held, so the view must have the focus (FocusView).
//
//A battle with a player in it doesn't begin until a player presses one of a ship's controls, or Enter (see
//CMeleeGame), and it stands still while its window isn't the active one, when no key would reach it (IsPaused).
//
//A control stays on for at least MELEE_VIEW_KEY_SECONDS of the battle's time from when its key is pressed, however soon
//the key comes up (SetKeySeconds changes how long).  A remote desktop, TeamViewer for one, sends a key's press and its
//release in the same instant, and sends both again every 70 to 90 milliseconds while the key is held at the other end:
//without this such a key is never down when the battle moves on, and with it a key held there is a control held here.
//On a keyboard it only makes a very quick tap a little longer.
class CMeleeView : public CCanvas
{
CONSTRUCTABLE(CMeleeView);
DESTRUCTABLE(CMeleeView);
protected:
	Ptr<CMeleeGame>			mpGame;
	Ptr<CMeleeCanvasDraw>	mpDraw;
	int64					miLastAdvance;  //When Advance was last called, 0 if it hasn't been.
	float32					mfKeySeconds;
	bool					mabDown[MELEE_SHIPS * MELEE_VIEW_CONTROLS];  //Each ship's controls whose keys are down.
	float32					mafKeep[MELEE_SHIPS * MELEE_VIEW_CONTROLS];  //Seconds each stays on for yet, whatever its key does.

public:
	void					Init(Ptr<CWindow> pWindow, Ptr<CWindowTheme> pTheme, bool bVulkan);
	void					Class(void) override;
	void					Free(void) override;

	void					Advance(void);
	void					AdvanceBy(float32 fSeconds);
	void					FocusView(void);
	bool					IsPaused(void);
	void					SetKeySeconds(float32 fSeconds);

	Ptr<CMeleeGame>			GetGame(void) const;
	Ptr<CMeleeCanvasDraw>	GetDraw(void) const;

	void					KeyDownAction(SComponentInputEvent* psEvent);
	void					KeyUpAction(SComponentInputEvent* psEvent);

protected:
	bool					Key(const char* szName, bool bDown);
	void					Control(int32 iShip, EMeleeKey eControl, bool bDown);
	void					ReleaseKept(float32 fSeconds);
};


#endif // __MELEE_VIEW_H__

