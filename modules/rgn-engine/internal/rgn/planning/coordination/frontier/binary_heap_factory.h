#pragma once
#include <rgn/planning/coordination/frontier/binary_heap.h>

#include <memory_resource>
namespace rgn::coordination_detail {
// The comparator is supplied by the selected search family. PMR storage is
// owned by the query-local heap, and its resource is borrowed until destruction.
struct CbsBinaryHeapOpenFactory {
    template <class Node, class Greater>
    struct Bound {
        using Open = CbsBinaryHeapOpen<Node, Greater>;
        Open make(std::pmr::memory_resource* memory) const {
            return Open(memory);
        }
    };
    template <class Node, class Greater>
    Bound<Node, Greater> bind() const {
        return {};
    }
};
} // namespace rgn::coordination_detail
