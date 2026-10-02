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
#ifndef RGN_GROUND_QUERY_NODE_H
#define RGN_GROUND_QUERY_NODE_H

#include "ground_query_mesh.h"

enum rgnGroundQueryNodeFlags : unsigned int
{
	RGN_GROUND_QUERY_NODE_OPEN = 0x01,
	RGN_GROUND_QUERY_NODE_CLOSED = 0x02,
	RGN_GROUND_QUERY_NODE_PARENT_DETACHED = 0x04 // parent of the node is not adjacent. Found using raycast.
};

typedef unsigned short rgnGroundQueryNodeIndex;
static constexpr rgnGroundQueryNodeIndex RGN_GROUND_QUERY_NULL_IDX =
	static_cast<rgnGroundQueryNodeIndex>(~0u);

static constexpr int RGN_GROUND_QUERY_NODE_PARENT_BITS = 24;
static constexpr int RGN_GROUND_QUERY_NODE_STATE_BITS = 2;
static constexpr int RGN_GROUND_QUERY_NODE_FLAG_BITS = 3;
struct rgnGroundQueryNode
{
	float pos[3];								///< Position of the node.
	float cost;									///< Cost from previous node to current node.
	float total;								///< Cost up to the node.
	unsigned int pidx : RGN_GROUND_QUERY_NODE_PARENT_BITS;	///< Index to parent node.
	unsigned int state : RGN_GROUND_QUERY_NODE_STATE_BITS;	///< extra state information. A polyRef can have multiple nodes with different extra info. see RGN_GROUND_QUERY_MAX_STATES_PER_NODE
	unsigned int flags : RGN_GROUND_QUERY_NODE_FLAG_BITS;	///< Node flags. A combination of rgnGroundQueryNodeFlags.
	rgnGroundQueryPolyRef id;								///< Polygon ref the node corresponds to.

	/// Stores a pool-owned parent index without leaking bitfield conversions into query kernels.
	void setParentIndex(const unsigned int index)
	{
		constexpr unsigned int mask = (1u << RGN_GROUND_QUERY_NODE_PARENT_BITS) - 1u;
		pidx = index & mask;
	}

	/// Replaces all node state flags, constrained to the serialized bitfield width.
	void setFlags(const unsigned int value)
	{
		constexpr unsigned int mask = (1u << RGN_GROUND_QUERY_NODE_FLAG_BITS) - 1u;
		flags = value & mask;
	}

	/// Adds one or more node state flags.
	void addFlags(const unsigned int value) { setFlags(flags | value); }

	/// Removes one or more node state flags.
	void clearFlags(const unsigned int value)
	{
		constexpr unsigned int mask = (1u << RGN_GROUND_QUERY_NODE_FLAG_BITS) - 1u;
		setFlags(flags & (mask ^ (value & mask)));
	}
};

static constexpr int RGN_GROUND_QUERY_MAX_STATES_PER_NODE = 1 << RGN_GROUND_QUERY_NODE_STATE_BITS;	// number of extra states per node. See rgnGroundQueryNode::state

class rgnGroundQueryNodePool
{
public:
	rgnGroundQueryNodePool(int maxNodes, int hashSize);
	~rgnGroundQueryNodePool();
	void clear();

	// Get a rgnGroundQueryNode by ref and extra state information. If there is none then - allocate
	// There can be more than one node for the same polyRef but with different extra state information
	rgnGroundQueryNode* getNode(rgnGroundQueryPolyRef id, unsigned char state=0);
	rgnGroundQueryNode* findNode(rgnGroundQueryPolyRef id, unsigned char state);
	unsigned int findNodes(rgnGroundQueryPolyRef id, rgnGroundQueryNode** nodes, const int maxNodes);

	inline unsigned int getNodeIdx(const rgnGroundQueryNode* node) const
	{
		if (!node) return 0;
		return static_cast<unsigned int>(node - m_nodes) + 1u;
	}

	inline rgnGroundQueryNode* getNodeAtIdx(unsigned int idx)
	{
		if (!idx) return nullptr;
		return &m_nodes[idx - 1];
	}

	inline const rgnGroundQueryNode* getNodeAtIdx(unsigned int idx) const
	{
		if (!idx) return nullptr;
		return &m_nodes[idx - 1];
	}

	inline rgnGroundQueryPolyRef getNodeRefAtIdx(const unsigned int idx) const
	{
		const rgnGroundQueryNode* node = getNodeAtIdx(idx);
		return node != nullptr ? node->id : 0;
	}
	
	inline int getMemUsed() const
	{
		return sizeof(*this) +
			sizeof(rgnGroundQueryNode)*m_maxNodes +
			sizeof(rgnGroundQueryNodeIndex)*m_maxNodes +
			sizeof(rgnGroundQueryNodeIndex)*m_hashSize;
	}
	
	inline int getMaxNodes() const { return m_maxNodes; }
	inline bool valid() const { return m_nodes && m_first && m_next; }
	
	inline int getHashSize() const { return m_hashSize; }
	inline rgnGroundQueryNodeIndex getFirst(int bucket) const { return m_first[bucket]; }
	inline rgnGroundQueryNodeIndex getNext(int i) const { return m_next[i]; }
	inline int getNodeCount() const { return m_nodeCount; }
	
private:
	// Explicitly disabled copy constructor and copy assignment operator.
	rgnGroundQueryNodePool(const rgnGroundQueryNodePool&) = delete;
	rgnGroundQueryNodePool& operator=(const rgnGroundQueryNodePool&) = delete;
	
	rgnGroundQueryNode* m_nodes;
	rgnGroundQueryNodeIndex* m_first;
	rgnGroundQueryNodeIndex* m_next;
	const int m_maxNodes;
	const int m_hashSize;
	int m_nodeCount;
};

class rgnGroundQueryNodeQueue
{
public:
	rgnGroundQueryNodeQueue(int n);
	~rgnGroundQueryNodeQueue();
	
	inline void clear() { m_size = 0; }
	
	inline rgnGroundQueryNode* top() { return m_heap[0]; }
	
	inline rgnGroundQueryNode* pop()
	{
		rgnGroundQueryNode* result = m_heap[0];
		m_size--;
		trickleDown(0, m_heap[m_size]);
		return result;
	}
	
	inline void push(rgnGroundQueryNode* node)
	{
		m_size++;
		bubbleUp(m_size-1, node);
	}
	
	inline void modify(rgnGroundQueryNode* node)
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
		sizeof(rgnGroundQueryNode*) * (m_capacity + 1);
	}
	
	inline int getCapacity() const { return m_capacity; }
	inline bool valid() const { return m_heap != nullptr; }
	
private:
	// Explicitly disabled copy constructor and copy assignment operator.
	rgnGroundQueryNodeQueue(const rgnGroundQueryNodeQueue&) = delete;
	rgnGroundQueryNodeQueue& operator=(const rgnGroundQueryNodeQueue&) = delete;

	void bubbleUp(int i, rgnGroundQueryNode* node);
	void trickleDown(int i, rgnGroundQueryNode* node);
	
	rgnGroundQueryNode** m_heap;
	const int m_capacity;
	int m_size;
};		


#endif // RGN_GROUND_QUERY_NODE_H
