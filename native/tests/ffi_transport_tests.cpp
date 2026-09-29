#include <beyond_the_stars/ffi/framework/ownership/owned_operation.h>
#include <beyond_the_stars/ffi/framework/transport/error_boundary.h>
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/incremental/navigation_compute_backend.h>

#include <array>
#include <iostream>
#include <memory>
#include <new>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace {
using namespace beyond_the_stars;
using namespace beyond_the_stars::ffi_detail;

bool require(bool value, std::string_view message) {
    if (!value)
        std::cerr << message << '\n';
    return value;
}

bool diagnostic(BtsNavigationStatus expected, std::string_view message) {
    BtsErrorInfo info = BTS_ERROR_INFO_INIT;
    return copyLastError(&info) == BTS_NAVIGATION_SUCCESS && info.status == expected
           && std::string_view(info.message) == message;
}

bool exceptionMapping() {
    bool ok = require(protect([]() -> BtsNavigationStatus { throw std::bad_alloc{}; })
                              == BTS_NAVIGATION_OUT_OF_MEMORY
                          && diagnostic(BTS_NAVIGATION_OUT_OF_MEMORY, "allocation failed"),
                      "allocation failure mapping");
    ok &= require(protect([]() -> BtsNavigationStatus {
                      throw NavigationComputeNotSupported("unsupported test device");
                  }) == BTS_NAVIGATION_NOT_SUPPORTED
                      && diagnostic(BTS_NAVIGATION_NOT_SUPPORTED, "unsupported test device"),
                  "unsupported native capability mapping");
    ok &= require(protect([]() -> BtsNavigationStatus { throw std::runtime_error("private"); })
                          == BTS_NAVIGATION_INTERNAL_ERROR
                      && diagnostic(BTS_NAVIGATION_INTERNAL_ERROR, "unexpected native exception"),
                  "unknown exception must not expose its native details");
    return ok;
}

bool independentThreadErrors() {
    static_cast<void>(fail(BTS_NAVIGATION_NO_PATH, "owner"));
    std::array<bool, 2> results{};
    std::thread first([&] {
        static_cast<void>(fail(BTS_NAVIGATION_CANCELLED, "first"));
        results[0] = diagnostic(BTS_NAVIGATION_CANCELLED, "first");
    });
    std::thread second([&] {
        static_cast<void>(fail(BTS_NAVIGATION_TIMED_OUT, "second"));
        results[1] = diagnostic(BTS_NAVIGATION_TIMED_OUT, "second");
    });
    first.join();
    second.join();
    return require(results[0] && results[1] && diagnostic(BTS_NAVIGATION_NO_PATH, "owner"),
                   "transport errors must remain local to their callers");
}

bool releasesAdmissionAfterException() {
    struct Handle {
        std::shared_ptr<RetainedValue<int>> value{std::make_shared<RetainedValue<int>>(0)};
    } handle;
    bool nestedRefused = false;
    const auto failed = ownedOperation(&handle, [&](int&) -> BtsNavigationStatus {
        nestedRefused = ownedOperation(&handle, [](int&) { return BTS_NAVIGATION_SUCCESS; })
                        == BTS_NAVIGATION_NOT_READY;
        throw std::bad_alloc{};
    });
    const auto resumed = ownedOperation(&handle, [](int& value) {
        ++value;
        return BTS_NAVIGATION_SUCCESS;
    });
    return require(nestedRefused && failed == BTS_NAVIGATION_OUT_OF_MEMORY
                       && resumed == BTS_NAVIGATION_SUCCESS && handle.value->value == 1,
                   "exception translation must release callback admission for the next operation");
}
} // namespace

int main() {
    return exceptionMapping() && independentThreadErrors() && releasesAdmissionAfterException() ? 0
                                                                                                : 1;
}
