#include "btscase_importer.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <iterator>
#include <miniz.h>
#include <span>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "beyond_the_stars/navigation/ground/ground_navigation_provider.h"
#include "bts_editor/document.h"

namespace bts_minecraft {
namespace {
constexpr std::size_t maximumBytes = 160'000'000;
class Reader {
public:
    explicit Reader(std::span<const unsigned char> bytes) : bytes_(bytes) {}
    std::uint64_t integer(std::size_t size) {
        if (size > bytes_.size() - position_)
            throw std::runtime_error("Capture tronquee");
        std::uint64_t value{};
        for (std::size_t i = 0; i < size; ++i)
            value = (value << 8U) | bytes_[position_++];
        return value;
    }
    void skip(std::size_t size) {
        if (size > bytes_.size() - position_)
            throw std::runtime_error("Capture tronquee");
        position_ += size;
    }
    void text() {
        skip(static_cast<std::size_t>(integer(2)));
    }
    float number() {
        const float value = std::bit_cast<float>(static_cast<std::uint32_t>(integer(4)));
        if (!std::isfinite(value))
            throw std::runtime_error("Float non fini");
        return value;
    }
    double precise() {
        const double value = std::bit_cast<double>(integer(8));
        if (!std::isfinite(value))
            throw std::runtime_error("Double non fini");
        return value;
    }
    bts_editor::Vec3 vector() {
        const auto x = static_cast<float>(precise()), y = static_cast<float>(precise()),
                   z = static_cast<float>(precise());
        return {x, z, y};
    }
    bool ended() const {
        return position_ == bytes_.size();
    }

private:
    std::span<const unsigned char> bytes_;
    std::size_t position_{};
};
std::uint32_t little(std::span<const unsigned char> bytes, std::size_t at) {
    std::uint32_t value{};
    for (unsigned i = 0; i < 4; ++i)
        value |= static_cast<std::uint32_t>(bytes[at + i]) << (8U * i);
    return value;
}
std::vector<unsigned char> decompress(const std::filesystem::path& path) {
    if (std::filesystem::file_size(path) > maximumBytes)
        throw std::runtime_error("Capture trop grande");
    std::ifstream input(path, std::ios::binary);
    const std::vector<unsigned char> bytes{std::istreambuf_iterator<char>(input), {}};
    // NavigationReplayCaseCodec writes one GZIP member with no optional header fields.
    if (bytes.size() < 18 || bytes[0] != 31 || bytes[1] != 139 || bytes[2] != 8 || bytes[3] != 0)
        throw std::runtime_error("En-tete .btscase gzip non pris en charge");
    const auto size = little(bytes, bytes.size() - 4);
    if (size == 0 || size > maximumBytes)
        throw std::runtime_error("Budget de decompression depasse");
    std::vector<unsigned char> result(size);
    mz_stream stream{};
    if (mz_inflateInit2(&stream, -MZ_DEFAULT_WINDOW_BITS) != MZ_OK)
        throw std::runtime_error("Initialisation inflate refusee");
    stream.next_in = bytes.data() + 10;
    stream.avail_in = static_cast<unsigned>(bytes.size() - 18);
    stream.next_out = result.data();
    stream.avail_out = size;
    const auto status = mz_inflate(&stream, MZ_FINISH);
    const bool complete =
        status == MZ_STREAM_END && stream.total_out == size && stream.avail_in == 0;
    mz_inflateEnd(&stream);
    if (!complete || mz_crc32(0, result.data(), result.size()) != little(bytes, bytes.size() - 8))
        throw std::runtime_error("Capture corrompue : taille ou CRC invalide");
    return result;
}
} // namespace
bts_editor::Document importReplayCase(const std::filesystem::path& path) {
    const auto data = decompress(path);
    Reader reader(data);
    if (reader.integer(4) != 0x42545343U)
        throw std::runtime_error("Signature .btscase invalide");
    const auto version = reader.integer(4);
    if (version < 1 || version > 6)
        throw std::runtime_error("Version .btscase inconnue");
    for (int i = 0; i < 4; ++i)
        reader.text();
    reader.precise(); // arrival tolerance
    reader.skip(20);  // capture budgets
    bts_editor::Document result;
    const auto name = path.stem().u8string();
    result.name.assign(name.begin(), name.end());
    auto& ground = result.ground;
    ground.cellSize = reader.number();
    ground.cellHeight = reader.number();
    ground.maximumWalkableSlopeDegrees = reader.number();
    ground.maximumEdgeLength = reader.number();
    ground.maximumEdgeError = reader.number();
    ground.minimumRegionSize = static_cast<int>(reader.integer(4));
    ground.mergedRegionSize = static_cast<int>(reader.integer(4));
    ground.maximumVerticesPerPolygon = static_cast<int>(reader.integer(4));
    ground.detailSampleDistance = reader.number();
    ground.detailSampleMaximumError = reader.number();
    ground.spanMergeThreshold = static_cast<int>(reader.integer(4));
    ground.maximumTriangles = reader.integer(8);
    ground.maximumCellCount = reader.integer(8);
    ground.maximumGeneratedLinks = reader.integer(8);
    ground.maximumPathPolygons = reader.integer(8);
    ground.maximumStraightPathPoints = reader.integer(8);
    auto& actor = result.actors.front();
    const float margin = reader.number();
    actor.query.traversal.clearanceWeight = reader.number();
    actor.query.postProcessing.smoothingSubdivisions =
        static_cast<std::uint32_t>(reader.integer(4));
    actor.query.search.maximumExpandedNodes = version >= 2 ? reader.integer(8) : 250'000;
    actor.profile.maximumSpeed = reader.number();
    actor.profile.maximumAcceleration = reader.number();
    actor.profile.maximumDeceleration = reader.number();
    actor.profile.maximumJerk = reader.number();
    actor.profile.maximumTurnRateRadians = reader.number();
    actor.profile.moveOnlyInFacingDirection = reader.integer(1) != 0;
    if (version >= 3) {
        actor.controller.waypointTolerance = reader.number();
        actor.controller.lookAheadDistance = reader.number();
        actor.controller.slowdownDistance = reader.number();
    }
    if (version >= 5)
        reader.skip(4);
    if (version >= 4)
        reader.skip(4);
    reader.skip(8);
    if (version >= 6)
        reader.skip(8);
    reader.vector(); // requested target; captured planning target is authoritative
    reader.skip(12);
    actor.start = reader.vector();
    reader.vector();
    reader.skip(11);
    ground.maximumClimb = static_cast<float>(reader.precise());
    double velocity = reader.precise();
    const double gravity = reader.precise();
    const double speed = reader.precise();
    ground.maximumFallDistance = static_cast<float>(reader.precise());
    double rise{};
    for (int tick = 0; tick < 100 && velocity > 0; ++tick) {
        rise += velocity;
        velocity = (velocity - gravity) * .98;
    }
    ground.maximumJumpRise = std::max(ground.maximumClimb, static_cast<float>(rise));
    ground.maximumJumpDistance = static_cast<float>(speed * 42);
    actor.profile.radius = static_cast<float>(reader.precise());
    ground.agentRadius = actor.profile.radius;
    ground.agentHeight = static_cast<float>(reader.precise());
    actor.profile.height = ground.agentHeight;
    actor.query.traversal.preferredClearance = actor.profile.radius + margin;
    const auto minimum = reader.vector(), maximum = reader.vector();
    actor.goal = reader.vector();
    actor.query.search.allowPartial = reader.integer(1) == 0;
    const auto count = reader.integer(4);
    if (!count || count % 9 || count > 18'000'000)
        throw std::runtime_error("Budget de triangles depasse");
    std::vector<bts_editor::Triangle> triangles;
    triangles.reserve(static_cast<std::size_t>(count / 9));
    const auto vertex = [&reader]() {
        const float x = reader.number(), y = reader.number(), z = reader.number();
        return bts_editor::Vec3{x, z, y};
    };
    for (std::uint64_t i = 0; i < count; i += 9) {
        const auto a = vertex(), b = vertex(), c = vertex();
        triangles.push_back({a, c, b});
    }
    if (!reader.ended() || !ground.valid())
        throw std::runtime_error("Capture invalide ou donnees supplementaires");
    ground.regionPartitioning = beyond_the_stars::GroundRegionPartitioning::monotone;
    result.replaceGeometry(std::move(triangles));
    result.importedBounds = bts_editor::Aabb{minimum, maximum};
    if (!result.importedBounds->valid() || !actor.start.finite() || !actor.goal.finite()
        || !actor.profile.valid() || !actor.query.valid() || !actor.controller.valid())
        throw std::runtime_error("Profil ou bornes invalides");
    return result;
}
} // namespace bts_minecraft
