#include <rgn/navigation/foundation/navigation_types.h>

#include <cstddef>
#include <cstdlib>
#include <exception>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "../../tools/scene/obj_mesh.h"
#include "ground_builder.h"
#include "ground_builder_rasterization_contract.h"

namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}

void rasterize(const rgn_scene::Mesh& mesh,
               rgnGroundBuildContext& context,
               rgnGroundBuildHeightfield& field) {
    std::vector<float> vertices;
    std::vector<int> indices;
    vertices.reserve(mesh.triangles.size() * 9);
    indices.reserve(mesh.triangles.size() * 3);
    for (const auto& triangle : mesh.triangles) {
        // Restore Y-up and the winding reversed by the shared Z-up importer.
        for (const auto point : {triangle.a, triangle.c, triangle.b}) {
            indices.push_back(static_cast<int>(indices.size()));
            vertices.insert(vertices.end(), {point.x, point.z, point.y});
        }
    }
    const float minimum[] = {mesh.bounds.min.x, mesh.bounds.min.z, mesh.bounds.min.y};
    const float maximum[] = {mesh.bounds.max.x, mesh.bounds.max.z, mesh.bounds.max.y};
    int width{};
    int height{};
    rgnGroundBuildCalcGridSize(minimum, maximum, 0.3F, &width, &height);
    require(rgnGroundBuildCreateHeightfield(
                &context, field, width, height, minimum, maximum, 0.3F, 0.2F),
            "region corpus heightfield allocation failed");
    const auto triangles = static_cast<int>(mesh.triangles.size());
    std::vector<unsigned char> areas(mesh.triangles.size(), RGN_GROUND_BUILD_NULL_AREA);
    rgnGroundBuildMarkWalkableTriangles(&context,
                                        45.0F,
                                        vertices.data(),
                                        static_cast<int>(indices.size()),
                                        indices.data(),
                                        triangles,
                                        areas.data());
    require(rgnGroundBuildRasterizeTriangles(
                &context, vertices.data(), indices.data(), areas.data(), triangles, field, 1)
                    == rgnGroundBuildRasterizationStatus::success,
            "region corpus rasterization failed");
    rgnGroundBuildFilterLowHangingWalkableObstacles(&context, 4, field);
    rgnGroundBuildFilterLedgeSpans(&context, 10, 4, field);
    rgnGroundBuildFilterWalkableLowHeightSpans(&context, 10, field);
}

void checkCase(rgnGroundBuildContext& context,
               rgnGroundBuildHeightfield& source,
               int partition,
               int border,
               bool filter,
               std::ofstream& capture,
               std::size_t& checkedSpans) {
    rgnGroundBuildCompactHeightfield field;
    require(rgnGroundBuildBuildCompactHeightfield(&context, 10, 4, source, field)
                == rgnGroundBuildCompactStatus::success,
            "region corpus compact field allocation failed");
    require(rgnGroundBuildErodeWalkableArea(&context, 2, field), "region corpus erosion failed");
    require(field.spanCount > 0, "region corpus has no spans");
    const std::vector<rgnGroundBuildCompactSpan> spans(field.spans, field.spans + field.spanCount);
    const std::vector<unsigned char> areas(field.areas, field.areas + field.spanCount);
    const int minimum = filter ? 64 : 0;
    const int merge = filter ? 400 : 0;
    bool built{};
    switch (partition) {
        case 0:
            built = rgnGroundBuildBuildDistanceField(&context, field)
                    && rgnGroundBuildBuildRegions(&context, field, border, minimum, merge);
            break;
        case 1:
            built = rgnGroundBuildBuildRegionsMonotone(&context, field, border, minimum, merge);
            break;
        case 2:
            built = rgnGroundBuildBuildLayerRegions(&context, field, border, minimum);
            break;
        default:
            throw std::runtime_error("unknown partition");
    }
    require(built && field.maxRegions > 0 && field.borderSize == border,
            "region corpus partition failed");
    std::size_t interior{};
    for (int y = 0; y < field.height; ++y) {
        for (int x = 0; x < field.width; ++x) {
            const auto& cell = field.cells[x + y * field.width];
            const bool outside =
                x < border || y < border || x >= field.width - border || y >= field.height - border;
            for (unsigned offset = 0; offset < cell.count; ++offset) {
                const std::size_t index = cell.index + offset;
                const auto& span = field.spans[index];
                const unsigned region = span.reg;
                require(span.y == spans[index].y && span.h == spans[index].h
                            && span.con == spans[index].con && field.areas[index] == areas[index],
                        "region partition modified source geometry or area");
                if (areas[index] == RGN_GROUND_BUILD_NULL_AREA) {
                    require(region == 0, "null span acquired a region");
                } else {
                    const bool borderRegion =
                        (region & static_cast<unsigned>(RGN_GROUND_BUILD_BORDER_REG)) != 0;
                    require(borderRegion == outside, "region border classification changed");
                    if (!outside && region != 0) {
                        require(region <= field.maxRegions, "region ID exceeds published maximum");
                        ++interior;
                    }
                }
                ++checkedSpans;
            }
        }
    }
    require(interior > 0, "region corpus lost all interior regions");
    if (capture.is_open()) {
        // Exact, host-independent integers: compare every span ID across revisions.
        capture << partition << ' ' << border << ' ' << filter << ' ' << field.maxRegions << ' '
                << field.spanCount << '\n';
        for (int index = 0; index < field.spanCount; ++index)
            capture << field.spans[index].reg << ' ';
        capture << '\n';
        require(static_cast<bool>(capture), "cannot write region capture");
    }
}
} // namespace

int main(int argc, char** argv) {
    try {
        require(argc == 2 || argc == 3, "expected OBJ path and optional region capture file");
        std::ofstream capture;
        if (argc == 3) {
            capture.open(argv[2]);
            require(static_cast<bool>(capture), "cannot open region capture");
        }
        const auto mesh = rgn_scene::readObj(argv[1]);
        rgnGroundBuildContext context(false);
        rgnGroundBuildHeightfield source;
        rasterize(mesh, context, source);
        std::size_t cases{};
        std::size_t spans{};
        for (const int partition : {0, 1, 2}) {
            for (const int border : {0, 1, 3}) {
                for (const bool filter : {false, true}) {
                    checkCase(context, source, partition, border, filter, capture, spans);
                    ++cases;
                }
            }
        }
        std::cout << "region_cases=" << cases << " checked_spans=" << spans << '\n';
        return EXIT_SUCCESS;
    } catch (const std::exception& failure) {
        std::cerr << failure.what() << '\n';
        return EXIT_FAILURE;
    }
}
