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
#include <math.h>
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/Light.h"
#include "MeleeGeometry.h"
#include "MeleeMeshes.h"
#include "MeleeScene.h"


//////////////////////////////////////////////////////////////////////////
//
// The matrix that puts a mesh, which faces along -z, psFromMiddle from
// the middle of the view facing fHeading: fScale its size, and fLength
// its size again along the way it faces, for a beam.
//
//////////////////////////////////////////////////////////////////////////
void MeleeSceneMatrix(SFloat4x4* psDest, const SFloat32Vec2* psFromMiddle, float32 fHeading, float32 fScale, float32 fLength)
{
	float32	fSin;
	float32	fCos;

	fSin = sinf(fHeading);
	fCos = cosf(fHeading);

	//Its right, its up and its back, in the scene.
	psDest->x.Init(fCos * fScale, 0.0f, fSin * fScale, 0.0f);
	psDest->y.Init(0.0f, fScale, 0.0f, 0.0f);
	psDest->z.Init(-fSin * fScale * fLength, 0.0f, fCos * fScale * fLength, 0.0f);
	psDest->pos.Init(psFromMiddle->x, 0.0f, -psFromMiddle->y, 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::Init(Ptr<CScene> pScene, Ptr<CMeshEditor> pEditor)
{
	PreInit();

	mpScene = pScene;
	mpEditor = pEditor;
	mapShown.Init();
	muiPlaced = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::Class(void)
{
	M_Pointer(mpScene);
	M_Pointer(mpEditor);
	M_Embedded(mapShown);
	U_Size(muiPlaced);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::Begin(void)
{
	muiPlaced = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The next instance, in the scene at psWorld.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::Place(SFloat4x4* psWorld)
{
	Ptr<CConnection>	pConnection;

	if (muiPlaced < mapShown.NumElements())
	{
		pConnection = mapShown.Get(muiPlaced)->mapConnections.Get(0);
		pConnection->msLocalMatrix = *psWorld;
		pConnection->msWorldMatrix = *psWorld;
	}
	else
	{
		mapShown.Add(mpScene->AddInstance(mpEditor, psWorld));
	}
	muiPlaced++;
}


//////////////////////////////////////////////////////////////////////////
//
// Those not placed since Begin leave the scene, kept by it as spares.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeInstances::End(void)
{
	size	uiLast;

	while (mapShown.NumElements() > muiPlaced)
	{
		uiLast = mapShown.NumElements() - 1;
		mpScene->RemoveInstance(mapShown.Get(uiLast));
		mapShown.RemoveAt(uiLast);
	}
}


size CMeleeInstances::NumShown(void) { return mapShown.NumElements(); }


//////////////////////////////////////////////////////////////////////////
//
// The scene of pcMelee as it is now.  Each ship's mesh faces along -z
// about the ship's middle, and its flame is what's shown behind it while
// it thrusts.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::Init(CMelee* pcMelee, Ptr<CMeshEditor> pFirstShip, Ptr<CMeshEditor> pFirstFlame, Ptr<CMeshEditor> pSecondShip, Ptr<CMeshEditor> pSecondFlame)
{
	PreInit();

	mpScene = OTMalloc<CScene>();
	mpStars = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshStars());
	mpPlanet = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshPlanet(pcMelee->GetPlanetRadius()));
	mpFirstShip = OTMalloc<CMeleeInstances>(mpScene, pFirstShip);
	mpFirstFlame = OTMalloc<CMeleeInstances>(mpScene, pFirstFlame);
	mpSecondShip = OTMalloc<CMeleeInstances>(mpScene, pSecondShip);
	mpSecondFlame = OTMalloc<CMeleeInstances>(mpScene, pSecondFlame);
	mpBeams = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshBeam());
	mpBolts = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshBolt());
	mpSeekers = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshSeeker());
	mpHits = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshHit());
	mpBursts = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshBurst());
	mpExplosions = OTMalloc<CMeleeInstances>(mpScene, MeleeMeshExplosion());
	msMiddle = pcMelee->GetPlanet();
	mfHalfAcross = MELEE_SCENE_MARGIN;
	mfHalfUp = MELEE_SCENE_MARGIN;
	AddLights();

	PostInit();

	Update(pcMelee);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::Class(void)
{
	M_Pointer(mpScene);
	M_Pointer(mpFirstShip);
	M_Pointer(mpFirstFlame);
	M_Pointer(mpSecondShip);
	M_Pointer(mpSecondFlame);
	M_Pointer(mpBeams);
	M_Pointer(mpBolts);
	M_Pointer(mpSeekers);
	M_Pointer(mpHits);
	M_Pointer(mpBursts);
	M_Pointer(mpExplosions);
	M_Pointer(mpPlanet);
	M_Pointer(mpStars);
	U_2Float32(msMiddle);
	U_Float32(mfHalfAcross);
	U_Float32(mfHalfUp);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// Enough light everywhere that nothing is black against space, and a
// light from above and a little to one side that gives the ships their
// shape.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::AddLights(void)
{
	Ptr<CLight>	pLight;
	SFloat4x4	sTurn;
	SFloat4x4	sTilt;

	pLight = OTMalloc<CLight>();
	pLight->meType = LT_Ambient;
	pLight->mfIntensity = 0.45f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	mpScene->mapLights.Add(pLight);

	pLight = OTMalloc<CLight>();
	pLight->meType = LT_Directional;
	pLight->mfIntensity = 0.7f;
	pLight->msColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pLight->mpConnection = OTMalloc<CConnection>();
	Float4x4RotationY(&sTurn, 0.6f);
	Float4x4RotationX(&sTilt, -1.05f);
	Float4x4Multiply(&pLight->mpConnection->msWorldMatrix, &sTilt, &sTurn);
	pLight->mpConnection->msLocalMatrix = pLight->mpConnection->msWorldMatrix;
	mpScene->mapLights.Add(pLight);
}


//////////////////////////////////////////////////////////////////////////
//
// Everything put where the battle has it now.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::Update(CMelee* pcMelee)
{
	SFloat32Vec2	sPlanet;
	SFloat32Vec2	sFromMiddle;
	SFloat4x4		sWorld;

	FindMiddle(pcMelee);
	PlaceStars();

	sPlanet = pcMelee->GetPlanet();
	pcMelee->Delta(&sFromMiddle, &msMiddle, &sPlanet);
	MeleeSceneMatrix(&sWorld, &sFromMiddle, 0.0f, 1.0f, 1.0f);
	mpPlanet->Begin();
	mpPlanet->Place(&sWorld);
	mpPlanet->End();

	PlaceShips(pcMelee);
	PlaceShots(pcMelee);
	PlaceEffects(pcMelee);
}


//////////////////////////////////////////////////////////////////////////
//
// Half way between the ships by the shorter way, and how far from there
// each is with a margin; on the one that's left when there's only one,
// and where it last was when there's neither.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::FindMiddle(CMelee* pcMelee)
{
	SMeleeShip*		psFirst;
	SMeleeShip*		psSecond;
	SFloat32Vec2	sDelta;

	psFirst = pcMelee->GetShip(0);
	psSecond = pcMelee->GetShip(1);
	mfHalfAcross = MELEE_SCENE_MARGIN;
	mfHalfUp = MELEE_SCENE_MARGIN;
	if (psFirst->bAlive && psSecond->bAlive)
	{
		pcMelee->Delta(&sDelta, &psFirst->sPosition, &psSecond->sPosition);
		msMiddle.x = MeleeWrap(psFirst->sPosition.x + sDelta.x * 0.5f, pcMelee->GetSize());
		msMiddle.y = MeleeWrap(psFirst->sPosition.y + sDelta.y * 0.5f, pcMelee->GetSize());
		mfHalfAcross += fabsf(sDelta.x) * 0.5f;
		mfHalfUp += fabsf(sDelta.y) * 0.5f;
	}
	else if (psFirst->bAlive)
	{
		msMiddle = psFirst->sPosition;
	}
	else if (psSecond->bAlive)
	{
		msMiddle = psSecond->sPosition;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The tiles of stars, as many each way as cover whatever can be seen,
// placed so that the stars stay where they are in the battle as the
// middle of the view moves over them.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::PlaceStars(void)
{
	SFloat4x4	sWorld;
	float32		fAcross;
	float32		fDown;
	int32		iAcross;
	int32		iDown;

	fAcross = -MeleeWrap(msMiddle.x, MELEE_STAR_TILE) - MELEE_STAR_TILE * (float32)(MELEE_SCENE_STAR_TILES / 2);
	fDown = MeleeWrap(msMiddle.y, MELEE_STAR_TILE) - MELEE_STAR_TILE * (float32)(MELEE_SCENE_STAR_TILES / 2 + 1);

	mpStars->Begin();
	for (iDown = 0; iDown < MELEE_SCENE_STAR_TILES; iDown++)
	{
		for (iAcross = 0; iAcross < MELEE_SCENE_STAR_TILES; iAcross++)
		{
			sWorld.Identity();
			sWorld.pos.Init(fAcross + MELEE_STAR_TILE * (float32)iAcross, 0.0f, fDown + MELEE_STAR_TILE * (float32)iDown, 1.0f);
			mpStars->Place(&sWorld);
		}
	}
	mpStars->End();
}


//////////////////////////////////////////////////////////////////////////
//
// A ship that's been destroyed isn't shown.  Its flame is while it
// thrusts, and its beam while that's on, as long as the beam reaches.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::PlaceShips(CMelee* pcMelee)
{
	CMeleeInstances*	apcShips[MELEE_SHIPS];
	CMeleeInstances*	apcFlames[MELEE_SHIPS];
	SMeleeShip*			psShip;
	SFloat32Vec2		sFromMiddle;
	SFloat32Vec2		sMuzzle;
	SFloat4x4			sWorld;
	int32				i;

	apcShips[0] = &mpFirstShip;
	apcShips[1] = &mpSecondShip;
	apcFlames[0] = &mpFirstFlame;
	apcFlames[1] = &mpSecondFlame;

	mpBeams->Begin();
	for (i = 0; i < MELEE_SHIPS; i++)
	{
		psShip = pcMelee->GetShip(i);
		apcShips[i]->Begin();
		apcFlames[i]->Begin();
		if (psShip->bAlive)
		{
			pcMelee->Delta(&sFromMiddle, &msMiddle, &psShip->sPosition);
			MeleeSceneMatrix(&sWorld, &sFromMiddle, psShip->fHeading, 1.0f, 1.0f);
			apcShips[i]->Place(&sWorld);
			if (psShip->bThrusting)
			{
				apcFlames[i]->Place(&sWorld);
			}
			if (psShip->bBeam && (psShip->fBeamLength > 0.0f))
			{
				pcMelee->GetMuzzle(i, &psShip->pcType->msPrimary, &sMuzzle);
				pcMelee->Delta(&sFromMiddle, &msMiddle, &sMuzzle);
				MeleeSceneMatrix(&sWorld, &sFromMiddle, psShip->fHeading, 1.0f, psShip->fBeamLength);
				mpBeams->Place(&sWorld);
			}
		}
		apcShips[i]->End();
		apcFlames[i]->End();
	}
	mpBeams->End();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::PlaceShots(CMelee* pcMelee)
{
	SMeleeShot*		psShot;
	SFloat32Vec2	sFromMiddle;
	SFloat4x4		sWorld;
	size			i;

	mpBolts->Begin();
	mpSeekers->Begin();
	for (i = 0; i < pcMelee->NumShots(); i++)
	{
		psShot = pcMelee->GetShot(i);
		pcMelee->Delta(&sFromMiddle, &msMiddle, &psShot->sPosition);
		MeleeSceneMatrix(&sWorld, &sFromMiddle, psShot->fHeading, 1.0f, 1.0f);
		if (psShot->eKind == MW_Seeker)
		{
			mpSeekers->Place(&sWorld);
		}
		else
		{
			mpBolts->Place(&sWorld);
		}
	}
	mpBolts->End();
	mpSeekers->End();
}


//////////////////////////////////////////////////////////////////////////
//
// Each grows from part of its size to all of it over its life.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeScene::PlaceEffects(CMelee* pcMelee)
{
	SMeleeEffect*	psEffect;
	SFloat32Vec2	sFromMiddle;
	SFloat4x4		sWorld;
	float32			fGrown;
	size			i;

	mpHits->Begin();
	mpBursts->Begin();
	mpExplosions->Begin();
	for (i = 0; i < pcMelee->NumEffects(); i++)
	{
		psEffect = pcMelee->GetEffect(i);
		fGrown = (psEffect->fLife > 0.0f) ? psEffect->fAge / psEffect->fLife : 1.0f;
		pcMelee->Delta(&sFromMiddle, &msMiddle, &psEffect->sPosition);
		switch (psEffect->eKind)
		{
		case ME_Hit:
			MeleeSceneMatrix(&sWorld, &sFromMiddle, 0.0f, psEffect->fRadius * (0.4f + 0.6f * fGrown), 1.0f);
			mpHits->Place(&sWorld);
			break;
		case ME_Burst:
			MeleeSceneMatrix(&sWorld, &sFromMiddle, 0.0f, psEffect->fRadius * (0.1f + 0.9f * fGrown), 1.0f);
			mpBursts->Place(&sWorld);
			break;
		case ME_Explosion:
			MeleeSceneMatrix(&sWorld, &sFromMiddle, 0.0f, psEffect->fRadius * (0.25f + 0.75f * sqrtf(fGrown)), 1.0f);
			mpExplosions->Place(&sWorld);
			break;
		}
	}
	mpHits->End();
	mpBursts->End();
	mpExplosions->End();
}


//////////////////////////////////////////////////////////////////////////
//
// How many bolts or seekers are in the scene.
//
//////////////////////////////////////////////////////////////////////////
size CMeleeScene::NumShown(EMeleeWeapon eKind)
{
	if (eKind == MW_Bolt)
	{
		return mpBolts->NumShown();
	}
	if (eKind == MW_Seeker)
	{
		return mpSeekers->NumShown();
	}
	return 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeleeScene::NumShown(EMeleeEffect eKind)
{
	switch (eKind)
	{
	case ME_Hit:
		return mpHits->NumShown();
	case ME_Burst:
		return mpBursts->NumShown();
	case ME_Explosion:
		return mpExplosions->NumShown();
	}
	return 0;
}


Ptr<CScene> CMeleeScene::GetScene(void) const { return mpScene; }
SFloat32Vec2 CMeleeScene::GetMiddle(void) const { return msMiddle; }
float32 CMeleeScene::GetHalfAcross(void) const { return mfHalfAcross; }
float32 CMeleeScene::GetHalfUp(void) const { return mfHalfUp; }
size CMeleeScene::NumShipsShown(void) { return mpFirstShip->NumShown() + mpSecondShip->NumShown(); }
size CMeleeScene::NumFlamesShown(void) { return mpFirstFlame->NumShown() + mpSecondFlame->NumShown(); }
size CMeleeScene::NumBeamsShown(void) { return mpBeams->NumShown(); }

