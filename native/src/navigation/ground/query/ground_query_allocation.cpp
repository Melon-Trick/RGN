//
// Copyright (c) 2009-2010 Mikko Mononen memon@inside.org
// Substantially modified by BeyondTheStars contributors in 2026.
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
#include <stdlib.h>
#include "ground_query_allocation.h"

static void *btsGroundQueryAllocDefault(size_t size, btsGroundQueryAllocHint)
{
	return malloc(size);
}

static void btsGroundQueryFreeDefault(void *ptr)
{
	free(ptr);
}

static btsGroundQueryAllocFunc* sAllocFunc = btsGroundQueryAllocDefault;
static btsGroundQueryFreeFunc* sFreeFunc = btsGroundQueryFreeDefault;

void btsGroundQueryAllocSetCustom(btsGroundQueryAllocFunc *allocFunc, btsGroundQueryFreeFunc *freeFunc)
{
	sAllocFunc = allocFunc ? allocFunc : btsGroundQueryAllocDefault;
	sFreeFunc = freeFunc ? freeFunc : btsGroundQueryFreeDefault;
}

void* btsGroundQueryAlloc(size_t size, btsGroundQueryAllocHint hint)
{
	return sAllocFunc(size, hint);
}

void btsGroundQueryFree(void* ptr)
{
	if (ptr)
		sFreeFunc(ptr);
}
