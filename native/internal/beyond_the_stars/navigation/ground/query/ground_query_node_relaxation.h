#pragma once

#include "ground_query_node.h"

/// Publishes a shorter route to a Ground query frontier node.
///
/// Keeping this transition in one place prevents distance, projection and future query kernels
/// from drifting on parent indices or OPEN/CLOSED state handling.
inline void btsGroundQueryRelaxNode(btsGroundQueryNodePool& nodePool,
									btsGroundQueryNodeQueue& openList,
									btsGroundQueryNode& node,
									btsGroundQueryPolyRef reference,
									const btsGroundQueryNode& parent,
									float total)
{
	const bool alreadyOpen = (node.flags & BTS_GROUND_QUERY_NODE_OPEN) != 0;
	node.id = reference;
	node.clearFlags(BTS_GROUND_QUERY_NODE_CLOSED);
	node.setParentIndex(nodePool.getNodeIdx(&parent));
	node.total = total;
	if (alreadyOpen)
	{
		openList.modify(&node);
	}
	else
	{
		node.addFlags(BTS_GROUND_QUERY_NODE_OPEN);
		openList.push(&node);
	}
}
