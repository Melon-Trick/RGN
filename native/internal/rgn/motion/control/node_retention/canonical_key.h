#pragma once
#include <rgn/motion/control/reservation_cbs_retention_contract.h>

#include <memory>
#include <memory_resource>
#include <new>
#include <type_traits>
#include <utility>
namespace rgn::coordination_detail {
struct CbsCanonicalKeyRetention {
    template <class Context, class Frontier, class Node>
    CbsNodeRetentionResult
    operator()(Context& context, Frontier& frontier, std::shared_ptr<Node>& node) const {
        using Key = typename Node::CanonicalKey;
        static_assert(CbsOwnedCanonicalKey<Key>);
        if constexpr (!std::is_nothrow_move_constructible_v<Key>)
            return CbsNodeRetentionResult::unsupported;
        else
            return transfer<Key>(context, frontier, node);
    }

private:
    template <class Key, class Context, class Frontier, class Node>
    static CbsNodeRetentionResult
    transfer(Context& context, Frontier& frontier, std::shared_ptr<Node>& node) {
        if (node.use_count() != 2)
            return CbsNodeRetentionResult::unsupported;
        if (frontier.empty())
            return CbsNodeRetentionResult::whole;
        auto oldKey = std::static_pointer_cast<const Key>(node);
        const auto replace = [&]() -> std::shared_ptr<const Key> {
            return std::allocate_shared<Key>(std::pmr::polymorphic_allocator<Key>(context.memory),
                                             std::move(static_cast<Key&>(*node)));
        };
        try {
            if (!frontier.rebindKey(oldKey, replace))
                return CbsNodeRetentionResult::notPresent;
        } catch (const std::bad_alloc&) {
            return CbsNodeRetentionResult::insufficientMemory;
        }
        oldKey.reset();
        node.reset();
        return CbsNodeRetentionResult::canonical;
    }
};
} // namespace rgn::coordination_detail
