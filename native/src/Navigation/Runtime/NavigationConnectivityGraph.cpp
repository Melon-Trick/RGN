#include <BeyondTheStars/Navigation/Runtime/NavigationConnectivityGraph.h>

#include <BeyondTheStars/Navigation/NavigationUtils.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <mutex>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace beyond_the_stars {

bool NavigationConnectivityGraph::rebuild(
    std::span<const NavigationConnectivityNode> nodes,
    float maximumConnectionGap) {
    if (!std::isfinite(maximumConnectionGap) || maximumConnectionGap < 0.0F)
        return false;
    std::vector<NavigationConnectivityNode> rebuilt(nodes.begin(), nodes.end());
    std::unordered_map<NavigationChunkId, std::size_t> indices;
    indices.reserve(rebuilt.size());
    for (std::size_t index = 0; index < rebuilt.size(); ++index) {
        auto& node = rebuilt[index];
        if (node.chunk == 0 || !node.bounds.valid() ||
            !indices.emplace(node.chunk, index).second)
            return false;
        node.neighbours.clear();
    }
    for (std::size_t first = 0; first < rebuilt.size(); ++first)
        for (std::size_t second = first + 1; second < rebuilt.size(); ++second)
            if (boxDistance(rebuilt[first].bounds, rebuilt[second].bounds) <=
                maximumConnectionGap) {
                rebuilt[first].neighbours.push_back(rebuilt[second].chunk);
                rebuilt[second].neighbours.push_back(rebuilt[first].chunk);
            }
    for (auto& node : rebuilt)
        std::sort(node.neighbours.begin(), node.neighbours.end());
    std::sort(rebuilt.begin(), rebuilt.end(), [](const auto& lhs, const auto& rhs) {
        return lhs.chunk < rhs.chunk;
    });
    std::unique_lock lock(mutex_);
    nodes_ = std::move(rebuilt);
    ++generation_;
    return true;
}

void NavigationConnectivityGraph::clear() {
    std::unique_lock lock(mutex_);
    nodes_.clear();
    ++generation_;
}

NavigationChunkRoute NavigationConnectivityGraph::route(
    Vec3 start, Vec3 goal) const {
    NavigationChunkRoute result;
    if (!start.finite() || !goal.finite()) return result;
    std::shared_lock lock(mutex_);
    result.graphGeneration = generation_;
    if (nodes_.empty()) return result;
    std::unordered_map<NavigationChunkId, std::size_t> indices;
    indices.reserve(nodes_.size());
    std::size_t startIndex = nodes_.size();
    std::size_t goalIndex = nodes_.size();
    for (std::size_t index = 0; index < nodes_.size(); ++index) {
        indices.emplace(nodes_[index].chunk, index);
        if (nodes_[index].bounds.contains(start) && startIndex == nodes_.size())
            startIndex = index;
        if (nodes_[index].bounds.contains(goal) && goalIndex == nodes_.size())
            goalIndex = index;
    }
    if (startIndex == nodes_.size() || goalIndex == nodes_.size()) return result;

    struct Entry { float estimate{}; float cost{}; std::size_t index{}; };
    struct Greater {
        bool operator()(const Entry& lhs, const Entry& rhs) const noexcept {
            return lhs.estimate > rhs.estimate;
        }
    };
    std::priority_queue<Entry, std::vector<Entry>, Greater> pending;
    std::vector<float> costs(nodes_.size(), std::numeric_limits<float>::infinity());
    std::vector<std::size_t> parents(nodes_.size(), nodes_.size());
    costs[startIndex] = 0.0F;
    pending.push({distance(nodes_[startIndex].bounds.center(), goal), 0.0F,
                  startIndex});
    while (!pending.empty()) {
        const Entry current = pending.top();
        pending.pop();
        if (current.cost > costs[current.index] + 1.0e-5F) continue;
        if (current.index == goalIndex) break;
        for (const NavigationChunkId neighbour :
             nodes_[current.index].neighbours) {
            const auto found = indices.find(neighbour);
            if (found == indices.end()) continue;
            const std::size_t next = found->second;
            const float candidate = current.cost + distance(
                nodes_[current.index].bounds.center(), nodes_[next].bounds.center());
            if (candidate + 1.0e-5F >= costs[next]) continue;
            costs[next] = candidate;
            parents[next] = current.index;
            pending.push({candidate + distance(nodes_[next].bounds.center(), goal),
                          candidate, next});
        }
    }
    if (!std::isfinite(costs[goalIndex])) return result;
    for (std::size_t cursor = goalIndex;; cursor = parents[cursor]) {
        result.chunks.push_back(nodes_[cursor].chunk);
        if (cursor == startIndex) break;
        if (parents[cursor] == nodes_.size()) {
            result.chunks.clear();
            return result;
        }
    }
    std::reverse(result.chunks.begin(), result.chunks.end());
    result.estimatedCost = costs[goalIndex];
    return result;
}

std::vector<NavigationConnectivityNode> NavigationConnectivityGraph::nodes() const {
    std::shared_lock lock(mutex_);
    return nodes_;
}

std::uint64_t NavigationConnectivityGraph::generation() const noexcept {
    std::shared_lock lock(mutex_);
    return generation_;
}

} // namespace beyond_the_stars
