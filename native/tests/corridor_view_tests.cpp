
#include <rgn/native_api.h>
#if defined(RGN_HAS_GROUND)
    #include <rgn/navigation/ground/ground_navigation_provider.h>
#endif
#include <rgn/ffi/queries/path_handle.h> // IWYU pragma: keep (opaque handle definition)
#include <rgn/motion/trajectory/ground_trajectory_constraint.h>
#include <rgn/motion/trajectory/motion_plan.h>
#include <rgn/navigation/foundation/navigation_domain.h>
#include <rgn/planning/core/navigation_corridor.h>
#include <rgn/planning/core/navigation_path.h>

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>

namespace {
using namespace rgn;

bool require(bool condition, const char* message) {
    if (!condition)
        std::cerr << message << '\n';
    return condition;
}

auto fixture() {
    auto data = std::make_shared<NavigationCorridorSnapshot>();
    data->domain = navigation_domains::ground;
    data->source = 17;
    data->referenceFrame = 23;
    data->frameRevision = 7;
    data->bakedAgentRadius = 0.3F;
    data->bakedAgentHeight = 2;
    data->vertices = {{0, 0, 0},
                      {4, 0, 0},
                      {4, 4, 0},
                      {0, 4, 0},
                      {3, 1, 0},
                      {7, 1, 0},
                      {6, 0, 0},
                      {10, 0, 0},
                      {10, 4, 0},
                      {6, 4, 0}};
    data->triangles = {{{0, 1, 2}}, {{0, 2, 3}}, {{6, 7, 8}}, {{6, 8, 9}}};
    data->cells = {{1, 0, 4, 4, 0, 2, false}, {2, 4, 2, 2, 2, 0, true}, {3, 6, 4, 4, 2, 2, false}};
    return data;
}

bool checksAbiView() {
    // Construct a real C++-owned ABI path fixture so rebasing can be checked independently
    // of mesh generation. The capture itself still crosses the exported C implementation.
    RgnNavigationPath source;
    source.value.points = {{{7, 1, 0}}, {{9, 3, 0}}};
    source.value.topology = {{0, 1, NavigationCorridorView{fixture(), 2, 1}}};
    RgnNavigationCorridor* captured{};
    if (rgn_navigation_path_capture_corridor(&source, 0, &captured) != RGN_NAVIGATION_SUCCESS)
        return false;
    source.value = {};
    RgnNavigationCorridorInfo info = RGN_NAVIGATION_CORRIDOR_INFO_INIT;
    RgnNavigationCorridorCell cell{};
    RgnNavigationCorridorTriangle triangles[2]{};
    RgnVec3 vertices[4]{};
    bool ok = rgn_navigation_corridor_get_info(captured, &info) == RGN_NAVIGATION_SUCCESS
              && info.vertex_count == 4 && info.triangle_count == 2 && info.cell_count == 1
              && info.first_path_point == 0 && info.last_path_point == 1;
    ok &= info.reference_frame == 23 && info.frame_revision == 7;
    ok &= rgn_navigation_corridor_copy_vertices(captured, 0, 4, vertices) == RGN_NAVIGATION_SUCCESS
          && vertices[0].x == 6 && vertices[3].x == 6;
    ok &=
        rgn_navigation_corridor_copy_triangles(captured, 0, 2, triangles) == RGN_NAVIGATION_SUCCESS
        && triangles[0].vertices[0] == 0 && triangles[0].vertices[1] == 1
        && triangles[0].vertices[2] == 2 && triangles[1].vertices[2] == 3;
    ok &= rgn_navigation_corridor_copy_cells(captured, 0, 1, &cell) == RGN_NAVIGATION_SUCCESS
          && cell.reference == 3 && cell.first_vertex == 0 && cell.first_triangle == 0
          && cell.vertex_count == 4 && cell.triangle_count == 2 && cell.transition == 0;
    rgn_navigation_corridor_destroy(captured);
    return ok;
}

bool checksSelectedValidation() {
    auto data = fixture();
    const NavigationCorridorView first{data, 0, 1};
    const NavigationCorridorView last{data, 2, 1};
    // A bounded certificate examines only the cells it owns. A malformed unrelated
    // cell still invalidates the complete snapshot, but not the selected first floor.
    data->vertices[6].x = std::numeric_limits<float>::quiet_NaN();
    bool ok = first.valid() && !last.valid() && !data->valid();
    data->vertices[6].x = 6;
    data->triangles[2][0] = 0;
    ok &= first.valid() && !last.valid() && !data->valid();
    data->triangles[2][0] = 6;
    data->source = 0;
    ok &= !first.valid() && !last.valid();
    data->source = 17;
    data->cells.back().firstVertex = std::numeric_limits<std::size_t>::max();
    ok &= first.valid() && !last.valid() && last.vertices().empty();
    return ok;
}
} // namespace

int main() {
    using namespace rgn;
    auto data = fixture();
    const NavigationCorridorView first{data, 0, 1};
    const NavigationCorridorView last{data, 2, 1};
    bool ok = require(data->valid() && first.valid() && last.valid(),
                      "bounded corridor fixtures must be valid");
    ok &= require(first.vertices().data() == data->vertices.data()
                      && last.vertices().data() == data->vertices.data() + 6
                      && last.triangles().data() == data->triangles.data() + 2,
                  "cell views must share the original buffers, not clone selected geometry");
    GroundTrajectoryConstraint whole(data, 0.1F, 4);
    GroundTrajectoryConstraint left(first, 0.1F, 2);
    GroundTrajectoryConstraint right(last, 0.1F, 2);
    ok &= require(!whole.valid() && left.valid() && right.valid(),
                  "each continuous span must fit within its local triangle budget despite a shared "
                  "jump cell");
    ok &= require(left.contains({1, 1, 0}) && !left.contains({7, 1, 0}) && right.contains({7, 1, 0})
                      && !right.contains({1, 1, 0}) && left.stamp() != right.stamp(),
                  "certificates and their identity must not cover another selected span");
    Path path;
    path.points = {{{7, 1, 0}}, {{8, 2, 0}}, {{9, 3, 0}}};
    path.topology = {{0, 2, last}};
    auto clipped = extractPathRange(path, 1, 2);
    ok &= require(clipped.topology.front().geometry.firstCell == 2
                      && clipped.topology.front().geometry.cellCount == 1
                      && clipped.topology.front().geometry.snapshot == data,
                  "path extraction must preserve the exact selected cell view");
    auto plan = MotionPlan::buildGround(path, 0.3F, 1.8F);
    ok &= require(
        plan.status() == MotionPlanStatus::certifiedGround,
        "MotionPlan must fit a continuous view instead of rejecting an unrelated shared jump cell");
    const NavigationCorridorView invalid{data, 2, 2};
    const NavigationCorridorView overflow{data, NavigationCorridorView::allCells, 1};
    ok &= require(!invalid.valid() && invalid.cells().empty() && invalid.vertices().empty()
                      && !overflow.valid() && overflow.triangles().empty(),
                  "invalid and overflowing cell ranges must fail without buffer access");
    ok &= require(checksAbiView(),
                  "ABI views must report local counts and rebase triangle/cell indices");
    ok &= require(
        checksSelectedValidation(),
        "view validation must reject corrupt selected geometry without scanning unrelated cells");
    GroundTrajectoryConstraint retained(NavigationCorridorView{fixture(), 2, 1}, 0.1F, 2);
    ok &= require(retained.contains({8, 2, 0}),
                  "certificate must retain its shared snapshot independently");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
