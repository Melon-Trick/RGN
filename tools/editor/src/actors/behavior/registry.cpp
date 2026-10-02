#include <rgn/framework/dispatch/static_algorithm_table.h>

#include <array>
#include <cstddef>
#include <utility>

#include <rgn_editor/actors/behavior/behavior.h>

#include "generator.h"

namespace rgn_editor::behavior_detail {
namespace {
constexpr rgn::foundation_detail::
    StaticAlgorithmTable<BehaviorKind, Generator, static_cast<std::size_t>(BehaviorKind::count)>
        generators{std::array{std::pair{BehaviorKind::once, &once},
                              std::pair{BehaviorKind::pingPong, &pingPong},
                              std::pair{BehaviorKind::patrol, &patrol},
                              std::pair{BehaviorKind::loop, &loop},
                              std::pair{BehaviorKind::circle, &circle},
                              std::pair{BehaviorKind::idle, &idle}}};
}
Generator generator(BehaviorKind kind) noexcept {
    const auto* selected = generators.find(kind);
    return selected ? *selected : nullptr;
}
} // namespace rgn_editor::behavior_detail
