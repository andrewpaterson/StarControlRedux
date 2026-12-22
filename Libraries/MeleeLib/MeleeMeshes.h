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
#ifndef __MELEE_MESHES_H__
#define __MELEE_MESHES_H__
#include "SupportLib/MeshEditor.h"
#include "MeleeShipType.h"


#define MELEE_STAR_TILE		400.0f	//A tile of stars is this far across and up.
#define MELEE_STAR_COUNT	420


//The meshes a battle is drawn with, each made here rather than read from a file.  A scene is right handed with y up, and a
//battle is seen from above: a mesh faces along -z, its right is +x, and a battle's x and y are a scene's x and -z.
//
//A ship's mesh is about the ship's middle.  MeleeMeshOutline gives a ship type the outline of a mesh seen from above,
//which is then what things hit, so a ship collides as it looks whatever its mesh is.

Ptr<CMeshEditor>	MeleeMeshKestrel(void);
Ptr<CMeshEditor>	MeleeMeshKestrelFlame(void);
Ptr<CMeshEditor>	MeleeMeshBulwark(void);
Ptr<CMeshEditor>	MeleeMeshBulwarkFlame(void);
Ptr<CMeshEditor>	MeleeMeshBolt(void);
Ptr<CMeshEditor>	MeleeMeshSeeker(void);
Ptr<CMeshEditor>	MeleeMeshBeam(void);
Ptr<CMeshEditor>	MeleeMeshPlanet(float32 fRadius);
Ptr<CMeshEditor>	MeleeMeshHit(void);
Ptr<CMeshEditor>	MeleeMeshBurst(void);
Ptr<CMeshEditor>	MeleeMeshExplosion(void);
Ptr<CMeshEditor>	MeleeMeshStars(void);

bool				MeleeMeshOutline(Ptr<CMeshEditor> pEditor, CMeleeShipType* pcType);


#endif // __MELEE_MESHES_H__

