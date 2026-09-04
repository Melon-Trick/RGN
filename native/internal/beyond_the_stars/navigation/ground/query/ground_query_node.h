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
#ifndef BTS_GROUND_QUERY_NODE_H
#define BTS_GROUND_QUERY_NODE_H

#include "ground_query_mesh.h"

enum btsGroundQueryNodeFlags : unsigned int
{
	BTS_GROUND_QUERY_NODE_OPEN = 0x01,
	BTS_GROUND_QUERY_NODE_CLOSED = 0x02,
	BTS_GROUND_QUERY_NODE_PARENT_DETACHED = 0x04 // parent of the node is not adjacent. Found using raycast.
};

typedef unsigned short btsGroundQueryNodeIndex;
static constexpr btsGroundQueryNodeIndex BTS_GROUND_QUERY_NULL_IDX =
	static_cast<btsGroundQueryNodeIndex>(~0u);

static constexpr int BTS_GROUND_QUERY_NODE_PARENT_BITS = 24;
static constexpr int BTS_GROUND_QUERY_NODE_STATE_BITS = 2;
static constexpr int BTS_GROUND_QUERY_NODE_FLAG_BITS = 3;
struct btsGroundQueryNode
{
	float pos[3];								///< Position of the node.
	float cost;									///< Cost from previous node to current node.
	float total;								///< Cost up to the node.
	unsigned int pidx : BTS_GROUND_QUERY_NODE_PARENT_BITS;	///< Index to parent node.
	unsigned int state : BTS_GROUND_QUERY_NODE_STATE_BITS;	///< extra state information. A polyRef can have multiple nodes with different extra info. see BTS_GROUND_QUERY_MAX_STATES_PER_NODE
	unsigned int flags : BTS_GROUND_QUERY_NODE_FLAG_BITS;	///< Node flags. A combination of btsGroundQueryNodeFlags.
	btsGroundQueryPolyRef id;								///< Polygon ref the node corresponds to.

	/// Stores a pool-owned parent index without leaking bitfield conversions into query kernels.
	void setParentIndex(const unsigned int index)
	{
		constexpr unsigned int mask = (1u << BTS_GROUND_QUERY_NODE_PARENT_BITS) - 1u;
		pidx = index & mask;
	}

	/// Replaces all node state flags, constrained to the serialized bitfield width.
	void setFlags(const unsigned int value)
	{
		constexpr unsigned int mask = (1u << BTS_GROUND_QUERY_NODE_FLAG_BITS) - 1u;
		flags = value & mask;
	}

	/// Adds one or more node state flags.
	void addFlags(const unsigned int value) { setFlags(flags | value); }

	/// Removes one or more node state flags.
	void clearFlags(const unsigned int value)
	{
		constexpr unsigned int mask = (1u << BTS_GROUND_QUERY_NODE_FLAG_BITS) - 1u;
		setFlags(flags & (mask ^ (value & mask)));
	}
};

static constexpr int BTS_GROUND_QUERY_MAX_STATES_PER_NODE = 1 << BTS_GROUND_QUERY_NODE_STATE_BITS;	// number of extra states per node. See btsGroundQueryNode::state

class btsGroundQueryNodePool
{
public:
	btsGroundQueryNodePool(int maxNodes, int hashSize);
	~btsGroundQueryNodePool();
	void clear();

	// Get a btsGroundQueryNode by ref and extra state information. If there is none then - allocate
	// There can be more than one node for the same polyRef but with different extra state information
	btsGroundQueryNode* getNode(btsGroundQueryPolyRef id, unsigned char state=0);
	btsGroundQueryNode* findNode(btsGroundQueryPolyRef id, unsigned char state);
	unsigned int findNodes(btsGroundQueryPolyRef id, btsGroundQueryNode** nodes, const int maxNodes);

	inline unsigned int getNodeIdx(const btsGroundQueryNode* node) const
	{
		if (!node) return 0;
		return static_cast<unsigned int>(node - m_nodes) + 1u;
	}

	inline btsGroundQueryNode* getNodeAtIdx(unsigned int idx)
	{
		if (!idx) return nullptr;
		return &m_nodes[idx - 1];
	}

	inline const btsGroundQueryNode* getNodeAtIdx(unsigned int idx) const
	{
		if (!idx) return nullptr;
		return &m_nodes[idx - 1];
	}

	inline btsGroundQueryPolyRef getNodeRefAtIdx(const unsigned int idx) const
	{
		const btsGroundQueryNode* node = getNodeAtIdx(idx);
		return node != nullptr ? node->id : 0;
	}
	
	inline int getMemUsed() const
	{
		return sizeof(*this) +
			sizeof(btsGroundQueryNode)*m_maxNodes +
			sizeof(btsGroundQueryNodeIndex)*m_maxNodes +
			sizeof(btsGroundQueryNodeIndex)*m_hashSize;
	}
	
	inline int getMaxNodes() const { return m_maxNodes; }
	inline bool valid() const { return m_nodes && m_first && m_next; }
	
	inline int getHashSize() const { return m_hashSize; }
	inline btsGroundQueryNodeIndex getFirst(int bucket) const { return m_first[bucket]; }
	inline btsGroundQueryNodeIndex getNext(int i) const { return m_next[i]; }
	inline int getNodeCount() const { return m_nodeCount; }
	
private:
	// Explicitly disabled copy constructor and copy assignment operator.
	btsGroundQueryNodePool(const btsGroundQueryNodePool&) = delete;
	btsGroundQueryNodePool& operator=(const btsGroundQueryNodePool&) = delete;
	
	btsGroundQueryNode* m_nodes;
	btsGroundQueryNodeIndex* m_first;
	btsGroundQueryNodeIndex* m_next;
	const int m_maxNodes;
	const int m_hashSize;
	int m_nodeCount;
};

class btsGroundQueryNodeQueue
{
public:
	btsGroundQueryNodeQueue(int n);
	~btsGroundQueryNodeQueue();
	
	inline void clear() { m_size = 0; }
	
	inline btsGroundQueryNode* top() { return m_heap[0]; }
	
	inline btsGroundQueryNode* pop()
	{
		btsGroundQueryNode* result = m_heap[0];
		m_size--;
		trickleDown(0, m_heap[m_size]);
		return result;
	}
	
	inline void push(btsGroundQueryNode* node)
	{
		m_size++;
		bubbleUp(m_size-1, node);
	}
	
	inline void modify(btsGroundQueryNode* node)
	{
		for (int i = 0; i < m_size; ++i)
		{
			if (m_heap[i] == node)
			{
				bubbleUp(i, node);
				return;
			}
		}
	}
	
	inline bool empty() const { return m_size == 0; }
	
	inline int getMemUsed() const
	{
		return sizeof(*this) +
		sizeof(btsGroundQueryNode*) * (m_capacity + 1);
	}
	
	inline int getCapacity() const { return m_capacity; }
	inline bool valid() const { return m_heap != nullptr; }
	
private:
	// Explicitly disabled copy constructor and copy assignment operator.
	btsGroundQueryNodeQueue(const btsGroundQueryNodeQueue&) = delete;
	btsGroundQueryNodeQueue& operator=(const btsGroundQueryNodeQueue&) = delete;

	void bubbleUp(int i, btsGroundQueryNode* node);
	void trickleDown(int i, btsGroundQueryNode* node);
	
	btsGroundQueryNode** m_heap;
	const int m_capacity;
	int m_size;
};		


#endif // BTS_GROUND_QUERY_NODE_H
