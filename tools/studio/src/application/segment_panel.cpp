// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "view.h"
#include <imgui.h>
#include <algorithm>

namespace rgn::studio {
const char* commandName(MovementCommandKind kind) noexcept {
    switch (kind) {
        case MovementCommandKind::begin:
            return "debut";
        case MovementCommandKind::advance:
            return "avance";
        case MovementCommandKind::transition:
            return "jonction";
        case MovementCommandKind::retarget:
            return "reciblage";
        case MovementCommandKind::interrupt:
            return "demande d'arret";
    }
    return "inconnue";
}
const char* receiptName(ExecutionReceiptStatus status) noexcept {
    switch (status) {
        case ExecutionReceiptStatus::applied:
            return "applique";
        case ExecutionReceiptStatus::declined:
            return "refuse";
        case ExecutionReceiptStatus::unknown:
            return "inconnu";
    }
    return "inconnu";
}

namespace {
const char* refusalName(MovementRefusal cause) noexcept {
    switch (cause) {
        case MovementRefusal::duration:
            return "duree";
        case MovementRefusal::range:
            return "portee";
        case MovementRefusal::velocity:
            return "vitesse";
        case MovementRefusal::acceleration:
            return "acceleration";
        case MovementRefusal::launch:
            return "depart";
        case MovementRefusal::landing:
            return "reception";
        case MovementRefusal::support:
            return "appui";
        case MovementRefusal::collision:
            return "collision";
        case MovementRefusal::capability:
            return "capacite";
        case MovementRefusal::coverage:
            return "couverture";
        case MovementRefusal::endpoint:
            return "extremite";
        case MovementRefusal::none:
            return "motif absent";
    }
    return "inconnu";
}
const char* differenceName(SegmentDifference::Cause cause) noexcept {
    using Cause = SegmentDifference::Cause;
    switch (cause) {
        case Cause::command:
            return "commande";
        case Cause::receipt:
            return "recu";
        case Cause::observation:
            return "observation";
        case Cause::length:
            return "longueur";
    }
    return "inconnu";
}
void selectIndex(const char* label, std::size_t& index, std::size_t count) {
    index = std::min(index, count - 1);
    ImGui::PushID(label);
    if (ImGui::ArrowButton("previous", ImGuiDir_Left) && index)
        --index;
    ImGui::SameLine();
    if (ImGui::ArrowButton("next", ImGuiDir_Right) && index + 1 < count)
        ++index;
    ImGui::SameLine();
    ImGui::Text("%s %zu / %zu", label, index + 1, count);
    ImGui::PopID();
}
void options(const SegmentInspection& detail, std::size_t edge) {
    const auto path = detail.path();
    const auto* target = path.empty() ? nullptr : &path[edge + 1];
    const auto from = target ? path[edge].state : detail.options().front().from;
    const auto expanded = ImGui::TreeNode("Offres examinees");
    std::size_t accepted{}, refused{};
    bool matched = false;
    for (const auto& option : detail.options()) {
        if (option.from != from)
            continue;
        const bool chosen = target && option.score && option.target == target->state
                            && option.action == target->action;
        matched |= chosen;
        if (option.score)
            ++accepted;
        else
            ++refused;
        if (!expanded && !chosen)
            continue;
        const auto model = option.model.empty() ? std::string_view{"?"} : option.model;
        const auto point = option.destination;
        ImGui::TextWrapped("%s %.*s (%.3g, %.3g, %.3g)",
                           chosen         ? "Retenu"
                           : option.score ? "Admis"
                                          : "Refuse",
                           int(model.size()),
                           model.data(),
                           point.x,
                           point.y,
                           point.z);
        if (option.score)
            ImGui::Text("Cout %.6g", *option.score);
        else
            ImGui::Text("Motif %s", refusalName(option.refusal));
    }
    if (expanded)
        ImGui::TreePop();
    ImGui::TextWrapped("%zu offres admises et %zu refusees", accepted, refused);
    if (target && !matched)
        ImGui::TextWrapped("Offre retenue non enregistree");
}
void effects(const SegmentInspection& detail, std::size_t phase) {
    const InspectedEffect* latest{};
    const InspectedEffect* deviation{};
    for (const auto& effect : detail.effects()) {
        if (effect.phase != phase)
            continue;
        latest = &effect;
        if (effect.deviation && !deviation)
            deviation = &effect;
    }
    if (const auto& pending = detail.pending(); pending && pending->phase == phase)
        ImGui::TextWrapped("Commande %llu en attente de confirmation",
                           static_cast<unsigned long long>(pending->sequence));
    if (latest) {
        ImGui::TextWrapped("Dernier recu %llu | %s | %s",
                           static_cast<unsigned long long>(latest->sequence),
                           commandName(latest->kind),
                           receiptName(latest->status));
        const auto& position = latest->observed.position;
        ImGui::TextWrapped("Observation %llu (%.4g, %.4g, %.4g), vitesse %.4g",
                           static_cast<unsigned long long>(latest->version),
                           position.x,
                           position.y,
                           position.z,
                           latest->observed.velocity.length());
    } else
        ImGui::TextWrapped("Aucun recu confirme pour ce segment");
    if (deviation)
        ImGui::TextWrapped("Premier ecart au modele | observation %llu",
                           static_cast<unsigned long long>(deviation->version));
}
}
void Workspace::drawInspection(const JourneyReport& report) {
    const auto& detail = *report.inspection;
    if (detail.truncated())
        ImGui::TextWrapped("Capture incomplete | limite de stockage");
    if (report.search.incompleteCoverage)
        ImGui::TextWrapped("Couverture de recherche partielle");
    if (detail.phases().empty()) {
        ImGui::TextWrapped("%zu offres enregistrees | guide indisponible", detail.options().size());
        if (!detail.options().empty() && detail.path().size() != 1
            && report.phase != JourneyPhase::planning) {
            ImGui::TextWrapped("Premier etat examine");
            options(detail, 0);
        }
        return;
    }
    selectIndex("Segment", selectedPhase_, detail.phases().size());
    const auto& phase = detail.phases()[selectedPhase_];
    const auto model = phase.model.empty() ? std::string_view{"?"} : phase.model;
    ImGui::TextWrapped("Guide %.*s | %.4g s", int(model.size()), model.data(), phase.duration);
    ImGui::TextWrapped("Depart (%.3g, %.3g, %.3g) vers (%.3g, %.3g, %.3g)",
                       phase.from.position.x,
                       phase.from.position.y,
                       phase.from.position.z,
                       phase.to.position.x,
                       phase.to.position.y,
                       phase.to.position.z);
    effects(detail, selectedPhase_);
    if (detail.path().size() > 1) {
        const auto& settings = journey_.settings();
        const auto mode = settings.routePreference;
        const char* objective = !mode                                        ? "modele"
                                : mode->mode == MovementRouteMode::fastest   ? "temps"
                                : mode->mode == MovementRouteMode::clearance ? "degagement"
                                                                             : "equilibre";
        ImGui::TextWrapped("%s | objectif %s | cout du chemin %.6g",
                           settings.strategy.c_str(),
                           objective,
                           report.search.cost);
        if (!phase.graphEdge) {
            ImGui::TextWrapped("Guide transforme | graphe initial separe");
            selectIndex("Lien initial", selectedEdge_, detail.path().size() - 1);
        }
        options(detail, phase.graphEdge.value_or(selectedEdge_));
    } else
        ImGui::TextWrapped("Chemin initial indisponible");
    const bool finished = report.phase == JourneyPhase::arrived
                          || report.phase == JourneyPhase::stopped
                          || report.phase == JourneyPhase::failed;
    const bool complete = finished && !detail.truncated() && !detail.pending();
    if (reference_ && referenceAttempt_ != report.search.revision) {
        const auto diff = reference_->compare(detail.effects(), complete);
        if (diff)
            ImGui::TextWrapped("Premier ecart de rejeu | %s %zu | segment %zu",
                               differenceName(diff->cause),
                               diff->index + 1,
                               diff->phase + 1);
        else
            ImGui::TextWrapped("%s",
                               complete ? "Rejeu identique sur les champs compares"
                                        : "Aucun ecart dans le prefixe disponible");
    } else
        ImGui::TextWrapped("%s", reference_ ? "Trajet de reference" : "Rejeu sans reference");
    if (complete && !detail.effects().empty() && ImGui::Button("Memoriser ce trajet")) {
        try {
            reference_.emplace(detail.effects(), journey_.settings().maximumInspectionBytes);
            referenceAttempt_ = report.search.revision;
            referenceFailed_ = false;
        } catch (...) {
            referenceFailed_ = true;
        }
    }
    if (reference_ && ImGui::Button("Effacer la reference"))
        reference_.reset();
    if (referenceFailed_)
        ImGui::TextWrapped("Memoire insuffisante pour la reference");
}
}
