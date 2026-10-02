//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by RGN contributors in 2026.
//
// This software is provided 'as-is', without any express or implied
// warranty.  In no event will the authors be held liable for any damages
// arising from the use of this software.
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 1. The origin of this software must not be misrepresented; you must not
//    claim that you wrote the original software. If you use this software
//    in a product, an acknowledgment in the product documentation would be
//    appreciated but is not required.
// 2. Altered source versions must be plainly marked as such, and must not be
//    misrepresented as being the original software.
// 3. This notice may not be removed or altered from any source distribution.
//
#include "ground_builder_allocation.h"

static void* rgnGroundBuildAllocDefault(size_t size, rgnGroundBuildAllocHint)
{
	return malloc(size);
}

static void rgnGroundBuildFreeDefault(void *ptr)
{
	free(ptr);
}

static rgnGroundBuildAllocFunc* sGroundBuildAllocFunc = rgnGroundBuildAllocDefault;
static rgnGroundBuildFreeFunc* sGroundBuildFreeFunc = rgnGroundBuildFreeDefault;

void rgnGroundBuildAllocSetCustom(rgnGroundBuildAllocFunc* allocFunc, rgnGroundBuildFreeFunc* freeFunc)
{
	sGroundBuildAllocFunc = allocFunc ? allocFunc : rgnGroundBuildAllocDefault;
	sGroundBuildFreeFunc = freeFunc ? freeFunc : rgnGroundBuildFreeDefault;
}

void* rgnGroundBuildAlloc(size_t size, rgnGroundBuildAllocHint hint)
{
	return sGroundBuildAllocFunc(size, hint);
}

void rgnGroundBuildFree(void* ptr)
{
	if (ptr != NULL)
	{
		sGroundBuildFreeFunc(ptr);
	}
}
