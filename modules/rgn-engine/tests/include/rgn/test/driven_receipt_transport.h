#pragma once
#include <rgn/native_api.h>

#include <memory>

namespace rgn {
class TrajectoryConstraint;
namespace test {
void drivenReceiptControllerContracts(std::shared_ptr<const TrajectoryConstraint> support,
                                      const RgnDrivenSettings& settings);
}
} // namespace rgn
