#pragma once
#include <beyond_the_stars/engine/routing/navigation_reservation_route_catalog.h>
#include <beyond_the_stars/motion/agent/agent_profile.h>
#include <beyond_the_stars/motion/avoidance/avoidance_motion.h>
#include <beyond_the_stars/motion/control/movement_controller.h>
#include <beyond_the_stars/motion/control/navigation_reservation_recovery.h>
#include <beyond_the_stars/motion/control/navigation_traffic_arbitration.h>
#include <beyond_the_stars/navigation/foundation/navigation_types.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>
#include <beyond_the_stars/planning/coordination/navigation_congestion.h>
#include <beyond_the_stars/planning/core/query_options.h>
#include <beyond_the_stars/planning/incremental/navigation_incremental_routes.h>
#include <beyond_the_stars/test_lab/scenario.h>
#include <beyond_the_stars/world/geometry/triangle_soup.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <bts_editor/actor_body.h>
#include <bts_editor/actor_dynamics.h>
#include <bts_editor/agent_capabilities.h>
#include <bts_editor/avoidance_intents.h>
#include <bts_editor/behavior.h>
#include <bts_editor/formation_program.h>
#include <bts_editor/scene_object.h>
#include <bts_editor/terrain_brush.h>

namespace bts_editor {
using beyond_the_stars::Aabb;
using beyond_the_stars::Triangle;
using beyond_the_stars::Vec3;

enum class Layer : std::size_t {
    terrain,
    wireframe,
    vertices,
    navmesh,
    corridor,
    tiles,
    links,
    path,
    actors,
    velocity,
    avoidance,
    trails,
    bounds,
    voxels,
    regions,
    program,
    corridorDetails,
    curve,
    dynamics,
    traffic,
    reservations,
    flowField,
    count
};
struct LayerDefinition {
    const char* name;
    const char* explanation;
    std::array<float, 3> color;
    bool initial;
};
inline constexpr std::array<LayerDefinition, static_cast<std::size_t>(Layer::count)>
    layerDefinitions{
        {{"Terrain", "Surface source", {.42F, .51F, .60F}, true},
         {"Aretes", "Triangles du terrain", {.22F, .29F, .36F}, false},
         {"Sommets", "Positions des vertices", {.94F, .78F, .34F}, false},
         {"Navmesh", "Triangles navigables detailles", {.12F, .72F, .68F}, false},
         {"Corridors", "Surface empruntee par la route", {.16F, .83F, .62F}, true},
         {"Tuiles", "Tuiles / volumes / graphes natifs", {.58F, .50F, .95F}, false},
         {"Liens", "Sauts, chutes et passages guides", {.95F, .35F, .62F}, false},
         {"Chemins", "Points avant lissage", {.2F, .8F, 1.F}, false},
         {"Acteurs", "Corps et destinations", {.96F, .80F, .39F}, true},
         {"Vitesses", "Vitesse appliquee", {.95F, .96F, .97F}, false},
         {"Avoidance", "Rayon de perception des voisins", {.68F, .49F, .91F}, false},
         {"Traces", "Positions executees", {.98F, .51F, .28F}, false},
         {"Limites", "Bornes du monde", {.52F, .58F, .70F}, false},
         {"Voxels", "Voxels solides / colonnes Ground", {.65F, .43F, .82F}, false},
         {"Regions", "Regions natives : une teinte par ID", {.7F, .5F, .8F}, false},
         {"Programme", "Objectifs demandes (pointilles)", {.8F, .45F, 1.F}, false},
         {"Detail corridor", "Triangles de la route retenue", {.16F, .83F, .62F}, false},
         {"Trajectoire", "Courbe native suivie", {.98F, .65F, .25F}, true},
         {"Axes dynamiques", "Avant cyan, haut orange du modele", {.2F, .8F, 1.F}, false},
         {"Trafic", "Zones de cout des agents observes", {1.F, .35F, .1F}, false},
         {"Reservations", "Trajets alloues dans le temps", {.8F, .4F, 1.F}, false},
         {"Champ", "Directions calculees vers l'objectif", {.3F, .9F, .85F}, false}}};

enum class ViewPreset {
    navigation,
    regions,
    mesh
};

struct ViewOptions {
    std::array<bool, layerDefinitions.size()> visible{};
    bool selectedActorOnly{true};
    bool xray{};
    int regionFilter{-1};
    int selectedActor{};
    std::size_t maximumPrimitives{200'000};
    int maximumFlowArrows{256};
    ViewOptions();
    void applyPreset(ViewPreset preset);
    [[nodiscard]] bool show(Layer layer) const;
};
struct ActorDefinition {
    beyond_the_stars::NavigationIncrementalSettings incremental;
    bool incrementalFlow{};
    beyond_the_stars::NavigationTrafficSettings traffic;
    /// Requested locomotion for this program; profile.domains independently grants permission.
    beyond_the_stars::NavDomain navigationDomain{beyond_the_stars::navigation_domains::ground};
    AgentCapabilities capabilities;
    ActorDynamics dynamics;
    BodyKind body{BodyKind::capsule};
    Behavior behavior;
    std::string name{"Acteur"};
    Vec3 start{-12, -12, 1};
    Vec3 goal{12, 12, 1};
    beyond_the_stars::NavigationAgentProfile profile;
    beyond_the_stars::MovementControllerSettings controller;
    beyond_the_stars::QueryOptions query;
    ActorDefinition() {
        query.postProcessing.corridor(4096);
        profile.radius = .4F;
        profile.maximumSpeed = 3;
    }
    bool enabled{true};
};
enum class InitialScene {
    example,
    empty
};
struct Document {
    FormationProgram formation;
    beyond_the_stars::AvoidanceMotionSettings avoidanceMotion;
    AvoidanceIntentPolicy avoidanceIntents;
    bool reservationRouteCatalogEnabled{};
    beyond_the_stars::NavigationReservationRouteCatalogSettings reservationRouteCatalog;
    bool reservationsEnabled{};
    bool reservationAutomaticRecovery{true};
    bool reservationBrakeOnConflict{true};
    std::size_t reservationDelaySteps{100};
    beyond_the_stars::NavigationReservationRecoverySettings reservationRecovery;
    bool trafficEnabled{};
    beyond_the_stars::NavigationTrafficSettings groupTraffic;
    float trafficPadding{1}, trafficPressure{2};
    double trafficInterval{.25};
    beyond_the_stars::NavigationCongestionSettings trafficSettings =
        beyond_the_stars::NavigationCongestionSettings{}.appliesTo(
            beyond_the_stars::CongestionScope::world);
    std::string name{"Terrain"};
    std::vector<Triangle> triangles;
    std::vector<ActorDefinition> actors;
    beyond_the_stars::test_lab::Scenario procedural;
    beyond_the_stars::GroundBuildSettings ground;
    beyond_the_stars::InspectionSettings inspection;
    ViewOptions view;
    float voxelSize{1};
    std::size_t retainedRoutingBudgetBytes{};
    std::optional<Aabb> importedBounds;
    std::uint64_t revision{};

    explicit Document(InitialScene initial = InitialScene::example);
    [[nodiscard]] Document snapshot() const;
    [[nodiscard]] Aabb bounds() const;
    [[nodiscard]] Aabb geometryBounds() const;
    [[nodiscard]] int triangleOwner(std::size_t index) const {
        return owners_.at(index);
    }
    void generate();
    void paint(Vec3 center, const TerrainBrush& brush, bool checkpoint = true);
    void sculpt(Vec3 center,
                float radius,
                float amount,
                bool checkpoint = true,
                std::optional<float> targetHeight = {});
    void addBox(Vec3 center, Vec3 size);
    bool undo();
    bool redo();
    [[nodiscard]] const std::vector<SceneObject>& objects() const {
        return objects_;
    }
    [[nodiscard]] const std::vector<Triangle>& baseGeometry() const {
        return base_;
    }
    void
    setScene(std::vector<Triangle> base, std::vector<SceneObject> objects, bool checkpoint = true);
    void addObject(SceneObject object);
    void updateObject(std::size_t index, SceneObject object, bool checkpoint = true);
    void removeObject(std::size_t index);
    [[nodiscard]] int pickObject(Vec3 origin, Vec3 direction) const;
    void replaceGeometry(std::vector<Triangle> geometry);
    [[nodiscard]] std::optional<Vec3> pick(Vec3 origin, Vec3 direction) const;

private:
    struct GeometryState {
        std::vector<Triangle> triangles;
        std::vector<SceneObject> objects;
        std::optional<Aabb> bounds;
    };
    std::vector<GeometryState> undo_;
    std::vector<GeometryState> redo_;
    std::vector<Triangle> base_;
    std::vector<SceneObject> objects_;
    std::vector<int> owners_;
    [[nodiscard]] std::optional<std::pair<float, std::size_t>> rayHit(Vec3 origin,
                                                                      Vec3 direction) const;
    bool restore(std::vector<GeometryState>& from, std::vector<GeometryState>& to);
};

[[nodiscard]] Document loadDocument(const std::filesystem::path& path);
/// Canonical ordered actor values using the same codec as scene persistence.
[[nodiscard]] std::string actorConfiguration(const std::vector<ActorDefinition>& actors);
void saveDocument(const Document& document, const std::filesystem::path& path);
} // namespace bts_editor
