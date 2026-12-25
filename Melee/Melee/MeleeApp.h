/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela Melee

Codaphela Melee is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela Melee is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela Melee.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __MELEE_APP_H__
#define __MELEE_APP_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/FontColours.h"
#include "InputLib/Input.h"
#include "InputLib/NativeInput.h"
#include "WindowLib/ComponentInput.h"
#include "WindowLib/GridContainer.h"
#include "WindowLib/Label.h"
#include "WindowLib/NativeWindowFactory.h"
#include "WindowLib/ProgressBar.h"
#include "WindowLib/Window.h"
#include "WindowLib/WindowInputSource.h"
#include "WindowLib/WindowTheme.h"
#include "MeleeLib/MeleeView.h"


#define MELEE_APP_BAR_HEIGHT		10
#define MELEE_APP_SNAPSHOT_TICKS	10				//The fewest ticks before --snapshot's image is saved, so everything has been laid out and drawn.
#define MELEE_APP_SNAPSHOT_STEP		(1.0f / 60.0f)	//How far each tick moves the battle on while a snapshot is waited for.

#define MELEE_ARGUMENT_SNAPSHOT			"--snapshot"			//A file the window is saved to as a PNG.
#define MELEE_ARGUMENT_SNAPSHOT_SECONDS	"--snapshot-seconds"	//How much of the battle is played before it.
#define MELEE_ARGUMENT_EXIT				"--exit"				//The window closes once the snapshot is saved.
#define MELEE_ARGUMENT_DEMO				"--demo"				//The computer flies both ships.
#define MELEE_ARGUMENT_NO_VULKAN		"--no-vulkan"			//The battle is drawn by the rasteriser.


//A battle between two ships in a window: along the top each ship's name, who flies it, and its hull and energy as bars;
//the battle (MeleeLib's CMeleeView, which has the keys); and along the bottom what's happening and what the keys are.
//main makes it, adds it to the root, runs it and removes it from the root.
//
//The window is ticked as fast as it's painted, and each tick moves the battle on by the time that's passed (Tick).
//The battle waits for a player's first key before it begins, and stands still while the window isn't the active one;
//the status says which.
//
//Its arguments: --snapshot <file> saves the window as a PNG there, after --snapshot-seconds <n> of the battle (none
//without it) played a sixtieth of a second a tick rather than by the clock, so it's the same picture every time; --exit
//then closes the window, which is how it's looked at on the reference screen (MeleeRef).  --demo has the computer fly
//both ships, and --no-vulkan has it drawn by the rasteriser whatever the machine has.
class CMeleeApp : public CObject
{
CONSTRUCTABLE(CMeleeApp);
DESTRUCTABLE(CMeleeApp);
protected:
	Ptr<CWindow>				mpWindow;
	Ptr<CFontColours>			mpFontColours;
	Ptr<CWindowTheme>			mpTheme;
	Ptr<CGridContainer>			mpMain;  //The ships' bars over the battle over the status.
	Ptr<CGridContainer>			mpBars;
	Ptr<CMeleeView>				mpView;
	Ptr<CLabel>					mpFirstName;
	Ptr<CProgressBar>			mpFirstHull;
	Ptr<CProgressBar>			mpFirstEnergy;
	Ptr<CLabel>					mpSecondName;
	Ptr<CProgressBar>			mpSecondHull;
	Ptr<CProgressBar>			mpSecondEnergy;
	Ptr<CLabel>					mpStatus;
	Ptr<CInput>					mpInput;
	Ptr<CWindowInputSource>		mpInputSource;
	CComponentInput				mcComponentInput;
	bool						mbValid;
	bool						mbInputs;  //The component input is set up.
	bool						mbExit;  //The window stops at the next tick.
	bool						mbSnapshot;  //A snapshot is asked for: the battle is moved on a fixed step a tick.
	bool						mbSnapshotExit;  //The window stops once the snapshot is saved.
	bool						mbDemo;  //The computer flies both ships.
	bool						mbVulkan;  //The battle may be drawn with Vulkan.
	CChars						mszSnapshot;  //--snapshot's file, or empty.
	int32						miSnapshotTicks;  //Ticks until the snapshot is saved, -1 once it has been or if none is asked for.

public:
	void	Init(void);
	bool	Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;

	bool	Run(void);
	void	Tick(Ptr<CWindow> pWindow);

protected:
	void	ReadArguments(int argc, char* argv[]);
	void	MakeBars(void);
	void	ShowMelee(void);
	void	ShowShip(int32 iShip, Ptr<CLabel> pName, Ptr<CProgressBar> pHull, Ptr<CProgressBar> pEnergy);
	void	SetLabel(Ptr<CLabel> pLabel, const char* szText);
	void	Snapshot(Ptr<CWindow> pWindow);
};


void	InitMeleeGlobals(void);
void	KillMeleeGlobals(void);
bool	RunMeleeApp(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[]);


#endif // __MELEE_APP_H__

