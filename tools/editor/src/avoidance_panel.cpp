#include <beyond_the_stars/motion/avoidance/avoidance_motion_algorithm.h>
#include <beyond_the_stars/motion/avoidance/physical_avoidance_intents.h>

#include <algorithm>
#include <cstddef>
#include <imgui.h>

#include <bts_editor/application.h>
#include <bts_editor/avoidance_intents.h>
namespace bts_editor {
void drawAvoidanceMotionControls(Application& app) {
    if (!ImGui::CollapsingHeader("Evitement physique"))
        return;
    auto& policy = app.document.avoidanceMotion;
    bool changed = false;
    int algorithm = static_cast<int>(policy.algorithm);
    if (ImGui::Combo(
            "Contraintes reciproques", &algorithm, "ORCA physique strict\0Freinage reciproque\0")) {
        policy.strategy(
            static_cast<beyond_the_stars::AvoidanceMotionAlgorithm>(std::clamp(algorithm, 0, 1)));
        changed = true;
    }
    int iterations = static_cast<int>(std::min<std::size_t>(policy.maximumIterations, 1000000));
    if (ImGui::InputInt("Iterations physiques max", &iterations)) {
        policy.iterations(static_cast<std::size_t>(std::clamp(iterations, 1, 1000000)));
        changed = true;
    }
    auto& intent = app.document.avoidanceIntents;
    int mode = static_cast<int>(intent.mode);
    if (ImGui::Combo("Admission", &mode, "Reactive seule\0Intentions physiques certifiees\0")) {
        intent.mode = static_cast<AvoidanceIntentMode>(std::clamp(mode, 0, 1));
        changed = true;
    }
    const auto budget = [&](const char* label, std::size_t& value) {
        int amount = static_cast<int>(std::min<std::size_t>(value, 100000000));
        if (ImGui::InputInt(label, &amount)) {
            value = static_cast<std::size_t>(std::clamp(amount, 1, 100000000));
            changed = true;
        }
    };
    if (intent.mode == AvoidanceIntentMode::certifiedRecovery) {
        int forecast = static_cast<int>(intent.settings.forecastAlgorithm);
        if (ImGui::Combo("Prevision", &forecast, "Jusqu a destination\0Arret collectif\0")) {
            intent.settings.forecast(static_cast<beyond_the_stars::AvoidanceForecastAlgorithm>(
                std::clamp(forecast, 0, 1)));
            changed = true;
        }
        budget("Participants max", intent.settings.maximumAgents);
        budget("Pas prevus max", intent.settings.maximumForecastSteps);
        budget("Comparaisons max", intent.settings.maximumPairChecks);
        budget("Memoire previsions (octets)", intent.settings.maximumBytes);
        int retry = static_cast<int>(std::min<std::size_t>(intent.settings.retrySteps, 1000000));
        if (ImGui::InputInt("Pas entre tentatives", &retry)) {
            intent.settings.retry(static_cast<std::size_t>(std::clamp(retry, 0, 1000000)));
            changed = true;
        }
    }
    if (changed)
        app.changed();
}
} // namespace bts_editor
