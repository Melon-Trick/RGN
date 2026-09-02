//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty. In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the restrictions in the original source distribution.
//
// Altered and maintained as part of the BeyondTheStars ground-navigation fork.
//
#ifndef BTS_GROUND_QUERY_MESH_CONNECTIVITY_H
#define BTS_GROUND_QUERY_MESH_CONNECTIVITY_H

bool btsGroundQueryOverlapSlabs(const float* firstMin, const float* firstMax,
					const float* secondMin, const float* secondMax,
					float horizontalTolerance, float verticalTolerance);

float btsGroundQueryGetSlabCoordinate(const float* vertex, int side);

bool btsGroundQueryCalculateSlabEndPoints(const float* firstVertex, const float* secondVertex,
							  float* minimum, float* maximum, int side);

#endif
