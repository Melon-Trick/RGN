#include <rgn/motion/control/cbs/first_conflict.h>
#include <rgn/motion/control/cbs/pairs/pair_matching.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int16.h>
#include <rgn/motion/control/cbs/difference_bounds/bounded_int8.h>
#include <rgn/motion/control/cbs/difference_bounds/dense.h>
#include <rgn/motion/control/cbs/difference_bounds/zero_diagonal.h>
#include <rgn/motion/control/cbs/search/contract.h>
#include <rgn/motion/control/cbs/domains/options.h>
#include <rgn/motion/control/cbs/domains/relative.h>
#include <rgn/motion/control/cbs/route_masks/certified_byte.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <memory_resource>
#include <optional>
#include <span>
#include <stdexcept>
#include <vector>

#include "assignment_bound_protocol_fixture.h"
#include "cbs_admitted_pair_history_fixture.h"
#include "cbs_assignment_bound_refinement_fixture.h"
#include "cbs_bounded_numeric_fixture.h"
#include "cbs_bounded_open_fixture.h"
#include "cbs_bounded_search_fixture.h"
#include "cbs_byte_admission_fixture.h"
#include "cbs_cache_key_layout_fixture.h"
#include "cbs_canonical_objective_fixture.h"
#include "cbs_closed_influence_fixture.h"
#include "cbs_compact_pair_cache_fixture.h"
#include "cbs_conflict_selection_fixture.h"
#include "cbs_constraint_admission_fixture.h"
#include "cbs_constraint_no_clone_fixture.h"
#include "cbs_contact_phase_fixture.h"
#include "cbs_departure_fixture.h"
#include "cbs_departure_search_fixture.h"
#include "cbs_disjoint_group_fixture.h"
#include "cbs_fixed_endpoints_fixture.h"
#include "cbs_fixed_pair_envelope_fixture.h"
#include "cbs_full_mask_probe_fixture.h"
#include "cbs_graph_bound_composition_fixture.h"
#include "cbs_greedy_group_loss_fixture.h"
#include "cbs_inherited_bound_fixture.h"
#include "cbs_integer_weight_bound_fixture.h"
#include "cbs_integral_clique_cost_fixture.h"
#include "cbs_integral_clique_floor_fixture.h"
#include "cbs_integral_clique_matching_fixture.h"
#include "cbs_integral_clique_transitions_fixture.h"
#include "cbs_matching_refinement_composition_fixture.h"
#include "cbs_node_retention_fixture.h"
#include "cbs_occupancy_fixture.h"
#include "cbs_open_queue_fixture.h"
#include "cbs_output_admission_fixture.h"
#include "cbs_output_payload_fixture.h"
#include "cbs_paid_estimate_fixture.h"
#include "cbs_pair_contact_fixture.h"
#include "cbs_pair_cost_bound_fixture.h"
#include "cbs_pair_cost_support_tests.h"
#include "cbs_pair_cycle_retention_fixture.h"
#include "cbs_pair_escape_fixture.h"
#include "cbs_pair_history_extent_fixture.h"
#include "cbs_pair_matching_fixture.h"
#include "cbs_pair_metadata_fixture.h"
#include "cbs_pair_minimum_composition_fixture.h"
#include "cbs_pair_minimum_fixture.h"
#include "cbs_pair_positive_observation_fixture.h"
#include "cbs_pair_retained_identity_fixture.h"
#include "cbs_pair_slot_fixture.h"
#include "cbs_pair_work_eligibility_fixture.h"
#include "cbs_relative_band_fixture.h"
#include "cbs_relative_cache_sparse_fixture.h"
#include "cbs_relative_key_layout_fixture.h"
#include "cbs_relative_slot_contract_fixture.h"
#include "cbs_relative_time_admission_fixture.h"
#include "cbs_retained_capacity_fixture.h"
#include "cbs_route_mask_storage_fixture.h"
#include "cbs_route_normalization_fixture.h"
#include "cbs_route_pair_envelope_fixture.h"
#include "cbs_route_support_fixture.h"
#include "cbs_search_admission_fixture.h"
#include "cbs_search_composition_fixture.h"
#include "cbs_search_memory_fixture.h"
#include "cbs_time_domain_fixture.h"
#include "cbs_trajectory_capture_fixture.h"
#include "cbs_triangle_free_cycle_fixture.h"
#include "rgn/motion/control/navigation_reservation_catalog.h"
#include "rgn/motion/control/navigation_reservation_recovery.h"
#include "rgn/motion/control/reservation/candidate_view.h"
#include "rgn/motion/control/cbs/search/kernel.h"
#include "rgn/motion/control/cbs/relative_bands/delay_bands.h"
#include "rgn/motion/control/reservation/forecast_identity.h"
#include "rgn/motion/control/cbs/pairs/cost_bounds.h"
#include "rgn/planning/core/navigation_pathing_types.h"
#include "rgn/planning/core/query_failure.h"
using namespace rgn;
using namespace rgn::coordination_detail;
namespace {
void require(bool value, const char* message) {
    if (!value)
        throw std::runtime_error(message);
}
void boundsAndPartition() {
    auto* memory = std::pmr::get_default_resource();
    ReservationDelayBands domain(3, 8, memory);
    std::pmr::vector<ReservationDelayBands::Bound> bounds(memory);
    domain.initialize(bounds);
    std::size_t work{};
    const auto expand = [&] { ++work; };
    const auto collision = [](std::size_t, std::size_t, std::int64_t relative) {
        return relative >= -1 && relative <= 2;
    };
    const auto band = domain.certify(0, 1, 0, collision, expand);
    require(band && band->lower == -1 && band->upper == 2,
            "oracle certifies exact contiguous band");
    for (std::int64_t a = 0; a <= 8; ++a)
        for (std::int64_t b = 0; b <= 8; ++b) {
            const unsigned accepted = static_cast<unsigned>(b - a >= 1 - band->lower)
                                      + static_cast<unsigned>(a - b >= band->upper + 1);
            require(accepted == (collision(0, 1, a - b) ? 0U : 1U),
                    "partition retains each feasible pair exactly once");
        }
    require(domain.constrain(bounds, {0, 1, -1, 2}, true, expand),
            "first band admitted"); // tick1 >= tick0+2
    require(domain.constrain(bounds, {1, 2, -1, 2}, true, expand),
            "second band admitted"); // tick2 >= tick1+2
    std::array<std::size_t, 3> ticks{};
    const auto tick = [&](std::size_t a) { return ticks[a]; };
    const auto raise = [&](std::size_t a, std::size_t minimum) {
        ticks[a] = minimum % 2 ? minimum : minimum + 1;
        return ticks[a] <= 8;
    };
    require(domain.propagate(bounds, tick, raise, expand)
                && ticks == std::array<std::size_t, 3>{0, 3, 5},
            "unary departure holes retain componentwise minimum");
    require(!domain.constrain(bounds, {2, 0, -1, 2}, true, expand),
            "positive cycle is an explicit dead end");
    require(work > 0, "constraint work is charged");
    ReservationDelayBands oversized(std::numeric_limits<std::size_t>::max(), 8, memory);
    bool rejected = false;
    try {
        oversized.initialize(bounds);
    } catch (const query_detail::QueryFailure& e) {
        rejected = e.status == PathStatus::budgetExceeded;
    }
    require(rejected, "matrix dimension overflow is rejected before allocation");
}
void finiteObjective() {
    auto* memory = std::pmr::get_default_resource();
    std::size_t admissions{};
    const auto earliest = [](std::size_t,
                             std::optional<CbsOption>,
                             std::span<const CbsFixedOccupancy>,
                             std::optional<CbsOption>) { return std::optional<CbsOption>{{0, 0}}; };
    const auto conflict = [](std::size_t, CbsOption, std::size_t, CbsOption) {
        return std::optional<double>{};
    };
    const auto cost = [](std::size_t, CbsOption) {
        return std::numeric_limits<double>::max() * .75;
    };
    CbsSearchContext context{std::size_t{2},
                             std::size_t{16},
                             admissions,
                             memory,
                             earliest,
                             conflict,
                             cost,
                             [] {},
                             [](std::span<const CbsOption>) {}};
    ReservationCbsOptionDomain domain;
    bool rejected = false;
    try {
        static_cast<void>(searchReservationCbs(context, domain, FirstReservationConflict{}));
    } catch (const query_detail::QueryFailure& e) {
        rejected = e.status == PathStatus::budgetExceeded;
    }
    require(rejected && admissions == 0,
            "overflowing sum of finite costs is rejected before node admission");
}
void forecastIdentity() {
    NavigationPreparedReservation first;
    first.schedule.status = PathStatus::success;
    first.schedule.points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 1}, {{1, 0, 0}, 2}};
    first.schedule.terminal.position = {1, 0, 0};
    std::size_t work{};
    const auto expand = [&] { ++work; };
    auto second = first;
    require(identicalReservationForecast(first, second, expand),
            "identical forecast retained once");
    second.canWait = true;
    require(!identicalReservationForecast(first, second, expand),
            "wait capability is part of identity");
    second = first;
    second.execution.revision = 1;
    require(!identicalReservationForecast(first, second, expand),
            "captured revision is part of identity");
    second = first;
    second.schedule.terminal.forward = {0, 1, 0};
    require(!identicalReservationForecast(first, second, expand),
            "terminal facing is part of identity");
    second = first;
    second.observed.acceleration = {1, 0, 0};
    require(!identicalReservationForecast(first, second, expand),
            "physical observation is part of identity");
    second = first;
    second.schedule.points.front().seconds = -0.;
    require(!identicalReservationForecast(first, second, expand), "timestamp identity is bitwise");
    second = first;
    second.schedule.points.front().position.x = -0.F;
    require(!identicalReservationForecast(first, second, expand), "position identity is bitwise");
    require(work > 0, "identity comparisons consume query work");
}
template <class Context, class Domain>
void constrainedPairBounds(Context& context,
                           ReservationPairCostBounds& bounds,
                           Domain& domain,
                           typename Domain::Node& node) {
    node.options = {{0, 2}, {0, 2}};
    context.assignCost(node);
    require(domain.prepare(context, node) == 11.,
            "propagated departure minima strengthen the bound beyond obsolete initial departures");
    node.options = {{0, 0}, {0, 0}};
    context.assignCost(node);
    require(domain.prepare(context, node) == 7.,
            "a tightened departure estimate cannot poison an unconstrained sibling");
    for (std::size_t minimumA = 0; minimumA <= 5; ++minimumA)
        for (std::size_t minimumB = 0; minimumB <= 5; ++minimumB) {
            std::optional<double> optimum;
            for (std::size_t first = minimumA; first <= 5; ++first)
                for (std::size_t second = minimumB; second <= 5; ++second)
                    if (!context.conflict(0, {0, first}, 1, {0, second})) {
                        const double candidate =
                            context.cost(0, {0, first}) + context.cost(1, {0, second});
                        if (!optimum || candidate < *optimum)
                            optimum = candidate;
                    }
            require(bounds.estimate(context, 0, 1, {0, minimumA}, {0, minimumB}) == optimum,
                    "constrained pair estimate agrees with exhaustive departure enumeration");
        }
}
template <class Domain = ReservationCbsRelativeDomain>
void pairBound() {
    auto* memory = std::pmr::get_default_resource();
    std::size_t work{}, admitted{};
    const auto earliest = [](std::size_t,
                             std::optional<CbsOption>,
                             std::span<const CbsFixedOccupancy>,
                             std::optional<CbsOption> minimum,
                             std::optional<std::size_t> route = std::nullopt) {
        return std::optional<CbsOption>{minimum.value_or(CbsOption{route.value_or(0), 0})};
    };
    std::size_t oracleCalls{};
    const auto conflict = [&](std::size_t, CbsOption a, std::size_t, CbsOption b) {
        ++oracleCalls;
        const auto difference = static_cast<int>(a.tick) - static_cast<int>(b.tick);
        return a.route == 0 && difference >= -2 && difference <= 2 ? std::optional<double>{0}
                                                                   : std::nullopt;
    };
    const auto cost = [](std::size_t, CbsOption option) {
        return 2. + double(option.tick) + 10. * double(option.route);
    };
    CbsSearchContext context{std::size_t{2},
                             std::size_t{1},
                             admitted,
                             memory,
                             earliest,
                             conflict,
                             cost,
                             [&] { ++work; },
                             [](std::span<const CbsOption>) {}};
    ReservationPairCostBounds bounds(5, memory);
    require(bounds.estimate(context, 0, 1, {0, 0}, {0, 0}) == 7.,
            "nearest exclusion exit is an admissible pair cost");
    require(bounds.estimate(context, 0, 1, {1, 0}, {0, 0}) == 14.,
            "cache collision preserves route identity");
    require(bounds.estimate(context, 0, 1, {0, 0}, {0, 0}) == 7.,
            "evicted bound is recomputed without semantic change");
    require(work > 0, "pair bounds consume common query work");
    ReservationPairCostBounds capped(5, memory);
    require(capped.estimate(context, 0, 1, {0, 0}, {0, 0}, 6.) == 6.,
            "bounded pair estimate remains admissible before the first collision escape");
    const auto cappedCalls = oracleCalls;
    require(capped.estimate(context, 0, 1, {0, 0}, {0, 0}, 5.) == 6. && oracleCalls == cappedCalls,
            "a retained partial bound eliminates a tighter dominated estimate without geometry");
    require(capped.estimate(context, 0, 1, {0, 0}, {0, 0}) == 7.,
            "partial bound cannot poison the cache of exact estimates");
    const auto latest = [](std::size_t,
                           std::optional<CbsOption>,
                           std::span<const CbsFixedOccupancy>,
                           std::optional<CbsOption>,
                           std::optional<std::size_t> route = std::nullopt) {
        return std::optional<CbsOption>{{route.value_or(0), 5}};
    };
    CbsSearchContext expired{std::size_t{2},
                             std::size_t{1},
                             admitted,
                             memory,
                             latest,
                             conflict,
                             cost,
                             [&] { ++work; },
                             [](std::span<const CbsOption>) {}};
    ReservationPairCostBounds exhausted(5, memory);
    require(!exhausted.estimate(expired, 0, 1, {0, 0}, {0, 0}),
            "exhausted unary departure windows remain infeasible, not an infinite cost");
    // The other catalog choices cost at least 10 more seconds even without waiting.
    // They cannot reduce the already certified 7-second pair bound. Collision work
    // must stay independent of their number, while the bound retains its exact value.
    std::array<NavigationPreparedReservation, 4> alternatives;
    std::array<NavigationPreparedReservationCatalog, 2> catalogs{{{alternatives}, {alternatives}}};
    Domain domain(motion_detail::ReservationCandidateView(catalogs), 5, memory);
    typename Domain::Node node(memory);
    node.options = {{0, 0}, {0, 0}};
    node.constraints.routes = {15, 15};
    context.assignCost(node);
    oracleCalls = 0;
    const auto relaxed = domain.prepare(context, node);
    require(relaxed && *relaxed >= node.cost && *relaxed <= 7.,
            "catalog bound remains admissible against the exhaustive two-agent optimum");
    std::cout << "catalog bound collision calls=" << oracleCalls << '\n';
    require(oracleCalls < 10, "unresolved catalog bounds do not monopolize collision work");
    node.constraints.routes = {1, 1};
    require(domain.prepare(context, node) == 7.,
            "fixed routes retain the stronger physical pair bound");
    constrainedPairBounds(context, bounds, domain, node);
}
void catalogEligibility() {
    NavigationPreparedReservation route;
    route.schedule.points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 1}, {{1, 0, 0}, 2}};
    std::vector<NavigationPreparedReservation> routes(64, route);
    std::array<NavigationPreparedReservationCatalog, 1> catalogs{{{routes}}};
    require(ReservationDelayBands::supported(
                motion_detail::ReservationCandidateView(catalogs), 8, .5, 6, 0, [] {}),
            "64 route identities fit the full mask without an overflowing shift");
    routes.push_back(route);
    catalogs[0].routes = routes;
    require(!ReservationDelayBands::supported(
                motion_detail::ReservationCandidateView(catalogs), 8, .5, 6, 0, [] {}),
            "larger route catalogs retain the general search domain");
    const double origin = std::ldexp(1., 49);
    std::array<NavigationPreparedReservation, 2> translated{route, route};
    for (auto& agent : translated)
        for (auto& point : agent.schedule.points)
            point.seconds += origin;
    require(
        !ReservationDelayBands::supported(
            motion_detail::ReservationCandidateView(translated), 8, 1, origin + 10, origin, [] {}),
        "objective sum exactness is guarded as well as pairwise timestamp exactness");
}
void eligibility() {
    std::array<NavigationPreparedReservation, 1> agents;
    auto& points = agents[0].schedule.points;
    points = {{{0, 0, 0}, 0}, {{1, 0, 0}, 1}, {{1, 0, 0}, 2}};
    const motion_detail::ReservationCandidateView view(agents);
    require(ReservationDelayBands::supported(view, 8, .5, 6, 0, [] {}),
            "dyadic fixed-route domain selected");
    require(!ReservationDelayBands::supported(view, 8, .1, 6, 0, [] {}),
            "unsafe departure quantum keeps the complete general domain");
    points[1].seconds = .1;
    require(!ReservationDelayBands::supported(view, 8, .5, 6, 0, [] {}),
            "unsafe shifted timestamp lattice keeps general domain");
    points[1].seconds = 1;
    points.back().position = {2, 0, 0};
    require(!ReservationDelayBands::supported(view, 8, .5, 6, 0, [] {}),
            "moving final segment cannot be treated as held tail");
}
} // namespace
namespace cbs_test {
void budgetContracts();
}
int main() {
    try {
        boundsAndPartition();
        finiteObjective();
        eligibility();
        catalogEligibility();
        forecastIdentity();
        cbs_test::relative_band::verify();
        cbs_test::relative_cache_sparse::verify();
        relative_contract_test::verify();
        relative_packed_test::verify();
        cbs_test::constraint_no_clone::verify();
        cbs_test::constraint_no_clone::matrix<ReservationBoundedInt8DifferenceBoundsLayout>();
        cbs_test::byte_admission::verify();
        cbs_test::constraint_admission::substitutions();
        pairBound();
        cbs_test::closed_influence::finite(ReservationDenseDifferenceBoundsLayout{});
        cbs_test::closed_influence::finite(ReservationZeroDiagonalDifferenceBoundsLayout{});
        cbs_test::closed_influence::finite(ReservationBoundedInt16DifferenceBoundsLayout{});
        cbs_test::closed_influence::finite(ReservationBoundedInt8DifferenceBoundsLayout{});
        cbs_test::closed_influence::overlappingGlobalBounds();
        cbs_test::pair_matching::substitutions();
        cbs_test::canonical_objective::verify();
        cbs_test::relative_time_admission::verify();
        cbs_test::disjoint_groups::substitutions();
        pairBound<
            ReservationCbsRelativeStorageDomain<ReservationZeroDiagonalDifferenceBoundsLayout,
                                                cbs_test::pair_matching::ForwardedMatching>>();
        pairBound<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt16DifferenceBoundsLayout,
                                                cbs_test::pair_matching::ForwardedMatching>>();
        pairBound<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt16DifferenceBoundsLayout>>();
        pairBound<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt8DifferenceBoundsLayout,
                                                cbs_test::pair_matching::ForwardedMatching>>();
        pairBound<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt8DifferenceBoundsLayout>>();
        cbs_test::boundAdmission();
        cbs_test::contact_phase::verify();
        cbs_test::route_mask_storage::verify();
        cbs_test::route_support::masks();
        verifyCbsPairCostSupport();
        cbs_test::route_support::normalization();
        cbs_test::route_support::normalization<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt16DifferenceBoundsLayout>>();
        cbs_test::route_support::normalization<
            ReservationCbsRelativeStorageDomain<ReservationBoundedInt8DifferenceBoundsLayout,
                                                CbsDefaultPairMatching,
                                                ReservationCertifiedByteRouteMasks>>();
        cbs_test::pair_cost_bound::verify();
        cbs_test::pair_escape::verify();
        cbs_test::fixed_pair_envelope::verify();
        cbs_test::route_pair_envelope::verify();
        cbs_test::full_mask_probe::verify();
        cbs_test::pair_minimum::verify();
        cbs_test::paid_estimate::verify();
        cbs_test::minimum_composition::verify();
        cbs_test::compact_pair_cache::verify();
        cbs_test::pair_slot::verify();
        cbs_test::cache_key_layout::verify();
        cbs_test::pair_metadata::verify();
        cbs_test::pair_positive_observation::verify();
        static_cast<void>(cbs_test::greedy_group_loss::verify());
        cbs_test::pair_work_eligibility::verify();
        cbs_test::assignment_bound_refinement::verify();
        cbs_test::triangle_free_cycle::verify();
        cbs_test::assignment_bound_protocol::verify();
        cbs_test::integer_weight_bound::verify();
        cbs_test::graph_bound_composition::verify();
        cbs_test::refinement_composition::verify();
        cbs_test::pair_retained_identity::verify();
        cbs_test::pair_cycle_retention::verify();
        cbs_test::inheritedLowerBoundContract();
        cbs_test::inheritedLowerBoundSearch();
        cbs_test::integral_clique_floor::verify();
        cbs_test::integral_clique_cost::verify();
        cbs_test::integral_clique_matching::verify();
        cbs_test::admitted_pair_history::verify();
        cbs_test::integral_clique_transitions::verify();
        cbs_test::node_retention::verify();
        cbs_test::open_queue::verify();
        cbs_test::search_composition::verify();
        cbs_test::bounded_open::verify();
        cbs_test::bounded_numeric::verify();
        cbs_test::bounded_search::verify();
        cbs_test::pair_history_extent::verify();
        cbs_test::selectionCertificates();
        cbs_test::conflictSelection();
        cbs_test::timeDomainAdmission();
        cbs_test::outputByteExtent();
        cbs_test::outputAdmissionLifetime();
        cbs_test::outputAdmissionRefusal();
        cbs_test::outputPayloadOwnership();
        cbs_test::outputScratchRefusal();
        cbs_test::fixedEndpointCertificates();
        cbs_test::fixedEndpointCapabilities();
        cbs_test::fixedEndpointPairAccounting();
        cbs_test::occupancyDiagnostics();
        cbs_test::occupancyOrderAndCharges();
        cbs_test::physicalOccupancyCertificates();
        cbs_test::retainedCapacityOwnership();
        cbs_test::retainedCapacityRefusal();
        cbs_test::retainedCapacityAllocationOrder();
        cbs_test::trajectoryCaptureOwnership();
        cbs_test::trajectoryCaptureFailures();
        cbs_test::pairGeometryAndDiagnostics();
        cbs_test::pairWitnessCertificates();
        cbs_test::pairEnrichmentCertificates();
        cbs_test::departureWaitCapabilities();
        cbs_test::departureFiniteContracts();
        cbs_test::departureChargesAndControl();
        cbs_test::departure_search::verify();
        cbs_test::searchWorkAdmission();
        cbs_test::budgetContracts();
        cbs_test::searchWorkOwnership();
        cbs_test::searchArrivalObjective();
        cbs_test::searchPointCapacity();
        cbs_test::searchMemoryComposition();
        cbs_test::searchMemoryRefusal();
        cbs_test::searchMemoryLifetime();
        std::cout << "CBS domain guards and exact partition passed\n";
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
