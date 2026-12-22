/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela TestMeleeLib

Codaphela TestMeleeLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela TestMeleeLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela TestMeleeLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "MeleeLib/MeleeGeometry.h"
#include "MeleeLib/MeleePilot.h"
#include "TestLib/Assert.h"


#define TEST_PILOT_STEP	(1.0f / 120.0f)


//////////////////////////////////////////////////////////////////////////
//
// The battle flown by pilots for up to fSeconds, or until it's over.
// A pilot for a ship that hasn't one leaves it doing nothing.
//
//////////////////////////////////////////////////////////////////////////
static void TestMeleePilotFly(CMelee* pcMelee, bool bFirst, bool bSecond, float32 fSeconds)
{
	SMeleeControls	sControls;
	int32			iSteps;
	int32			i;

	iSteps = (int32)(fSeconds / TEST_PILOT_STEP);
	for (i = 0; (i < iSteps) && !pcMelee->IsOver(); i++)
	{
		if (bFirst)
		{
			MeleePilot(pcMelee, 0, &sControls);
			pcMelee->SetControls(0, &sControls);
		}
		if (bSecond)
		{
			MeleePilot(pcMelee, 1, &sControls);
			pcMelee->SetControls(1, &sControls);
		}
		pcMelee->Step(TEST_PILOT_STEP);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pilot turns the shorter way to face the other ship, thrusts when
// it's far off and facing it, and fires when it's in reach and in front.
// The planet comes before the other ship.
//
//////////////////////////////////////////////////////////////////////////
void TestMeleePilotDecides(void)
{
	CMeleeShipType	cKestrel;
	CMeleeShipType	cBulwark;
	CMelee			cMelee;
	SMeleeShip*		psShip;
	SMeleeShip*		psOther;
	SMeleeControls	sControls;

	MeleeShipKestrel(&cKestrel);
	MeleeShipBulwark(&cBulwark);
	cMelee.Init(&cKestrel, &cBulwark);
	psShip = cMelee.GetShip(0);
	psOther = cMelee.GetShip(1);

	//The other ship far off to the right, along the bottom away from the planet.
	psShip->sPosition.Init(20.0f, 10.0f);
	psShip->fHeading = 0.0f;
	psOther->sPosition.Init(180.0f, 10.0f);
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bRight);
	AssertFalse(sControls.bLeft);
	AssertFalse(sControls.bThrust);  //Not while it's facing a quarter turn away.
	AssertFalse(sControls.bPrimary);

	psShip->fHeading = MELEE_PI;
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bLeft);
	AssertFalse(sControls.bRight);

	psShip->fHeading = MELEE_PI * 0.5f;
	MeleePilot(&cMelee, 0, &sControls);
	AssertFalse(sControls.bLeft);
	AssertFalse(sControls.bRight);
	AssertTrue(sControls.bThrust);
	AssertFalse(sControls.bPrimary);  //Out of its bolts' reach,
	AssertTrue(sControls.bSecondary);  //though not its seeker's.

	//In reach and in front: bolts, and a seeker while there's energy to spare.
	psOther->sPosition.Init(70.0f, 10.0f);
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bPrimary);
	AssertTrue(sControls.bSecondary);
	AssertFalse(sControls.bThrust);
	psShip->fEnergy = cKestrel.mfEnergy * 0.3f;
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bPrimary);
	AssertFalse(sControls.bSecondary);

	//The Bulwark's pilot sets its burst off when a shot is close, or the other ship is.
	MeleePilot(&cMelee, 1, &sControls);
	AssertFalse(sControls.bSecondary);
	psShip->sPosition.Init(180.0f, 10.0f);
	psOther->sPosition.Init(170.0f, 10.0f);
	MeleePilot(&cMelee, 1, &sControls);
	AssertTrue(sControls.bSecondary);

	//Drifting at the planet, a pilot turns to the side to pass it, and thrusts once it's nearly facing that way,
	//whatever the other ship is doing.
	psShip->sPosition.Init(200.0f, 150.0f);
	psShip->sVelocity.Init(1.0f, 30.0f);
	psShip->fHeading = 0.0f;
	psOther->sPosition.Init(300.0f, 300.0f);
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bRight);  //The planet is a little to the left of where it's going, so it passes on the right.
	AssertFalse(sControls.bLeft);
	AssertFalse(sControls.bThrust);
	AssertFalse(sControls.bPrimary);
	psShip->fHeading = MELEE_PI * 0.5f + 0.1f;
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bThrust);
	AssertFalse(sControls.bRight);

	//Too near it, it thrusts straight out.
	psShip->sPosition.Init(200.0f, 180.0f);
	psShip->sVelocity.Init(0.0f, 0.0f);
	psShip->fHeading = MELEE_PI;
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bThrust);
	AssertFalse(sControls.bLeft);
	AssertFalse(sControls.bRight);

	//With the planet between the ships it flies round, not at the other ship, and holds its fire.
	psShip->sPosition.Init(140.0f, 199.0f);
	psShip->fHeading = MELEE_PI * 0.5f;
	psOther->sPosition.Init(260.0f, 200.0f);
	MeleePilot(&cMelee, 0, &sControls);
	AssertTrue(sControls.bRight);  //The planet is a little above the way across, so round underneath it.
	AssertFalse(sControls.bLeft);
	AssertFalse(sControls.bPrimary);
	AssertFalse(sControls.bSecondary);

	//A destroyed ship's pilot does nothing.
	psShip->bAlive = false;
	MeleePilot(&cMelee, 0, &sControls);
	AssertFalse(sControls.bThrust);
	AssertFalse(sControls.bLeft);

	cMelee.Kill();
	cBulwark.Kill();
	cKestrel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A pilot beats a ship that does nothing, with either ship, and isn't
// hurt doing it: it never flies into the planet.
//
//////////////////////////////////////////////////////////////////////////
void TestMeleePilotBeatsNobody(void)
{
	CMeleeShipType	cKestrel;
	CMeleeShipType	cBulwark;
	CMelee			cMelee;

	MeleeShipKestrel(&cKestrel);
	MeleeShipBulwark(&cBulwark);

	cMelee.Init(&cKestrel, &cBulwark);
	TestMeleePilotFly(&cMelee, true, false, 180.0f);
	AssertTrue(cMelee.IsOver());
	AssertInt(0, cMelee.GetWinner());
	AssertFloat(cKestrel.mfHull, cMelee.GetShip(0)->fHull, 4);
	cMelee.Kill();

	cMelee.Init(&cKestrel, &cBulwark);
	TestMeleePilotFly(&cMelee, false, true, 180.0f);
	AssertTrue(cMelee.IsOver());
	AssertInt(1, cMelee.GetWinner());
	AssertFloat(cBulwark.mfHull, cMelee.GetShip(1)->fHull, 4);
	cMelee.Kill();

	cBulwark.Kill();
	cKestrel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Two pilots finish a battle, and the same battle goes the same way
// every time.
//
//////////////////////////////////////////////////////////////////////////
void TestMeleePilotAgainstPilot(void)
{
	CMeleeShipType	cKestrel;
	CMeleeShipType	cBulwark;
	CMelee			cMelee;
	int32			iWinner;
	float32			fSeconds;
	float32			fHull;

	MeleeShipKestrel(&cKestrel);
	MeleeShipBulwark(&cBulwark);

	cMelee.Init(&cKestrel, &cBulwark);
	TestMeleePilotFly(&cMelee, true, true, 600.0f);
	AssertTrue(cMelee.IsOver());
	iWinner = cMelee.GetWinner();
	fSeconds = cMelee.GetSeconds();
	fHull = cMelee.GetShip(0)->fHull + cMelee.GetShip(1)->fHull;
	AssertTrue(cMelee.GetShip(0)->fHull < cKestrel.mfHull);  //Both were hit on the way.
	AssertTrue(cMelee.GetShip(1)->fHull < cBulwark.mfHull);
	cMelee.Kill();

	cMelee.Init(&cKestrel, &cBulwark);
	TestMeleePilotFly(&cMelee, true, true, 600.0f);
	AssertInt(iWinner, cMelee.GetWinner());
	AssertFloat(fSeconds, cMelee.GetSeconds(), 5);
	AssertFloat(fHull, cMelee.GetShip(0)->fHull + cMelee.GetShip(1)->fHull, 5);
	cMelee.Kill();

	cBulwark.Kill();
	cKestrel.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void TestMeleePilot(void)
{
	BeginTests();

	TestMeleePilotDecides();
	TestMeleePilotBeatsNobody();
	TestMeleePilotAgainstPilot();

	TestStatistics();
}

