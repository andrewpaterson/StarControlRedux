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
#ifndef __MELEE_GEOMETRY_H__
#define __MELEE_GEOMETRY_H__
#include "BaseLib/Float32Vec2.h"


#define MELEE_PI		3.14159265358979f
#define MELEE_TWO_PI	6.28318530717959f


//Geometry in the plane a battle is fought in: x is to the right of the screen and y up it.  A heading is in radians, 0
//facing up the screen (+y) and growing clockwise, so turning right adds to it.
//
//A convex outline is its corners in order, anticlockwise, and what collides with a ship collides with its outline.

void	MeleeForward(SFloat32Vec2* psDest, float32 fHeading);
void	MeleeRight(SFloat32Vec2* psDest, float32 fHeading);
float32	MeleeHeading(const SFloat32Vec2* psDirection);
float32	MeleeWrapAngle(float32 fAngle);
float32	MeleeAngleBetween(float32 fFrom, float32 fTo);
float32	MeleeWrap(float32 fValue, float32 fSize);
float32	MeleeWrapDelta(float32 fDelta, float32 fSize);

size	MeleeConvexHull(SFloat32Vec2* asDest, SFloat32Vec2* asPoints, size uiNumPoints);
float32	MeleeConvexRadius(const SFloat32Vec2* asCorners, size uiNumCorners);
void	MeleeConvexPlace(SFloat32Vec2* asDest, const SFloat32Vec2* asCorners, size uiNumCorners, const SFloat32Vec2* psPosition, float32 fHeading);
float32	MeleeConvexDistance(const SFloat32Vec2* asCorners, size uiNumCorners, const SFloat32Vec2* psPoint);
bool	MeleeConvexSegment(const SFloat32Vec2* asCorners, size uiNumCorners, const SFloat32Vec2* psStart, const SFloat32Vec2* psEnd, float32* pfEnter);
bool	MeleeConvexOverlap(const SFloat32Vec2* asA, size uiNumA, const SFloat32Vec2* asB, size uiNumB, SFloat32Vec2* psPush);
bool	MeleeCircleSegment(const SFloat32Vec2* psCentre, float32 fRadius, const SFloat32Vec2* psStart, const SFloat32Vec2* psEnd, float32* pfEnter);


#endif // __MELEE_GEOMETRY_H__

