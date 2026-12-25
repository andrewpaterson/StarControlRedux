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
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalMemoryAllocator.h"
#include "StandardLib/Objects.h"
#include "WinRefLib/WinRefWindowFactory.h"
#include "WinRefLib/WinRefInput.h"
#include "MeleeApp.h"


//The reference screen: a common developer's.
#define MELEE_REF_SCREEN_WIDTH		2560
#define MELEE_REF_SCREEN_HEIGHT		1440
#define MELEE_REF_WINDOW_WIDTH		1280
#define MELEE_REF_WINDOW_HEIGHT		800


//////////////////////////////////////////////////////////////////////////
//
// Melee on the reference screen, drawn into memory with nothing on any
// display: for looking at what it draws where there's no screen, with
// --snapshot <file> and --exit (see CMeleeApp).  Run from the
// Melee directory, as on a screen.  Nothing outside it can press a key,
// so --demo has the computer fly both ships.
//
//////////////////////////////////////////////////////////////////////////
int __cdecl main(int argc, char* argv[])
{
	bool	bResult;

	InitMeleeGlobals();

	{
		Ptr<CWinRefWindowFactory>	pNativeFactory;
		CWinRefInput				cRefInput;
		CInt32Rect					cScreen;

		//Rooted while Melee runs.  Its windows hold it too, so it's freed after the last of them.
		pNativeFactory = OTMalloc<CWinRefWindowFactory>(&gcMemoryAllocator, MELEE_REF_WINDOW_WIDTH, MELEE_REF_WINDOW_HEIGHT, (char*)NULL);
		ORoot()->Add(pNativeFactory);
		cScreen.Init(0, 0, MELEE_REF_SCREEN_WIDTH, MELEE_REF_SCREEN_HEIGHT);
		pNativeFactory->SetScreenArea(&cScreen);

		cRefInput.Init();
		bResult = RunMeleeApp(&pNativeFactory, &cRefInput, "../../../CommonLibraries/Libraries/WinInputLib/xml", argc, argv);
		cRefInput.Kill();

		ORoot()->Remove(pNativeFactory);
		pNativeFactory = NULL;
	}

	KillMeleeGlobals();
	return bResult ? 0 : 1;
}

