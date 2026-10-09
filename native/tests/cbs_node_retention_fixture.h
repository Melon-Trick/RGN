#pragma once
#include <rgn/motion/control/cbs/canonical_search_key.h>
#include <rgn/motion/control/cbs/difference_bounds_layout.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/cbs/route_mask_storage.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>
#include <rgn/motion/control/cbs/search/retention/canonical_key.h>
#include <rgn/motion/control/cbs/search/retention/whole_node.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/search/retention/contract.h>
#include <rgn/motion/control/cbs/search/kernel.h>
#include <rgn/motion/control/cbs/route_masks/certified_byte.h>
#include <rgn/planning/coordination/cbs_frontier.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <memory_resource>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>
namespace cbs_test::node_retention {
using namespace rgn::coordination_detail;
inline void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
struct Memory final : std::pmr::memory_resource {
    std::size_t live{}, peak{}, calls{};
    bool refuse{};

private:
    void* do_allocate(std::size_t bytes, std::size_t align) override {
        ++calls;
        if (refuse)
            throw std::bad_alloc();
        auto* result = std::pmr::get_default_resource()->allocate(bytes, align);
        live += bytes;
        peak = std::max(peak, live);
        return result;
    }
    void do_deallocate(void* p, std::size_t bytes, std::size_t align) override {
        require(live >= bytes, "allocation underflow");
        live -= bytes;
        std::pmr::get_default_resource()->deallocate(p, bytes, align);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
};
using State = std::pmr::vector<std::uint64_t>;
using Key = CbsCanonicalSearchKey<State, std::uint64_t>;
struct Node : Key {
    using CanonicalKey = Key;
    explicit Node(std::pmr::memory_resource* memory) : Key(memory) {}
    Node(const Node&) = delete;
    Node& operator=(const Node&) = delete;
    Node(Node&&) = delete;
    Node& operator=(Node&&) = delete;
    ~Node() {
        ++destroyed;
    }
    double cost{}, floor{};
    std::size_t serial{};
    static inline std::size_t destroyed{};
};
struct Less {
    bool operator()(const std::shared_ptr<const Key>& a,
                    const std::shared_ptr<const Key>& b) const {
        if (a->constraints != b->constraints)
            return a->constraints < b->constraints;
        return a->options < b->options;
    }
};
struct Greater {
    bool operator()(const std::shared_ptr<Node>& a, const std::shared_ptr<Node>& b) const {
        return a->serial > b->serial;
    }
};
using Frontier = CbsFrontier<std::shared_ptr<Node>, std::shared_ptr<const Key>, Greater, Less>;
struct Context {
    std::pmr::memory_resource* memory;
};
inline std::shared_ptr<Node> node(Memory& memory, std::size_t length, std::uint64_t seed) {
    auto value =
        std::allocate_shared<Node>(std::pmr::polymorphic_allocator<Node>(&memory), &memory);
    for (std::size_t i = 0; i < length; ++i) {
        value->options.push_back(seed ^ i);
        value->constraints.push_back(~seed ^ i);
    }
    value->cost = -0.;
    value->floor = std::numeric_limits<double>::max();
    value->serial = length;
    return value;
}
inline void preserved(std::size_t length, std::uint64_t seed, bool refuse) {
    Memory memory;
    Context context{&memory};
    std::size_t admitted{};
    {
        Frontier frontier(8, admitted, &memory);
        auto expanded = node(memory, length, seed);
        const auto options = expanded->options;
        const auto constraints = expanded->constraints;
        require(frontier.admit(expanded), "first admission failed");
        frontier.push(expanded);
        auto popped = frontier.pop();
        expanded.reset();
        auto future = node(memory, 1, 101);
        require(frontier.admit(future), "future admission failed");
        frontier.push(std::move(future));
        auto equivalent = node(memory, length, seed);
        equivalent->cost = 123.;
        equivalent->floor = 456.;
        equivalent->serial = 789;
        const auto calls = memory.calls;
        const auto destroyed = Node::destroyed;
        memory.refuse = refuse;
        const auto result = CbsCanonicalKeyRetention{}(context, frontier, popped);
        memory.refuse = false;
        require(admitted == 2 && !frontier.empty(), "retention changed admission or open frontier");
        require(!frontier.admit(equivalent), "full canonical duplicate lost");
        if (refuse) {
            require(result == CbsNodeRetentionResult::insufficientMemory && popped
                        && memory.calls == calls + 1,
                    "optional refusal not preserved");
            require(popped->options == options && popped->constraints == constraints
                        && popped->cost == 0.
                        && popped->floor == std::numeric_limits<double>::max(),
                    "refusal moved old data");
            require(Node::destroyed == destroyed, "refusal destroyed node");
        } else {
            require(result == CbsNodeRetentionResult::canonical && !popped
                        && Node::destroyed == destroyed + 1,
                    "expanded node not released");
            require(memory.calls == calls + 1, "rebind allocated another tree node or buffer");
        }
        auto different = node(memory, length, seed);
        different->constraints.push_back(17);
        require(frontier.admit(different), "constraint identity lost");
        auto optionOnly = node(memory, length, seed);
        optionOnly->options.push_back(19);
        require(frontier.admit(optionOnly), "option identity lost");
    }
    require(memory.live == 0, "retained storage leaked past query");
}
inline void aliasesAndRestore() {
    Memory memory;
    Context context{&memory};
    std::size_t admitted{};
    {
        Frontier frontier(8, admitted, &memory);
        auto value = node(memory, 7, 11);
        require(frontier.admit(value), "alias setup failed");
        auto future = node(memory, 1, 101);
        require(frontier.admit(future), "future alias admission failed");
        frontier.push(std::move(future));
        auto alias = value;
        const auto calls = memory.calls;
        require(CbsCanonicalKeyRetention{}(context, frontier, value)
                        == CbsNodeRetentionResult::unsupported
                    && memory.calls == calls,
                "strong alias mutated");
        alias.reset();
        require(CbsWholeNodeRetention{}(context, frontier, value) == CbsNodeRetentionResult::whole
                    && memory.calls == calls,
                "whole policy changed storage");
        const auto key = std::static_pointer_cast<const Key>(value);
        bool restored{};
        try {
            frontier.rebindKey(key, []() -> std::shared_ptr<const Key> { throw std::bad_alloc(); });
        } catch (const std::bad_alloc&) {
            restored = true;
        }
        require(restored && !frontier.admit(value) && admitted == 2 && memory.calls == calls,
                "failed transform lost identity or charged quota");
        auto absent = node(memory, 9, 15);
        auto absentAlias = absent;
        const auto before = memory.calls;
        require(CbsCanonicalKeyRetention{}(context, frontier, absent)
                        == CbsNodeRetentionResult::notPresent
                    && absent && memory.calls == before,
                "missing key was moved");
    }
    require(memory.live == 0, "alias storage leaked");
}
struct ThrowingState : State {
    using State::State;
    ThrowingState(ThrowingState&& other) noexcept(false) : State(std::move(other)) {}
    ~ThrowingState() = default;
    ThrowingState(const ThrowingState&) = delete;
    ThrowingState& operator=(const ThrowingState&) = delete;
    ThrowingState& operator=(ThrowingState&&) = delete;
};
struct ThrowingNode : CbsCanonicalSearchKey<ThrowingState, std::uint64_t> {
    using CanonicalKey = CbsCanonicalSearchKey<ThrowingState, std::uint64_t>;
    explicit ThrowingNode(std::pmr::memory_resource* memory) : CanonicalKey(memory) {}
};
struct NoFrontier {};
inline void unsupportedMove() {
    Memory memory;
    Context context{&memory};
    NoFrontier frontier;
    {
        auto value = std::allocate_shared<ThrowingNode>(
            std::pmr::polymorphic_allocator<ThrowingNode>(&memory), &memory);
        const auto calls = memory.calls;
        require(CbsCanonicalKeyRetention{}(context, frontier, value)
                        == CbsNodeRetentionResult::unsupported
                    && value && memory.calls == calls,
                "throwing move entered transfer");
    }
    require(memory.live == 0, "throwing storage leaked");
}
template <class Layout, class Masks>
void relativeOwnership(std::size_t count, bool refuse) {
    using Domain = ReservationCbsRelativeStorageDomain<Layout, CbsDefaultPairMatching, Masks>;
    using RelativeState = typename Domain::State;
    using RelativeNode = CbsSearchNode<RelativeState>;
    using RelativeKey = typename RelativeNode::CanonicalKey;
    using Bounds = typename RelativeState::Bounds;
    static_assert(std::is_nothrow_move_constructible_v<RelativeKey>);
    Memory memory;
    Context context{&memory};
    std::size_t admitted{};
    {
        CbsFrontier<std::shared_ptr<RelativeNode>,
                    std::shared_ptr<const RelativeKey>,
                    CbsNodeGreater<RelativeNode>,
                    CbsNodeLess<const RelativeKey>>
            frontier(8, admitted, &memory);
        const auto create = [&] {
            auto value = std::allocate_shared<RelativeNode>(
                std::pmr::polymorphic_allocator<RelativeNode>(&memory), &memory);
            auto bounds =
                std::allocate_shared<Bounds>(std::pmr::polymorphic_allocator<Bounds>(&memory));
            bounds->resize((count + 1) * (count + 1), typename Layout::Storage{7});
            value->constraints.bounds = std::move(bounds);
            value->constraints.routes.resize(count, typename Masks::Storage{3});
            value->options.resize(count,
                                  CbsOption{std::numeric_limits<std::size_t>::max(),
                                            std::numeric_limits<std::uint64_t>::max()});
            return value;
        };
        auto value = create();
        auto equal = create();
        auto shared = create();
        shared->constraints.bounds = value->constraints.bounds;
        require(value->constraints.bounds != equal->constraints.bounds,
                "matrix setup unexpectedly aliases");
        require(frontier.admit(value) && !frontier.admit(equal) && !frontier.admit(shared),
                "matrix full value comparison failed");
        auto future = create();
        future->constraints.routes.push_back(typename Masks::Storage{7});
        require(frontier.admit(future), "future domain admission failed");
        frontier.push(std::move(future));
        auto matrixAlias = value->constraints.bounds;
        const auto* matrixData = matrixAlias->data();
        const auto* routeData = value->constraints.routes.data();
        const auto* optionData = value->options.data();
        const auto before = memory.calls;
        memory.refuse = refuse;
        const auto result = CbsCanonicalKeyRetention{}(context, frontier, value);
        memory.refuse = false;
        require(result
                        == (refuse ? CbsNodeRetentionResult::insufficientMemory
                                   : CbsNodeRetentionResult::canonical)
                    && memory.calls == before + 1,
                "matrix retention capability failed");
        require(!frontier.admit(equal) && !frontier.admit(shared) && admitted == 2,
                "matrix identity lost after transfer");
        require(matrixAlias->data() == matrixData, "matrix buffer reallocated");
        if (refuse)
            require(value && value->constraints.routes.data() == routeData
                        && value->options.data() == optionData,
                    "refusal moved domain buffers");
        else
            require(!value, "domain node retained after canonical transfer");
        auto matrixChanged = create();
        auto changed = std::allocate_shared<Bounds>(
            std::pmr::polymorphic_allocator<Bounds>(&memory), *matrixChanged->constraints.bounds);
        changed->back() = typename Layout::Storage{8};
        matrixChanged->constraints.bounds = std::move(changed);
        require(frontier.admit(matrixChanged), "different matrix treated as duplicate");
        auto routeChanged = create();
        routeChanged->constraints.routes.push_back(typename Masks::Storage{4});
        require(frontier.admit(routeChanged), "different route mask treated as duplicate");
        auto optionChanged = create();
        optionChanged->options.push_back(CbsOption{0, 0});
        require(frontier.admit(optionChanged), "different full option treated as duplicate");
    }
    require(memory.live == 0, "domain matrix or canonical key leaked");
}
template <class Layout, class Masks>
void relativeCases() {
    for (std::size_t count : {0U, 1U, 12U, 24U, 64U})
        for (bool refuse : {false, true})
            relativeOwnership<Layout, Masks>(count, refuse);
}
inline void terminal() {
    Memory memory;
    Context context{&memory};
    std::size_t admitted{};
    {
        Frontier frontier(8, admitted, &memory);
        auto value = node(memory, 1, 7);
        require(frontier.admit(value), "terminal setup failed");
        const auto calls = memory.calls, peak = memory.peak;
        const auto* options = value->options.data();
        require(CbsCanonicalKeyRetention{}(context, frontier, value)
                        == CbsNodeRetentionResult::whole
                    && value && memory.calls == calls && memory.peak == peak
                    && value->options.data() == options && !frontier.admit(value) && admitted == 1,
                "terminal retention allocated without future search");
    }
    require(memory.live == 0, "terminal retention leaked");
}
inline void verify() {

    static_assert(CbsOwnedCanonicalKey<Key>);
    static_assert(std::is_nothrow_move_constructible_v<Key>);
    static_assert(!std::is_nothrow_move_constructible_v<ThrowingNode::CanonicalKey>);
    std::size_t cases{};
    for (std::size_t length : {0U, 1U, 3U, 12U, 24U, 64U, 128U})
        for (std::uint64_t seed : {0ULL, 1ULL, 0x8000000000000000ULL, 0xffffffffffffffffULL})
            for (bool refuse : {false, true}) {
                preserved(length, seed, refuse);
                ++cases;
            }
    aliasesAndRestore();
    unsupportedMove();
    terminal();
    relativeCases<CbsDefaultDifferenceBoundsLayout, CbsDefaultRouteMaskStorage>();
    relativeCases<ReservationBoundedInt16DifferenceBoundsLayout, CbsDefaultRouteMaskStorage>();
    relativeCases<ReservationBoundedInt8DifferenceBoundsLayout, CbsDefaultRouteMaskStorage>();
    relativeCases<CbsDefaultDifferenceBoundsLayout, ReservationCertifiedByteRouteMasks>();
    relativeCases<ReservationBoundedInt16DifferenceBoundsLayout,
                  ReservationCertifiedByteRouteMasks>();
    relativeCases<ReservationBoundedInt8DifferenceBoundsLayout,
                  ReservationCertifiedByteRouteMasks>();
    std::cout << "identity_and_refusal_cases=" << cases
              << " domain_matrix_cases=60 strong_alias=1 missing_key=1 failed_transform=1 "
                 "throwing_move=1 whole_policy=1 terminal_no_allocation=1 leaks=0\n";
}
} // namespace cbs_test::node_retention
