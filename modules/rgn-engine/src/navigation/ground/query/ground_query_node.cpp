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
#include "ground_query_node.h"
#include "ground_query_allocation.h"
#include "ground_query_assertions.h"
#include "ground_query_common.h"
#include "ground_query_mesh.h"
#include <string.h>

namespace
{
#ifdef RGN_GROUND_QUERY_POLYREF64
// From Thomas Wang, https://gist.github.com/badboy/6267743
inline unsigned int rgnGroundQueryHashRef(rgnGroundQueryPolyRef a)
{
	a = (~a) + (a << 18); // a = (a << 18) - a - 1;
	a = a ^ (a >> 31);
	a = a * 21; // a = (a + (a << 2)) + (a << 4);
	a = a ^ (a >> 11);
	a = a + (a << 6);
	a = a ^ (a >> 22);
	return static_cast<unsigned int>(a);
}
#else
inline unsigned int rgnGroundQueryHashRef(rgnGroundQueryPolyRef a)
{
	a += ~(a<<15);
	a ^=  (a>>10);
	a +=  (a<<3);
	a ^=  (a>>6);
	a += ~(a<<11);
	a ^=  (a>>16);
	return static_cast<unsigned int>(a);
}
#endif
}

//////////////////////////////////////////////////////////////////////////////////////////
rgnGroundQueryNodePool::rgnGroundQueryNodePool(int maxNodes, int hashSize) :
	m_nodes(nullptr),
	m_first(nullptr),
	m_next(nullptr),
	m_maxNodes(maxNodes),
	m_hashSize(hashSize),
	m_nodeCount(0)
{
	rgnGroundQueryAssert(rgnGroundQueryNextPow2(static_cast<unsigned int>(m_hashSize))
		== static_cast<unsigned int>(m_hashSize));
	// pidx is special as 0 means "none" and 1 is the first node. For that reason
	// we have 1 fewer nodes available than the number of values it can contain.
	rgnGroundQueryAssert(m_maxNodes > 0 && m_maxNodes <= RGN_GROUND_QUERY_NULL_IDX && m_maxNodes <= (1 << RGN_GROUND_QUERY_NODE_PARENT_BITS) - 1);

	m_nodes = static_cast<rgnGroundQueryNode*>(rgnGroundQueryAlloc(
		sizeof(rgnGroundQueryNode) * static_cast<size_t>(m_maxNodes), RGN_GROUND_QUERY_ALLOC_PERM));
	m_next = static_cast<rgnGroundQueryNodeIndex*>(rgnGroundQueryAlloc(
		sizeof(rgnGroundQueryNodeIndex) * static_cast<size_t>(m_maxNodes), RGN_GROUND_QUERY_ALLOC_PERM));
	m_first = static_cast<rgnGroundQueryNodeIndex*>(rgnGroundQueryAlloc(
		sizeof(rgnGroundQueryNodeIndex) * static_cast<size_t>(hashSize), RGN_GROUND_QUERY_ALLOC_PERM));

	if (valid())
	{
		memset(m_first, 0xff, sizeof(rgnGroundQueryNodeIndex) * static_cast<size_t>(m_hashSize));
		memset(m_next, 0xff, sizeof(rgnGroundQueryNodeIndex) * static_cast<size_t>(m_maxNodes));
	}
}

rgnGroundQueryNodePool::~rgnGroundQueryNodePool()
{
	rgnGroundQueryFree(m_nodes);
	rgnGroundQueryFree(m_next);
	rgnGroundQueryFree(m_first);
}

void rgnGroundQueryNodePool::clear()
{
	rgnGroundQueryAssert(valid());
	memset(m_first, 0xff, sizeof(rgnGroundQueryNodeIndex) * static_cast<size_t>(m_hashSize));
	m_nodeCount = 0;
}

unsigned int rgnGroundQueryNodePool::findNodes(rgnGroundQueryPolyRef id, rgnGroundQueryNode** nodes, const int maxNodes)
{
	unsigned int n = 0;
	const unsigned int bucket = rgnGroundQueryHashRef(id)
		& static_cast<unsigned int>(m_hashSize - 1);
	rgnGroundQueryNodeIndex i = m_first[bucket];
	while (i != RGN_GROUND_QUERY_NULL_IDX)
	{
		if (m_nodes[i].id == id)
		{
			if (n >= static_cast<unsigned int>(maxNodes))
				return n;
			nodes[n++] = &m_nodes[i];
		}
		i = m_next[i];
	}

	return n;
}

rgnGroundQueryNode* rgnGroundQueryNodePool::findNode(rgnGroundQueryPolyRef id, unsigned char state)
{
	if (state >= RGN_GROUND_QUERY_MAX_STATES_PER_NODE)
		return nullptr;
	const unsigned int bucket = rgnGroundQueryHashRef(id)
		& static_cast<unsigned int>(m_hashSize - 1);
	rgnGroundQueryNodeIndex i = m_first[bucket];
	while (i != RGN_GROUND_QUERY_NULL_IDX)
	{
		if (m_nodes[i].id == id && m_nodes[i].state == state)
			return &m_nodes[i];
		i = m_next[i];
	}
	return nullptr;
}

rgnGroundQueryNode* rgnGroundQueryNodePool::getNode(rgnGroundQueryPolyRef id, unsigned char state)
{
	if (state >= RGN_GROUND_QUERY_MAX_STATES_PER_NODE)
		return nullptr;
	const unsigned int bucket = rgnGroundQueryHashRef(id)
		& static_cast<unsigned int>(m_hashSize - 1);
	rgnGroundQueryNodeIndex i = m_first[bucket];
	rgnGroundQueryNode* node = nullptr;
	while (i != RGN_GROUND_QUERY_NULL_IDX)
	{
		if (m_nodes[i].id == id && m_nodes[i].state == state)
			return &m_nodes[i];
		i = m_next[i];
	}

	if (m_nodeCount >= m_maxNodes)
		return nullptr;

	i = static_cast<rgnGroundQueryNodeIndex>(m_nodeCount);
	m_nodeCount++;

	// Init node
	node = &m_nodes[i];
	node->setParentIndex(0);
	node->cost = 0.0f;
	node->total = 0.0f;
	node->id = id;
	node->state = static_cast<unsigned int>(state) & 0x03u;
	node->setFlags(0);

	m_next[i] = m_first[bucket];
	m_first[bucket] = i;

	return node;
}


//////////////////////////////////////////////////////////////////////////////////////////
rgnGroundQueryNodeQueue::rgnGroundQueryNodeQueue(int n) :
	m_heap(nullptr),
	m_capacity(n),
	m_size(0)
{
	rgnGroundQueryAssert(m_capacity > 0);

	m_heap = static_cast<rgnGroundQueryNode**>(rgnGroundQueryAlloc(
		sizeof(rgnGroundQueryNode*) * static_cast<size_t>(m_capacity + 1),
		RGN_GROUND_QUERY_ALLOC_PERM));
}

rgnGroundQueryNodeQueue::~rgnGroundQueryNodeQueue()
{
	rgnGroundQueryFree(static_cast<void*>(m_heap));
}

void rgnGroundQueryNodeQueue::bubbleUp(int i, rgnGroundQueryNode* node)
{
	int parent = (i-1)/2;
	// note: (index > 0) means there is a parent
	while ((i > 0) && (m_heap[parent]->total > node->total))
	{
		m_heap[i] = m_heap[parent];
		i = parent;
		parent = (i-1)/2;
	}
	m_heap[i] = node;
}

void rgnGroundQueryNodeQueue::trickleDown(int i, rgnGroundQueryNode* node)
{
	int child = (i*2)+1;
	while (child < m_size)
	{
		if (((child+1) < m_size) &&
			(m_heap[child]->total > m_heap[child+1]->total))
		{
			child++;
		}
		m_heap[i] = m_heap[child];
		i = child;
		child = (i*2)+1;
	}
	bubbleUp(i, node);
}
