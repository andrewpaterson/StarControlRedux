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
#include <stdlib.h>
#include "BaseLib/FileUtil.h"
#include "BaseLib/Logger.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/TypeNames.h"
#include "BaseLib/TypeConverter.h"
#include "BaseLib/GlobalMemory.h"
#include "BaseLib/GlobalDataTypesIO.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/Objects.h"
#include "SupportLib/PNGWriter.h"
#include "SupportLib/TrueTypeFontFactory.h"
#include "WindowLib/Canvas.h"
#include "WindowLib/ClearCanvasDraw.h"
#include "WindowLib/JewelTheme.h"
#include "MeleeTick.h"
#include "MeleeApp.h"


#define MELEE_KEYS_TEXT						"First ship: A D turn, W thrust, Space S fire.   Second: cursor keys, down and / fire.   1, 2: the computer flies it.   Enter: start again.   V: drawn by "
#define MELEE_APP_GAP						"  "
#define MELEE_APP_WIDE_GAP					"        "


//////////////////////////////////////////////////////////////////////////
//
// Before it is set up.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::Init(void)
{
	PreInit();

	mbValid = false;
	mbInputs = false;
	mbExit = false;
	mbSnapshot = false;
	mbSnapshotExit = false;
	mbDemo = false;
	mbVulkan = true;
	mszSnapshot.Init();
	miSnapshotTicks = -1;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
// The class's comment says what they are.  One it doesn't have, or that
// has no value after it, does nothing.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::ReadArguments(int argc, char* argv[])
{
	int32	iTicks;
	int		i;

	iTicks = 0;
	for (i = 1; i < argc; i++)
	{
		if (StringCompare(argv[i], MELEE_ARGUMENT_EXIT) == 0)
		{
			mbSnapshotExit = true;
		}
		else if (StringCompare(argv[i], MELEE_ARGUMENT_DEMO) == 0)
		{
			mbDemo = true;
		}
		else if (StringCompare(argv[i], MELEE_ARGUMENT_NO_VULKAN) == 0)
		{
			mbVulkan = false;
		}
		else if (i + 1 < argc)
		{
			if (StringCompare(argv[i], MELEE_ARGUMENT_SNAPSHOT) == 0)
			{
				mszSnapshot.Set(argv[i + 1]);
				mbSnapshot = true;
			}
			else if (StringCompare(argv[i], MELEE_ARGUMENT_SNAPSHOT_SECONDS) == 0)
			{
				iTicks = (int32)(atof(argv[i + 1]) / MELEE_APP_SNAPSHOT_STEP);
			}
		}
	}
	if (mbSnapshot)
	{
		miSnapshotTicks = (iTicks > MELEE_APP_SNAPSHOT_TICKS) ? iTicks : MELEE_APP_SNAPSHOT_TICKS;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The window, the battle in it and its input.  The devices are described
// by the XML in szInputDirectory; pcNativeInput (the platform's keyboard
// and mouse) is added to them.  Run fails if anything here did.  Call it
// once the app is in the root, so that what is made here is built under
// the root rather than as an unrooted graph.
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeApp::Setup(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	Ptr<CFont>				pWhite;
	Ptr<CClearCanvasDraw>	pBackground;

	ReadArguments(argc, argv);
	pBackground = OTMalloc<CClearCanvasDraw>(0);  //Coloured once there is a theme.
	mpWindow = OTMalloc<CWindow>("Melee", pcNativeFactory, OTMalloc<CMeleeTick>(this), pBackground, CFT_RGBX, CCO_BGR, CRGB_24bit, ARGB_8bit);
	mpWindow->SetContinuous(true);

	//The font is white and coloured as it is drawn.
	pWhite = ReadTrueTypeFont("Resources/InterVariable.ttf", "Inter 13px", 13.0f, mpWindow->GetColourOrder());
	mbValid = pWhite.IsNotNull();
	if (mbValid)
	{
		mpFontColours = OTMalloc<CFontColours>(pWhite);
		mpTheme = CJewelTheme::CreateDarkTheme(mpWindow, mpFontColours);
		pBackground->SetColour(mpTheme->GetColour(TC_Panel));

		mpView = OTMalloc<CMeleeView>(mpWindow, mpTheme, mbVulkan);
		if (mbDemo)
		{
			mpView->GetGame()->SetComputer(0, true);
			mpView->GetGame()->SetComputer(1, true);
		}
		MakeBars();
		mpStatus = OTMalloc<CLabel>(mpWindow, mpFontColours->GetFont(mpTheme->GetColour(TC_Icon)), "");

		mpMain = OTMalloc<CGridContainer>(mpWindow);
		mpMain->AddComponent(mpBars, 0, 0, 1, 1, 1, 0);
		mpMain->AddComponent(mpView, 0, 1, 1, 1, 1, 1);
		mpMain->AddComponent(mpStatus, 0, 2, 1, 1, 1, 0);
		mpWindow->SetContainer(mpMain);
		ShowMelee();

		mpInput = OTMalloc<CInput>((CNativeInput*)NULL);
		mbValid = mpInput->Read((char*)szInputDirectory);
		mpInput->AddNativeInput(pcNativeInput);
		mpInputSource = OTMalloc<CWindowInputSource>(mpInput);
		mcComponentInput.Init(&mpInputSource, &mpWindow);
		mbInputs = true;
		mcComponentInput.AddKeyboards();
		mcComponentInput.AddMice();
		mpWindow->SetComponentInput(&mcComponentInput);

		mpWindow->SetWindowSize(1280, 800);
		mpView->FocusView();
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// Along the top: for each ship its name and who flies it, then its hull
// and its energy, the hull's bar twice the energy's, with gaps between
// them that are labels of spaces.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::MakeBars(void)
{
	Ptr<CFont>	pFont;
	ARGB32		sTrack;
	ARGB32		sHull;
	ARGB32		sEnergy;

	pFont = mpFontColours->GetFont(mpTheme->GetColour(TC_Text));
	sTrack = mpTheme->GetColour(TC_Editor);
	sHull = mpTheme->GetColour(TC_Success);
	sEnergy = mpTheme->GetColour(TC_Accent);

	mpFirstName = OTMalloc<CLabel>(mpWindow, pFont, "");
	mpFirstHull = OTMalloc<CProgressBar>(mpWindow, sTrack, sHull, MELEE_APP_BAR_HEIGHT);
	mpFirstEnergy = OTMalloc<CProgressBar>(mpWindow, sTrack, sEnergy, MELEE_APP_BAR_HEIGHT);
	mpSecondName = OTMalloc<CLabel>(mpWindow, pFont, "");
	mpSecondHull = OTMalloc<CProgressBar>(mpWindow, sTrack, sHull, MELEE_APP_BAR_HEIGHT);
	mpSecondEnergy = OTMalloc<CProgressBar>(mpWindow, sTrack, sEnergy, MELEE_APP_BAR_HEIGHT);

	mpFirstHull->SetAlignment(CSH_Stretch, CSV_Center);
	mpFirstEnergy->SetAlignment(CSH_Stretch, CSV_Center);
	mpSecondHull->SetAlignment(CSH_Stretch, CSV_Center);
	mpSecondEnergy->SetAlignment(CSH_Stretch, CSV_Center);

	mpBars = OTMalloc<CGridContainer>(mpWindow);
	mpBars->SetAlignment(CSH_Stretch, CSV_Stretch);
	mpBars->SetInsets(4, 8, 4, 8);
	mpBars->AddComponent(mpFirstName, 0, 0, 1, 1, 0, 0);
	mpBars->AddComponent(mpFirstHull, 1, 0, 1, 1, 2, 0);
	mpBars->AddComponent(OTMalloc<CLabel>(mpWindow, pFont, MELEE_APP_GAP), 2, 0, 1, 1, 0, 0);
	mpBars->AddComponent(mpFirstEnergy, 3, 0, 1, 1, 1, 0);
	mpBars->AddComponent(OTMalloc<CLabel>(mpWindow, pFont, MELEE_APP_WIDE_GAP), 4, 0, 1, 1, 0, 0);
	mpBars->AddComponent(mpSecondName, 5, 0, 1, 1, 0, 0);
	mpBars->AddComponent(mpSecondHull, 6, 0, 1, 1, 2, 0);
	mpBars->AddComponent(OTMalloc<CLabel>(mpWindow, pFont, MELEE_APP_GAP), 7, 0, 1, 1, 0, 0);
	mpBars->AddComponent(mpSecondEnergy, 8, 0, 1, 1, 1, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::Class(void)
{
	M_Pointer(mpWindow);
	M_Pointer(mpFontColours);
	M_Pointer(mpTheme);
	M_Pointer(mpMain);
	M_Pointer(mpBars);
	M_Pointer(mpView);
	M_Pointer(mpFirstName);
	M_Pointer(mpFirstHull);
	M_Pointer(mpFirstEnergy);
	M_Pointer(mpSecondName);
	M_Pointer(mpSecondHull);
	M_Pointer(mpSecondEnergy);
	M_Pointer(mpStatus);
	M_Pointer(mpInput);
	M_Pointer(mpInputSource);
	U_Data(CComponentInput, mcComponentInput);
	U_Bool(mbValid);
	U_Bool(mbInputs);
	U_Bool(mbExit);
	U_Bool(mbSnapshot);
	U_Bool(mbSnapshotExit);
	U_Bool(mbDemo);
	U_Bool(mbVulkan);
	U_String(mszSnapshot);
	U_Int32(miSnapshotTicks);
}


//////////////////////////////////////////////////////////////////////////
//
// Only this object's own members: the window and the input may already
// be freed.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::Free(void)
{
	if (mbInputs)
	{
		mcComponentInput.Kill();
	}
	mszSnapshot.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeApp::Save(CObjectWriter* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeApp::Load(CObjectReader* pcFile)
{
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Runs the window until it is closed (if Setup worked), then takes the
// component input out of the window.
//
//////////////////////////////////////////////////////////////////////////
bool CMeleeApp::Run(void)
{
	if (mbValid)
	{
		mpWindow->Show();
	}

	if (mbInputs)
	{
		mpWindow->SetComponentInput(NULL);
	}
	return mbValid;
}


//////////////////////////////////////////////////////////////////////////
//
// The window's tick: the battle is moved on by the time that's passed,
// or by a fixed step while a snapshot is waited for, and the bars and
// the status say how it stands.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::Tick(Ptr<CWindow> pWindow)
{
	if (mbSnapshot)
	{
		mpView->AdvanceBy(MELEE_APP_SNAPSHOT_STEP);
	}
	else
	{
		mpView->Advance();
	}
	ShowMelee();

	if (miSnapshotTicks >= 0)
	{
		Snapshot(pWindow);
	}
	if (mbExit)
	{
		pWindow->Stop();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bars and the labels as the battle now is.  The status says what
// the keys are and what's drawing it, that it's waiting for a key or
// paused when it is, and once it's over who won.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::ShowMelee(void)
{
	CMelee*		pcMelee;
	CChars		szStatus;
	int32		iWinner;

	ShowShip(0, mpFirstName, mpFirstHull, mpFirstEnergy);
	ShowShip(1, mpSecondName, mpSecondHull, mpSecondEnergy);

	pcMelee = mpView->GetGame()->GetMelee();
	iWinner = pcMelee->GetWinner();
	szStatus.Init();
	if (mpView->IsPaused())
	{
		szStatus.Append("Paused: click the window to play.");
	}
	else if (iWinner == MELEE_NO_SHIP)
	{
		if (mpView->GetGame()->IsWaiting())
		{
			szStatus.Append("Press a key to begin.   ");
		}
		szStatus.Append(MELEE_KEYS_TEXT);
		szStatus.Append(mpView->GetDraw()->IsVulkan() ? "Vulkan." : "the rasteriser.");
	}
	else if (iWinner == MELEE_DRAWN)
	{
		szStatus.Append("Both ships are destroyed.");
	}
	else
	{
		szStatus.Append("The ");
		szStatus.Append(pcMelee->GetShip(iWinner)->pcType->mszName.Text());
		szStatus.Append(" wins.");
	}
	if ((iWinner != MELEE_NO_SHIP) && !mpView->IsPaused())
	{
		szStatus.Append("   Enter starts again.");
	}
	SetLabel(mpStatus, szStatus.Text());
	szStatus.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::ShowShip(int32 iShip, Ptr<CLabel> pName, Ptr<CProgressBar> pHull, Ptr<CProgressBar> pEnergy)
{
	Ptr<CMeleeGame>		pGame;
	SMeleeShip*			psShip;
	CChars				szName;

	pGame = mpView->GetGame();
	psShip = pGame->GetMelee()->GetShip(iShip);

	szName.Init(psShip->pcType->mszName.Text());
	szName.Append(pGame->IsComputer(iShip) ? " (computer)  " : " (player)  ");
	SetLabel(pName, szName.Text());
	szName.Kill();

	pHull->SetFraction(psShip->fHull / psShip->pcType->mfHull);
	pEnergy->SetFraction(psShip->fEnergy / psShip->pcType->mfEnergy);
}


//////////////////////////////////////////////////////////////////////////
//
// Only when it says something else, so nothing is laid out again for a
// label that hasn't changed.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::SetLabel(Ptr<CLabel> pLabel, const char* szText)
{
	if (StringCompare(pLabel->GetText(), szText) != 0)
	{
		pLabel->SetText(szText);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Counts the ticks down, then saves the window as --snapshot's file.
// With --exit the window then closes.
//
//////////////////////////////////////////////////////////////////////////
void CMeleeApp::Snapshot(Ptr<CWindow> pWindow)
{
	CFileUtil		cFileUtil;

	if (miSnapshotTicks == 0)
	{
		cFileUtil.TouchDir(mszSnapshot.Text(), true);
		SavePNG(pWindow->GetCanvas()->ReadPixels(), mszSnapshot.Text());
		mbExit = mbExit || mbSnapshotExit;
	}
	miSnapshotTicks--;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void InitMeleeGlobals(void)
{
	gcLogger.Init();
	TypesInit();
	TypeConverterInit();
	MemoryInit();
	DataIOInit();
	ObjectsInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void KillMeleeGlobals(void)
{
	ObjectsFlush();
	ObjectsKill();
	DataIOKill();
	MemoryKill();
	TypeConverterKill();
	TypesKill();
	gcLogger.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The app (its window and input) is held by the root while it runs on
// the host's window factory and input.  szInputDirectory has
// WinInputLib's XML device descriptions.
//
//////////////////////////////////////////////////////////////////////////
bool RunMeleeApp(CNativeWindowFactory* pcNativeFactory, CNativeInput* pcNativeInput, const char* szInputDirectory, int argc, char* argv[])
{
	Ptr<CMeleeApp>	pApp;
	bool			bResult;

	//Validating every object each time one changes is too slow for the text's glyphs.  They are validated once at the end.
	gcObjects.DisableValidation();

	pApp = OTMalloc<CMeleeApp>();
	ORoot()->Add(pApp);
	bResult = pApp->Setup(pcNativeFactory, pcNativeInput, szInputDirectory, argc, argv);
	bResult = bResult && pApp->Run();
	ORoot()->Remove(pApp);
	pApp = NULL;

	gcObjects.EnableValidation();
	gcObjects.ValidateObjectsConsistency();
	return bResult;
}

