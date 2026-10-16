#include <rgn/ffi/framework/ownership/owned_operation.h>
#include <rgn/ffi/framework/transport/error_boundary.h>
#include <rgn/ffi/framework/transport/strided_structure_array.h>
#include <rgn/native_api.h>
#include <rgn/planning/incremental/navigation_compute_backend.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <limits>
#include <memory>
#include <new>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
using namespace rgn;
using namespace rgn::ffi_detail;

bool require(bool value, std::string_view message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool diagnostic(RgnNavigationStatus expected, std::string_view message) {
    RgnErrorInfo info = RGN_ERROR_INFO_INIT;
    return copyLastError(&info) == RGN_NAVIGATION_SUCCESS && info.status == expected
           && std::string_view(info.message) == message;
}

bool exceptionMapping() {
    bool ok = require(protect([]() -> RgnNavigationStatus { throw std::bad_alloc{}; })
                              == RGN_NAVIGATION_OUT_OF_MEMORY
                          && diagnostic(RGN_NAVIGATION_OUT_OF_MEMORY, "allocation failed"),
                      "allocation failure mapping");
    ok &= require(protect([]() -> RgnNavigationStatus {
                      throw NavigationComputeNotSupported("unsupported test device");
                  }) == RGN_NAVIGATION_NOT_SUPPORTED
                      && diagnostic(RGN_NAVIGATION_NOT_SUPPORTED, "unsupported test device"),
                  "unsupported native capability mapping");
    ok &= require(protect([]() -> RgnNavigationStatus { throw std::runtime_error("private"); })
                          == RGN_NAVIGATION_INTERNAL_ERROR
                      && diagnostic(RGN_NAVIGATION_INTERNAL_ERROR, "unexpected native exception"),
                  "unknown exception must not expose its native details");
    return ok;
}

bool independentThreadErrors() {
    static_cast<void>(fail(RGN_NAVIGATION_NO_PATH, "owner"));
    std::array<bool, 2> results{};
    std::thread first([&] {
        static_cast<void>(fail(RGN_NAVIGATION_CANCELLED, "first"));
        results[0] = diagnostic(RGN_NAVIGATION_CANCELLED, "first");
    });
    std::thread second([&] {
        static_cast<void>(fail(RGN_NAVIGATION_TIMED_OUT, "second"));
        results[1] = diagnostic(RGN_NAVIGATION_TIMED_OUT, "second");
    });
    first.join();
    second.join();
    return require(results[0] && results[1] && diagnostic(RGN_NAVIGATION_NO_PATH, "owner"),
                   "transport errors must remain local to their callers");
}

bool releasesAdmissionAfterException() {
    struct Handle {
        std::shared_ptr<RetainedValue<int>> value{std::make_shared<RetainedValue<int>>(0)};
    } handle;
    bool nestedRefused = false;
    const auto failed = ownedOperation(&handle, [&](int&) -> RgnNavigationStatus {
        nestedRefused = ownedOperation(&handle, [](int&) { return RGN_NAVIGATION_SUCCESS; })
                        == RGN_NAVIGATION_NOT_READY;
        throw std::bad_alloc{};
    });
    const auto resumed = ownedOperation(&handle, [](int& value) {
        ++value;
        return RGN_NAVIGATION_SUCCESS;
    });
    return require(nestedRefused && failed == RGN_NAVIGATION_OUT_OF_MEMORY
                       && resumed == RGN_NAVIGATION_SUCCESS && handle.value->value == 1,
                   "exception translation must release callback admission for the next operation");
}
bool stridedRecords() {
    struct Record {
        RgnStructureHeader header;
        std::uint64_t payload;
    };
    std::array<Record, 2> records{};
    const StridedStructureArray<RgnStructureHeader> view(
        records.data(), records.size(), sizeof(Record));
    bool ok = require(view.valid() && view.at(0) == &records[0].header
                          && view.at(1) == &records[1].header && !view.at(2),
                      "strided records preserve borrowed prefixes and range");
    ok &=
        require(!StridedStructureArray<RgnStructureHeader>(records.data(), 2, 0).valid()
                    && !StridedStructureArray<RgnStructureHeader>(
                            records.data(), std::numeric_limits<std::size_t>::max(), sizeof(Record))
                            .valid(),
                "invalid stride and range overflow are rejected");
    alignas(RgnStructureHeader) std::array<std::byte, sizeof(Record)> bytes{};
    ok &= require(
        !StridedStructureArray<RgnStructureHeader>(bytes.data() + 1, 1, sizeof(Record)).valid(),
        "misaligned record bases are rejected");
    return ok;
}
} // namespace

int main() {
    return stridedRecords() && exceptionMapping() && independentThreadErrors()
                   && releasesAdmissionAfterException()
               ? 0
               : 1;
}
