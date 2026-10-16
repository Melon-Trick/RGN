#include <rgn/framework/assignment/linear_assignment_workspace.h>
#include <array>
#include <cstddef>
#include <iostream>
#include <memory_resource>

class Recorder final : public std::pmr::memory_resource {
    std::array<std::size_t, 6> sizes_{};
    std::size_t count_{};
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        sizes_.at(count_++) = bytes;
        return std::pmr::new_delete_resource()->allocate(bytes, alignment);
    }
    void do_deallocate(void* pointer, std::size_t bytes, std::size_t alignment) override {
        std::pmr::new_delete_resource()->deallocate(pointer, bytes, alignment);
    }
    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }
public:
    void report() const {
        std::cout << "unsigned_long_bytes=" << sizeof(unsigned long) << " allocations=" << count_;
        for (auto bytes : sizes_) std::cout << ' ' << bytes;
        std::cout << '\n';
    }
};
int main() {
    Recorder resource;
    const auto extent = rgn::framework_detail::LinearAssignmentExtent::admit(8, 8);
    rgn::framework_detail::LinearAssignmentWorkspace<std::pmr::polymorphic_allocator<std::byte>>
        workspace(*extent, std::pmr::polymorphic_allocator<std::byte>(&resource));
    resource.report();
}
