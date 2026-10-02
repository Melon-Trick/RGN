//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the restrictions in the original source distribution.
//
// Altered and maintained as part of the RGN ground-navigation fork.
//
#ifndef RGN_GROUND_QUERY_MESH_CONNECTIVITY_H
#define RGN_GROUND_QUERY_MESH_CONNECTIVITY_H

bool rgnGroundQueryOverlapSlabs(const float* firstMin, const float* firstMax,
					const float* secondMin, const float* secondMax,
					float horizontalTolerance, float verticalTolerance);

float rgnGroundQueryGetSlabCoordinate(const float* vertex, int side);

bool rgnGroundQueryCalculateSlabEndPoints(const float* firstVertex, const float* secondVertex,
							  float* minimum, float* maximum, int side);

#endif
