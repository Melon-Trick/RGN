#pragma once

#include <beyond_the_stars/navigation/foundation/navigation_types.h>

#include <algorithm>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace bts_scene {
using beyond_the_stars::Aabb;
using beyond_the_stars::Triangle;
using beyond_the_stars::Vec3;
struct Mesh {
    std::vector<Triangle> triangles;
    Aabb bounds;
};

inline Mesh readObj(const std::filesystem::path& filename) {
    std::ifstream input(filename);
    if (!input) {
        const auto utf8 = filename.u8string();
        throw std::runtime_error("cannot read corpus mesh: "
                                 + std::string(utf8.begin(), utf8.end()));
    }
    std::vector<Vec3> vertices;
    Mesh result;
    std::string line;
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::string kind;
        row >> kind;
        if (kind == "v") {
            Vec3 point;
            if (!(row >> point.x >> point.z >> point.y) || !point.finite())
                throw std::runtime_error("invalid OBJ vertex");
            if (vertices.empty())
                result.bounds = {point, point};
            result.bounds.min = {std::min(result.bounds.min.x, point.x),
                                 std::min(result.bounds.min.y, point.y),
                                 std::min(result.bounds.min.z, point.z)};
            result.bounds.max = {std::max(result.bounds.max.x, point.x),
                                 std::max(result.bounds.max.y, point.y),
                                 std::max(result.bounds.max.z, point.z)};
            vertices.push_back(point);
        } else if (kind == "f") {
            std::vector<std::size_t> face;
            std::string token;
            while (row >> token) {
                const auto index = std::stoll(token.substr(0, token.find('/')));
                const auto resolved =
                    index > 0 ? index - 1 : static_cast<long long>(vertices.size()) + index;
                if (index == 0 || resolved < 0
                    || static_cast<std::size_t>(resolved) >= vertices.size())
                    throw std::runtime_error("invalid OBJ face index");
                face.push_back(static_cast<std::size_t>(resolved));
            }
            if (face.size() < 3)
                throw std::runtime_error("incomplete OBJ face");
            // Swapping Y/Z changes handedness: reverse winding after fan triangulation.
            for (std::size_t corner = 2; corner < face.size(); ++corner)
                result.triangles.push_back(
                    {vertices[face[0]], vertices[face[corner]], vertices[face[corner - 1]]});
        }
        if (vertices.size() > 1'000'000 || result.triangles.size() > 2'000'000)
            throw std::runtime_error("corpus mesh exceeds the importer limit");
    }
    if (result.triangles.empty())
        throw std::runtime_error("empty corpus mesh");
    result.bounds.min.z -= 1;
    result.bounds.max.z += 3;
    return result;
}

} // namespace bts_scene
