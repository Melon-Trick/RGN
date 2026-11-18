// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "view.h"
#include <imgui.h>

namespace rgn::studio {
namespace {
const char* eligibilityName(DestinationEligibility eligibility) {
    switch (eligibility) {
        case DestinationEligibility::reachable:
            return "Accessible";
        case DestinationEligibility::excluded:
            return "Exclue";
        case DestinationEligibility::absent:
            return "Absente";
        case DestinationEligibility::unreachable:
            return "Inaccessible";
    }
    return "Inconnue";
}
const char* rankingProblem(const NavigationProblem& problem) {
    if (problem.source == SearchSourceStatus::missingData)
        return "Donnees du monde manquantes";
    switch (problem.issue) {
        case NavigationIssue::workLimit:
            return "Budget de travail atteint";
        case NavigationIssue::memoryLimit:
        case NavigationIssue::allocationFailure:
            return "Limite de memoire";
        case NavigationIssue::stale:
            return "Observation perimee, relancer le classement";
        case NavigationIssue::invalidInput:
        case NavigationIssue::invalidSettings:
            return "Verifier positions, domaines et couts";
        default:
            return "Classement ou selection refuse";
    }
}
}
void Workspace::drawDestinations(const JourneyReport& report) {
    if (!ImGui::CollapsingHeader("Destinations"))
        return;
    const auto& scene = scene_.definition();
    const bool mixed = scene.domain == SceneDomain::mixed;
    if (destinationDraftRevision_ != scene_.revision()) {
        const auto domain = scene.domain == SceneDomain::volume ? NavigationSourceDomain::volume
                                                                : NavigationSourceDomain::ground;
        const auto middle = (scene.spawn + scene.goal) * .5;
        const auto& mixedSettings = journey_.settings().mixed;
        destinationDraft_ = {{{scene.goal, domain},
                              {scene.spawn, domain},
                              {mixedSettings ? mixedSettings->ports.back().airborne : middle,
                               mixed ? NavigationSourceDomain::volume : domain,
                               false}}};
        destinationDraftRevision_ = scene_.revision();
    }
    const bool active = report.pending || report.phase == JourneyPhase::executing
                        || report.phase == JourneyPhase::stopping;
    ImGui::BeginDisabled(active);
    for (std::size_t index = 0; index < destinationDraft_.size(); ++index) {
        auto& input = destinationDraft_[index];
        ImGui::PushID(static_cast<int>(index));
        ImGui::Text("Destination %zu", index + 1);
        ImGui::SameLine();
        ImGui::Checkbox("Inclure", &input.allowed);
        if (mixed) {
            int domain = input.domain == NavigationSourceDomain::ground ? 0 : 1;
            if (ImGui::Combo("Domaine", &domain, "Ground\0Volume\0"))
                input.domain =
                    domain == 0 ? NavigationSourceDomain::ground : NavigationSourceDomain::volume;
        }
        std::array coordinates{input.position.x, input.position.y, input.position.z};
        if (ImGui::InputScalarN("Position locale",
                                ImGuiDataType_Double,
                                coordinates.data(),
                                static_cast<int>(coordinates.size())))
            input.position = {coordinates[0], coordinates[1], coordinates[2]};
        ImGui::InputDouble("Cout terminal", &input.terminalCost);
        ImGui::PopID();
    }
    if (ImGui::Button("Classer les destinations"))
        journey_.requestDestinations(destinationDraft_);
    ImGui::EndDisabled();
    const auto ranking = journey_.destinationRanking();
    if (!ranking)
        return;
    if (ranking->problem.issue != NavigationIssue::none)
        ImGui::TextUnformatted(rankingProblem(ranking->problem));
    if (ranking->entries.empty())
        return;
    ImGui::Text("Travail %llu | Pic de recherche %zu o",
                static_cast<unsigned long long>(ranking->report.work),
                ranking->report.peakRankingBytes);
    if (!ImGui::BeginTable("Classement", 5, ImGuiTableFlags_BordersInnerH))
        return;
    ImGui::TableSetupColumn("Destination");
    ImGui::TableSetupColumn("Acces");
    ImGui::TableSetupColumn("Trajet");
    ImGui::TableSetupColumn("Total");
    ImGui::TableSetupColumn("Selection");
    ImGui::TableHeadersRow();
    for (const auto& row : ranking->entries) {
        const auto id = row.candidate.id;
        const auto& candidate = ranking->candidates[id - 1];
        const auto& position = candidate.position;
        ImGui::PushID(static_cast<int>(id));
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("%llu %s [%.3g, %.3g, %.3g]",
                    static_cast<unsigned long long>(id),
                    candidate.domain == NavigationSourceDomain::ground ? "Ground" : "Volume",
                    position.x,
                    position.y,
                    position.z);
        ImGui::TableSetColumnIndex(1);
        ImGui::TextUnformatted(eligibilityName(row.eligibility));
        ImGui::TableSetColumnIndex(2);
        if (row.costs)
            ImGui::Text("%.6g", row.costs->route);
        ImGui::TableSetColumnIndex(3);
        if (row.costs)
            ImGui::Text("%.6g", row.costs->total);
        ImGui::TableSetColumnIndex(4);
        if (row.eligibility == DestinationEligibility::reachable) {
            ImGui::BeginDisabled(active || !ranking->selectable);
            if (ImGui::SmallButton("Preparer"))
                journey_.requestDestination(id);
            ImGui::EndDisabled();
        }
        ImGui::PopID();
    }
    ImGui::EndTable();
}
}
