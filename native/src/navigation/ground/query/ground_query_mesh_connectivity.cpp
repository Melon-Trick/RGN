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
#include "ground_query_mesh_connectivity.h"

#include "ground_query_common.h"

bool btsGroundQueryOverlapSlabs(const float* firstMin, const float* firstMax,
					const float* secondMin, const float* secondMax,
					const float horizontalTolerance, const float verticalTolerance)
{
	const float minimumX = btsGroundQueryMax(firstMin[0] + horizontalTolerance, secondMin[0] + horizontalTolerance);
	const float maximumX = btsGroundQueryMin(firstMax[0] - horizontalTolerance, secondMax[0] - horizontalTolerance);
	if (minimumX > maximumX)
		return false;

	const float firstSlope = (firstMax[1] - firstMin[1]) / (firstMax[0] - firstMin[0]);
	const float firstIntercept = firstMin[1] - firstSlope * firstMin[0];
	const float secondSlope = (secondMax[1] - secondMin[1]) / (secondMax[0] - secondMin[0]);
	const float secondIntercept = secondMin[1] - secondSlope * secondMin[0];
	const float minimumDifference = secondSlope * minimumX + secondIntercept - (firstSlope * minimumX + firstIntercept);
	const float maximumDifference = secondSlope * maximumX + secondIntercept - (firstSlope * maximumX + firstIntercept);

	if (minimumDifference * maximumDifference < 0)
		return true;

	const float threshold = btsGroundQuerySqr(verticalTolerance * 2);
	return minimumDifference * minimumDifference <= threshold || maximumDifference * maximumDifference <= threshold;
}

float btsGroundQueryGetSlabCoordinate(const float* vertex, const int side)
{
	if (side == 0 || side == 4)
		return vertex[0];
	if (side == 2 || side == 6)
		return vertex[2];
	return 0;
}

bool btsGroundQueryCalculateSlabEndPoints(const float* firstVertex, const float* secondVertex,
							  float* minimum, float* maximum, const int side)
{
	int horizontalAxis = -1;
	if (side == 0 || side == 4)
		horizontalAxis = 2;
	else if (side == 2 || side == 6)
		horizontalAxis = 0;
	else
		return false;

	const float* lower = firstVertex[horizontalAxis] < secondVertex[horizontalAxis] ? firstVertex : secondVertex;
	const float* upper = lower == firstVertex ? secondVertex : firstVertex;
	minimum[0] = lower[horizontalAxis];
	minimum[1] = lower[1];
	maximum[0] = upper[horizontalAxis];
	maximum[1] = upper[1];
	return true;
}
