#include <beyond_the_stars/motion/trajectory/smoothing_mode.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <imgui.h>

#include <bts_editor/application.h>

#include "beyond_the_stars/motion/control/navigation_moving_formation.h"
#include "beyond_the_stars/planning/coordination/navigation_formation.h"
#include "bts_editor/formation_program.h"

namespace bts_editor {
namespace {
bool movingControls(FormationProgram& program) {
    using namespace beyond_the_stars;
    bool changed = ImGui::Checkbox("Maintenir la formation en mouvement", &program.moving);
    if (!program.moving)
        return changed;
    auto& motion = program.motion;
    int execution = static_cast<int>(motion.executionMode), mode = static_cast<int>(motion.mode);
    if (ImGui::Combo("Progression commune", &execution, "Arrets aux reperes\0Continue\0")) {
        motion.executionMode = static_cast<NavigationMovingFormationExecution>(execution);
        changed = true;
    }
    if (ImGui::Combo("Adaptation au terrain", &mode, "Rigide\0Adaptative\0")) {
        motion.mode = static_cast<NavigationMovingFormationMode>(mode);
        changed = true;
    }
    const auto quota = [&](const char* label, std::size_t& target) {
        auto value = static_cast<std::uint64_t>(target);
        if (ImGui::InputScalar(label, ImGuiDataType_U64, &value) && value > 0) {
            target = static_cast<std::size_t>(value);
            changed = true;
        }
    };
    changed |= ImGui::DragFloat("Portee des sondes", &motion.maximumProbeDistance, .1F, .01F, 100);
    changed |= ImGui::DragFloat("Precision largeur", &motion.probeResolution, .001F, .001F, 10);
    changed |= ImGui::DragFloat("Anticipation", &motion.lookAheadDistance, .1F, 0, 100);
    quota("Reperes maximum", motion.maximumFrames);
    quota("Controles maximum", motion.maximumChecks);
    quota("Tentatives de ralentissement", motion.maximumRetimingPasses);
    changed |= ImGui::SliderFloat("Facteur de ralentissement", &motion.retimingScale, .05F, .95F);
    if (ImGui::TreeNode("Courbe commune")) {
        auto& fitting = motion.fitting;
        auto& smoothing = motion.smoothing;
        int curve = static_cast<int>(smoothingCurve(smoothing.mode));
        int optimizer = static_cast<int>(smoothingOptimizer(smoothing.mode));
        const bool curveChanged =
            ImGui::Combo("Courbe",
                         &curve,
                         "Polyligne\0Hermite cubique\0Catmull-Rom centripete\0Spline naturelle\0");
        const bool optimizerChanged =
            ImGui::Combo("Optimisation", &optimizer, "Aucune\0Coordonnees\0Gradient\0");
        if ((curveChanged || optimizerChanged) && curve >= 0 && curve <= 3 && optimizer >= 0
            && optimizer <= 2) {
            smoothing.mode = smoothingMode(static_cast<SmoothingCurve>(curve),
                                           static_cast<SmoothingOptimizer>(optimizer));
            changed = true;
        }
        changed |= ImGui::DragFloat("Marge de courbe", &fitting.agentRadius, .01F, 0, 10);
        changed |= ImGui::SliderFloat("Tangentes", &fitting.tangentScale, 0, 2);
        changed |= ImGui::DragFloat("Corde maximale", &fitting.maximumChordLength, .05F, .001F, 10);
        changed |= ImGui::DragFloat(
            "Deviation maximale", &fitting.maximumCurveDeviation, .001F, .0001F, 1);
        quota("Echantillons maximum", fitting.maximumSamples);
        quota("Reparations maximum", fitting.maximumRepairIterations);
        changed |= ImGui::DragFloat(
            "Deplacement des noeuds", &smoothing.maximumKnotOffset, .01F, .001F, 10);
        changed |=
            ImGui::DragFloat("Degagement souhaite", &smoothing.preferredClearance, .1F, 0, 100);
        changed |= ImGui::DragFloat("Poids courbure", &smoothing.curvatureWeight, .1F, 0, 100);
        changed |= ImGui::DragFloat("Poids degagement", &smoothing.clearanceWeight, .1F, 0, 100);
        int iterations = static_cast<int>(smoothing.iterations);
        if (ImGui::SliderInt("Iterations", &iterations, 1, 64)) {
            smoothing.iterations = static_cast<decltype(smoothing.iterations)>(iterations);
            changed = true;
        }
        ImGui::TreePop();
    }
    if (ImGui::Button("Ajouter un repere") && program.guide.size() < motion.maximumFrames) {
        program.guide.push_back(program.guide.empty() ? program.frame : program.guide.back());
        changed = true;
    }
    for (std::size_t i = 0; i < program.guide.size();) {
        ImGui::PushID(static_cast<int>(i));
        auto& frame = program.guide[i];
        changed |= ImGui::DragFloat3("Repere", &frame.translation.x, .1F);
        changed |= ImGui::DragFloat3("Avant", &frame.forward.x, .01F);
        changed |= ImGui::DragFloat3("Haut", &frame.up.x, .01F);
        const bool remove = ImGui::Button("Supprimer le repere");
        ImGui::PopID();
        if (remove) {
            program.guide.erase(program.guide.begin() + static_cast<std::ptrdiff_t>(i));
            changed = true;
        } else
            ++i;
    }
    return changed;
}
} // namespace

void drawFormationControls(Application& app) {
    if (!ImGui::TreeNode("Formation du groupe"))
        return;
    auto& program = app.document.formation;
    auto& settings = program.settings;
    bool changed = ImGui::Checkbox("Rejoindre les places", &program.enabled);
    if (changed && program.enabled) {
        app.document.reservationsEnabled = true;
        app.document.reservationRecovery.delay().orders(8);
    }
    changed |= movingControls(program);
    int shape = static_cast<int>(settings.shape);
    if (ImGui::Combo("Disposition",
                     &shape,
                     formationNames.data(),
                     static_cast<int>(formationNames.size()))) {
        settings.shape = static_cast<beyond_the_stars::NavigationFormationShape>(shape);
        changed = true;
    }
    changed |= ImGui::DragFloat3("Origine", &program.frame.translation.x, .1F);
    float heading = std::atan2(program.frame.forward.y, program.frame.forward.x);
    if (ImGui::SliderAngle("Rotation", &heading, -180, 180)) {
        program.frame.forward = {std::cos(heading), std::sin(heading), 0};
        program.frame.up = {0, 0, 1};
        changed = true;
    }
    changed |= ImGui::DragFloat("Espacement (m)", &settings.spacing, .1F, .01F, 100);
    changed |=
        ImGui::DragFloat("Largeur disponible (0 = libre)", &settings.corridorWidth, .1F, 0, 100);
    changed |= ImGui::DragFloat("Marge entre places (m)", &settings.clearanceMargin, .05F, 0, 10);
    changed |= ImGui::InputDouble("Cout de changement (s)", &settings.switchPenalty, .1, 1, "%.2f");
    std::uint64_t columns = settings.columns, agents = settings.maximumAgents,
                  slots = settings.maximumSlots, evaluations = settings.maximumEvaluations,
                  assignments = settings.maximumAssignments;
    changed |= ImGui::InputScalar("Colonnes", ImGuiDataType_U64, &columns);
    changed |= ImGui::InputScalar("Plafond agents", ImGuiDataType_U64, &agents);
    changed |= ImGui::InputScalar("Plafond places", ImGuiDataType_U64, &slots);
    changed |= ImGui::InputScalar("Plafond evaluations", ImGuiDataType_U64, &evaluations);
    changed |= ImGui::InputScalar("Affectations candidates", ImGuiDataType_U64, &assignments);
    settings.columns = static_cast<std::size_t>(std::max<std::uint64_t>(1, columns));
    settings.maximumAgents = static_cast<std::size_t>(std::max<std::uint64_t>(1, agents));
    settings.maximumSlots = static_cast<std::size_t>(std::max<std::uint64_t>(1, slots));
    settings.maximumEvaluations = static_cast<std::size_t>(std::max<std::uint64_t>(1, evaluations));
    settings.maximumAssignments = static_cast<std::size_t>(std::max<std::uint64_t>(1, assignments));
    if (settings.shape == beyond_the_stars::NavigationFormationShape::custom) {
        if (ImGui::Button("Ajouter une place") && program.slots.size() < settings.maximumSlots) {
            std::uint64_t id = 1;
            while (std::ranges::any_of(program.slots,
                                       [id](const auto& slot) { return slot.id == id; }))
                ++id;
            program.slots.push_back({id, program.frame.translation, 1.5F});
            changed = true;
        }
        for (std::size_t i = 0; i < program.slots.size();) {
            ImGui::PushID(static_cast<int>(i));
            auto& slot = program.slots[i];
            changed |= ImGui::DragFloat3("Place", &slot.position.x, .1F);
            changed |= ImGui::DragFloat("Rayon disponible", &slot.clearance, .05F, 0, 100);
            const bool remove = ImGui::Button("Retirer");
            ImGui::PopID();
            if (remove) {
                program.slots.erase(program.slots.begin() + static_cast<std::ptrdiff_t>(i));
                changed = true;
            } else
                ++i;
        }
    }
    if (app.runner.current(app.document) && program.enabled) {
        const auto& result = app.runner.formationResult;
        ImGui::Text("%zu places | %.2f ms | %zu evaluations",
                    result.assignments.size(),
                    app.runner.formationMs,
                    result.evaluations);
    }
    if (changed)
        app.changed();
    ImGui::TreePop();
}
} // namespace bts_editor
