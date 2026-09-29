#pragma once
#include <beyond_the_stars/native_api.h>
#include <beyond_the_stars/planning/core/query_options.h>

#include <atomic>
#include <memory>
#include <optional>
struct BtsCancellationToken {
    std::shared_ptr<std::atomic_bool> value;
};
namespace beyond_the_stars::ffi_detail {
[[nodiscard]] std::optional<QueryControl> executionControl(const BtsExecutionControl* source);
}
