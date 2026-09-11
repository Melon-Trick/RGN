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
#ifndef BTS_GROUND_QUERY_STATUS_H
#define BTS_GROUND_QUERY_STATUS_H

typedef unsigned int btsGroundQueryStatus;

// High level status.
static const unsigned int BTS_GROUND_QUERY_FAILURE = 1U << 31U;			// Operation failed.
static const unsigned int BTS_GROUND_QUERY_SUCCESS = 1U << 30U;			// Operation succeed.
static const unsigned int BTS_GROUND_QUERY_IN_PROGRESS = 1U << 29U;		// Operation still in progress.

// Detail information for status.
static const unsigned int BTS_GROUND_QUERY_STATUS_DETAIL_MASK = 0x0ffffff;
static const unsigned int BTS_GROUND_QUERY_WRONG_MAGIC = 1U << 0U;		// Input data is not recognized.
static const unsigned int BTS_GROUND_QUERY_WRONG_VERSION = 1U << 1U;	// Input data is in wrong version.
static const unsigned int BTS_GROUND_QUERY_OUT_OF_MEMORY = 1U << 2U;	// Operation ran out of memory.
static const unsigned int BTS_GROUND_QUERY_INVALID_PARAM = 1U << 3U;	// An input parameter was invalid.
static const unsigned int BTS_GROUND_QUERY_BUFFER_TOO_SMALL = 1U << 4U;	// Result buffer for the query was too small to store all results.
static const unsigned int BTS_GROUND_QUERY_OUT_OF_NODES = 1U << 5U;		// Query ran out of nodes during search.
static const unsigned int BTS_GROUND_QUERY_PARTIAL_RESULT = 1U << 6U;	// Query did not reach the end location, returning best guess.
static const unsigned int BTS_GROUND_QUERY_ALREADY_OCCUPIED = 1U << 7U;	// A tile has already been assigned to the given x,y coordinate
static const unsigned int BTS_GROUND_QUERY_QUERY_ABORTED = 1U << 8U;		// The host requested that the active query stop.


// Returns true of status is success.
inline bool btsGroundQueryStatusSucceed(btsGroundQueryStatus status)
{
	return (status & BTS_GROUND_QUERY_SUCCESS) != 0;
}

// Returns true of status is failure.
inline bool btsGroundQueryStatusFailed(btsGroundQueryStatus status)
{
	return (status & BTS_GROUND_QUERY_FAILURE) != 0;
}

// Returns true of status is in progress.
inline bool btsGroundQueryStatusInProgress(btsGroundQueryStatus status)
{
	return (status & BTS_GROUND_QUERY_IN_PROGRESS) != 0;
}

// Returns true if specific detail is set.
inline bool btsGroundQueryStatusDetail(btsGroundQueryStatus status, unsigned int detail)
{
	return (status & detail) != 0;
}

#endif // BTS_GROUND_QUERY_STATUS_H
