#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_build.h>
#include <beyond_the_stars/engine/streaming/ground/ground_navigation_stream_state.h>
#include <beyond_the_stars/navigation/ground/ground_navigation_provider.h>

#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <stdexcept>
#include <stop_token>
#include <thread>
#include <utility>
#include <vector>

namespace beyond_the_stars {

void GroundNavigationStream::Implementation::startRefinement(
    std::vector<RefinementInput> refinements,
    const GroundBuildSettings& buildSettings,
    bool asynchronous) {
    if (!refinements.empty()) {
        auto refine = [state = this, inputs = std::move(refinements), buildSettings](
                          std::stop_token stopToken) mutable {
            try {
                struct BuiltRefinement {
                    RefinementInput input;
                    std::shared_ptr<GroundNavigationProvider> provider;
                };
                std::vector<BuiltRefinement> completed;
                completed.reserve(inputs.size());
                std::vector<engine::ground_streaming_detail::TileBuild> detailed(inputs.size());
                engine::ground_streaming_detail::parallelForTiles(
                    inputs.size(), stopToken, [&](std::size_t index) {
                        try {
                            detailed[index] = engine::ground_streaming_detail::buildTile(
                                inputs[index].tile, buildSettings, state->retainedBudget);
                        } catch (...) {
                            detailed[index] = {};
                        }
                    });
                for (std::size_t index = 0; index < inputs.size(); ++index) {
                    if (detailed[index].status
                        == engine::ground_streaming_detail::TileBuildStatus::ready)
                        completed.push_back(
                            {std::move(inputs[index]), std::move(detailed[index].provider)});
                    else {
                        const auto failure =
                            detailed[index].failureStatus == GroundBuildStatus::budgetExceeded
                                ? GroundStreamingStatus::budgetExceeded
                                : GroundStreamingStatus::buildFailed;
                        auto expected = GroundStreamingStatus::success;
                        // Report the first failed tile in input order, not whichever worker ends
                        // last.
                        state->refinementStatus.compare_exchange_strong(
                            expected, failure, std::memory_order_acq_rel);
                    }
                }
                {
                    auto graphTransaction = state->planner.beginGraphTransaction();
                    std::scoped_lock lock(state->mutationMutex);
                    auto candidateTiles = state->tiles;
                    bool changed{};
                    for (BuiltRefinement& item : completed) {
                        const auto existing = candidateTiles.find(item.input.tile.coordinate);
                        if (existing == candidateTiles.end()
                            || existing->second.revision != item.input.revision
                            || existing->second.geometryFingerprint != item.input.tile.fingerprint
                            || existing->second.settingsFingerprint
                                   != item.input.settingsFingerprint)
                            continue;
                        if (!state->planner.replaceProvider(existing->second.providerId,
                                                            item.provider))
                            throw std::runtime_error("Ground refinement replacement failed");
                        existing->second.provider = std::move(item.provider);
                        existing->second.detailed = true;
                        changed = true;
                    }
                    if (changed) {
                        auto candidatePortals =
                            state->rebuildPortals(candidateTiles, buildSettings);
                        graphTransaction.commit();
                        state->tiles.swap(candidateTiles);
                        state->portalTransitions.swap(candidatePortals);
                        state->recomputeSummary();
                        // Refinement changes query data even when source geometry is unchanged.
                        // Publish the cache token only after the complete replacement succeeds.
                        state->publishedRevision.fetch_add(1, std::memory_order_release);
                    }
                }
            } catch (...) {
                // Includes result buffers, graph preparation and publication, not just buildTile.
                // This handler must not allocate: an exception must never escape std::jthread.
                state->refinementStatus.store(GroundStreamingStatus::publicationFailed,
                                              std::memory_order_release);
            }
            state->pendingRefinements.store(0, std::memory_order_release);
        };
        refinementStatus.store(GroundStreamingStatus::success, std::memory_order_release);
        try {
            refinement = std::jthread(std::move(refine));
        } catch (...) {
            refinementStatus.store(GroundStreamingStatus::publicationFailed,
                                   std::memory_order_release);
            pendingRefinements.store(0, std::memory_order_release);
        }
        if (!asynchronous && refinement.joinable())
            refinement.join();
    }
}

} // namespace beyond_the_stars
