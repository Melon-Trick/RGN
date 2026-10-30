#pragma once
#include <rgn/native_api.h>
#include <rgn/planning/core/query_options.h>

#include <atomic>
#include <memory>
#include <optional>
struct RgnCancellationToken {
    std::shared_ptr<std::atomic_bool> value;
};
namespace rgn::ffi_detail {
[[nodiscard]] std::optional<QueryControl> executionControl(const RgnExecutionControl* source);
}
