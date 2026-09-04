#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <functional>
#include <span>
#include <utility>

namespace beyond_the_stars {

/// Pull-based, engine-neutral source of triangle geometry for navigation builds.
///
/// Implementations may stream or generate triangles during the call; the visitor and referenced
/// Triangle values are borrowed only for each invocation. Providers must not retain the visitor.
///
/// @par Strategy and invariants
/// Geometry ingestion is pull-based so builders can bound their working set. contiguousTriangles()
/// is the zero-indirection fast path; the callback remains the streaming fallback. Neither path
/// transfers ownership or permits the builder/provider to retain borrowed data. Builds must produce
/// identical navigation for equivalent streamed and contiguous snapshots.
///
/// @par Complexity and replacement
/// Memory outside the provider is O(1) before the selected builder bins/materializes a bounded
/// batch. Profile triangle visits, copied bytes and peak scratch memory before adding another input
/// representation; compact primitive batches are the planned replacement described in strat.md.
class GeometryProvider {
public:
    GeometryProvider() = default;
    GeometryProvider(const GeometryProvider&) = default;
    GeometryProvider& operator=(const GeometryProvider&) = default;
    GeometryProvider(GeometryProvider&&) = default;
    GeometryProvider& operator=(GeometryProvider&&) = default;
    /// Enables destruction through the interface.
    virtual ~GeometryProvider() = default;
    /// Invokes @p visitor once for every triangle exposed by this provider.
    /// @note Thread-safety and geometry snapshot consistency are implementation responsibilities.
    virtual void forEachTriangle(const std::function<void(const Triangle&)>& visitor) const = 0;
    /// Exposes stable contiguous storage when the provider already owns a materialized snapshot.
    ///
    /// Streaming and procedural providers may return std::nullopt. Builders use this capability to
    /// remove type erasure and one indirect call per triangle from the common in-memory path.
    [[nodiscard]] virtual std::span<const Triangle> contiguousTriangles() const noexcept {
        return {};
    }
};

/// Visits a geometry snapshot through its zero-overhead bulk path when available.
template <typename Visitor>
void visitGeometryTriangles(const GeometryProvider& geometry, Visitor&& visitor) {
    const std::span<const Triangle> triangles = geometry.contiguousTriangles();
    if (!triangles.empty()) {
        for (const Triangle& triangle : triangles)
            visitor(triangle);
        return;
    }
    geometry.forEachTriangle(std::forward<Visitor>(visitor));
}

} // namespace beyond_the_stars
