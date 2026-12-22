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
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "MeleeMeshes.h"
#include "MeleeGame.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Init(void)
{
	Ptr<CMeshEditor>	pFirstMesh;
	Ptr<CMeshEditor>	pSecondMesh;

	PreInit();

	//The ships hit as they look: each type's outline is its mesh's.
	pFirstMesh = MeleeMeshKestrel();
	pSecondMesh = MeleeMeshBulwark();
	MeleeShipKestrel(&mcFirstType);
	MeleeShipBulwark(&mcSecondType);
	MeleeMeshOutline(pFirstMesh, &mcFirstType);
	MeleeMeshOutline(pSecondMesh, &mcSecondType);

	mcMelee.Init(&mcFirstType, &mcSecondType);
	memset(&msPlayers, 0, sizeof(SMeleePlayers));
	msPlayers.asHeld[0].Init();
	msPlayers.asHeld[1].Init();
	msPlayers.abComputer[0] = false;
	msPlayers.abComputer[1] = true;
	mbBegun = false;
	mpScene = OTMalloc<CMeleeScene>(&mcMelee, pFirstMesh, MeleeMeshKestrelFlame(), pSecondMesh, MeleeMeshBulwarkFlame());

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Class(void)
{
	U_Unknown(CMeleeShipType, mcFirstType);
	U_Unknown(CMeleeShipType, mcSecondType);
	U_Unknown(CMelee, mcMelee);
	U_Unknown(SMeleePlayers, msPlayers);
	U_Bool(mbBegun);
	M_Pointer(mpScene);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Free(void)
{
	mcMelee.Kill();
	mcSecondType.Kill();
	mcFirstType.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The battle moved on by fSeconds, with each ship flown by its player or
// the computer, and the scene put where the battle then is.  The
// computer decides once for the whole of fSeconds, which is a frame.
// Nothing moves while it's waiting for a player.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Advance(float32 fSeconds)
{
	SMeleeControls	sControls;
	int32			i;

	if (IsWaiting())
	{
		mpScene->Update(&mcMelee);
		return;
	}

	for (i = 0; i < MELEE_SHIPS; i++)
	{
		if (msPlayers.abComputer[i])
		{
			MeleePilot(&mcMelee, i, &sControls);
			mcMelee.SetControls(i, &sControls);
		}
		else
		{
			mcMelee.SetControls(i, &msPlayers.asHeld[i]);
		}
	}
	mcMelee.Advance(fSeconds);
	mpScene->Update(&mcMelee);
}


//////////////////////////////////////////////////////////////////////////
//
// From the beginning again, flown by whoever was flying, and waiting for
// a player if there is one.  What a player is holding is still held.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Restart(void)
{
	mcMelee.Start();
	mbBegun = false;
	mpScene->Update(&mcMelee);
}


//////////////////////////////////////////////////////////////////////////
//
// A player is ready: the battle is no longer waiting.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeGame::Begin(void)
{
	mbBegun = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the battle is standing still until a player begins it.  With
// the computer flying both ships it never is.
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeGame::IsWaiting(void) const
{
	return !mbBegun && !(msPlayers.abComputer[0] && msPlayers.abComputer[1]);
}


//////////////////////////////////////////////////////////////////////////
//
// What the ship's player is holding, to be changed as keys go down and
// up.  It's what the ship does while the computer isn't flying it.
//
//////////////////////////////////////////////////////////////////////////
SMeleeControls* CMeleeGame::GetHeld(int32 iShip)
{
	return &msPlayers.asHeld[iShip];
}


void CMeleeGame::SetComputer(int32 iShip, bool bComputer) { msPlayers.abComputer[iShip] = bComputer; }
bool CMeleeGame::IsComputer(int32 iShip) const { return msPlayers.abComputer[iShip]; }
CMelee* CMeleeGame::GetMelee(void) { return &mcMelee; }
Ptr<CMeleeScene> CMeleeGame::GetScene(void) const { return mpScene; }

