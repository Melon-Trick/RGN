// Adapted UI composition from the former RGN Studio; see licenses/LEGACY_MIT_LICENSE.
#include "view.h"
#include "scene/preview.h"
#include "simulation/movement_descriptions.h"
#include <imgui.h>
#include <imgui_internal.h>
#include <rgn/version.h>
#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace rgn::studio {
namespace {
void smoothingInspection(const JourneyReport& report, const JourneyControl& journey) {
    if (const auto& settings = journey.configuration().values().smoothing) {
        ImGui::TextUnformatted("Passes de lissage actives");
        for (const auto& key : settings->strategies())
            ImGui::BulletText("%s", key.c_str());
    }
    if (report.smoothing) {
        const auto& stage = *report.smoothing;
        ImGui::TextWrapped("Lissage physique : %s (statut %d)",
                           stage.committed ? "publie" : "refuse",
                           static_cast<int>(stage.report.status));
        ImGui::TextWrapped("Tentatives : %zu ; raccourcis : %zu%s",
                           stage.report.statistics.attempts,
                           stage.report.statistics.shortcuts,
                           stage.report.statistics.attemptLimited ? " ; plafond atteint" : "");
        ImGui::TextWrapped("Travail lissage : %llu", static_cast<unsigned long long>(stage.work));
        ImGui::TextWrapped("%zu passes terminees, %zu remodelages, %zu refuses",
                           stage.report.statistics.completedPasses,
                           stage.report.statistics.reshapes,
                           stage.report.statistics.rejectedReshapes);
    } else
        ImGui::TextWrapped("Lissage physique : %s",
                           journey.settings().smoothing.enabled ? "en attente" : "desactive");
}
const char* commandName(MovementCommandKind kind) noexcept {
    switch (kind) {
        case MovementCommandKind::begin:
            return "debut";
        case MovementCommandKind::advance:
            return "avance";
        case MovementCommandKind::transition:
            return "jonction";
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
bool vectorInput(const char* label, Vec3& value) {
    double components[]{value.x, value.y, value.z};
    ImGui::TextUnformatted(label);
    ImGui::PushID(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    const auto changed = ImGui::InputScalarN(
        "##value", ImGuiDataType_Double, components, 3, nullptr, nullptr, "%.9g");
    ImGui::PopID();
    if (!changed)
        return false;
    value = {components[0], components[1], components[2]};
    return true;
}
void scalarInput(const char* label, double& value) {
    ImGui::TextUnformatted(label);
    ImGui::PushID(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputDouble("##value", &value, 0, 0, "%.9g");
    ImGui::PopID();
}
const char* partialModeLabel(NavigationPartialMode mode) noexcept {
    switch (mode) {
        case NavigationPartialMode::disabled:
            return "Trajet complet";
        case NavigationPartialMode::disconnected:
            return "But inaccessible";
        case NavigationPartialMode::missingData:
            return "Couverture manquante";
        case NavigationPartialMode::either:
            return "But inaccessible ou couverture manquante";
    }
    return "Inconnu";
}
bool partialRouteInput(JourneySettings& settings, const NavigationConfiguration& live) {
    auto& partial = settings.partialRoute;
    using Mode = NavigationPartialMode;
    const auto mode = partial ? partial->mode : Mode::disabled;
    const auto movements = live.movements();
    if (ImGui::BeginCombo("Trajet partiel", partialModeLabel(mode))) {
        for (const auto choice :
             {Mode::disabled, Mode::disconnected, Mode::missingData, Mode::either}) {
            if (!ImGui::Selectable(partialModeLabel(choice), choice == mode))
                continue;
            if (choice == Mode::disabled)
                partial.reset();
            else if (partial)
                partial->mode = choice;
            else if (!movements.empty()) {
                const auto preferred = settings.volume ? simulation::demonstration::keys::flight
                                                       : simulation::demonstration::keys::walk;
                const auto found = std::ranges::find_if(movements, [preferred](const auto& item) {
                    return item.entry->key() == preferred;
                });
                const auto& model =
                    *(found == movements.end() ? movements.front().entry : found->entry);
                partial = JourneyPartialSettings{
                    choice, std::string(model.key()), model.choice().durations.front(), 0};
            }
        }
        ImGui::EndCombo();
    }
    if (!partial)
        return true;
    if (ImGui::BeginCombo("Mouvement de maintien", partial->hold.c_str())) {
        for (const auto& model : movements) {
            const auto key = model.entry->key();
            if (ImGui::Selectable(key.data(), partial->hold == key)) {
                partial->hold = key;
                partial->duration = model.entry->choice().durations.front();
            }
        }
        ImGui::EndCombo();
    }
    scalarInput("Duree du maintien", partial->duration);
    scalarInput("Progression minimale", partial->minimumProgress);
    if (settings.following.enabled)
        ImGui::TextUnformatted("Desactiver le suivi physique pour un trajet partiel");
    return !settings.following.enabled && std::isfinite(partial->duration) && partial->duration > 0
           && std::isfinite(partial->minimumProgress) && partial->minimumProgress >= 0;
}
bool volumeCoverageInput(PreviewDefinition& draft) {
    auto& box = draft.volume->bounds;
    bool limited = box.has_value();
    if (ImGui::Checkbox("Limiter la couverture Volume", &limited))
        box = limited ? std::optional{draft.localBounds} : std::nullopt;
    if (!box)
        return true;
    auto low = box->minimum(), high = box->maximum();
    const bool lowEdited = vectorInput("Couverture minimale (repere local)", low);
    const bool highEdited = vectorInput("Couverture maximale (repere local)", high);
    if (lowEdited || highEdited) {
        const auto bounds = Aabb::fromCorners(low, high);
        if (!bounds || low.x >= high.x || low.y >= high.y || low.z >= high.z
            || draft.localBounds.classify(low) != PointRelation::inside
            || draft.localBounds.classify(high) != PointRelation::inside)
            return false;
        box = *bounds;
    }
    return true;
}
const char* routePreferenceLabel(std::optional<MovementRouteMode> mode) noexcept {
    if (!mode)
        return "Cout du modele";
    switch (*mode) {
        case MovementRouteMode::fastest:
            return "Trajet le plus rapide";
        case MovementRouteMode::clearance:
            return "Degagement";
        case MovementRouteMode::balanced:
            return "Duree et degagement";
    }
    return "Mode inconnu";
}
bool routePreferenceInput(std::optional<MovementRoutePreference>& preference) {
    std::optional<MovementRouteMode> selected =
        preference ? std::optional{preference->mode} : std::nullopt;
    if (ImGui::BeginCombo("Preference de corridor", routePreferenceLabel(selected))) {
        const std::array choices{std::optional<MovementRouteMode>{},
                                 std::optional{MovementRouteMode::fastest},
                                 std::optional{MovementRouteMode::clearance},
                                 std::optional{MovementRouteMode::balanced}};
        for (const auto choice : choices)
            if (ImGui::Selectable(routePreferenceLabel(choice), selected == choice)) {
                if (choice) {
                    const auto margin = preference && *choice != MovementRouteMode::fastest
                                            ? preference->preferredClearance
                                            : 0;
                    const auto weight = preference && *choice == MovementRouteMode::balanced
                                            ? preference->clearanceWeight
                                            : 0;
                    preference = MovementRoutePreference{*choice, margin, weight};
                } else
                    preference.reset();
                selected = choice;
            }
        ImGui::EndCombo();
    }
    if (!preference || preference->mode == MovementRouteMode::fastest)
        return true;
    scalarInput("Marge cible du corps", preference->preferredClearance);
    if (preference->mode == MovementRouteMode::balanced)
        scalarInput("Poids du manque de marge", preference->clearanceWeight);
    const bool valid = validMovementRouteSelection(*preference);
    if (!valid)
        ImGui::TextWrapped("Renseigner une marge positive et le poids requis pour ce mode.");
    return valid;
}
void routeInspection(const JourneyReport& report, const JourneySettings& settings) {
    if (!settings.routePreference)
        return;
    ImGui::TextWrapped("Preference de corridor active : %s",
                       routePreferenceLabel(settings.routePreference->mode));
    if (report.search.status == SearchStatus::missingData
        || report.source == SearchSourceStatus::missingData)
        ImGui::TextWrapped("Couverture de navigation manquante pour ce trajet.");
    if (report.search.status == SearchStatus::unsupported
        || report.navigation.issue == NavigationIssue::unsupported)
        ImGui::TextWrapped("Le monde ne peut pas evaluer ce trajet avec la preference active.");
}
void countInput(const char* label, std::size_t& value) {
    auto candidate = static_cast<std::uint64_t>(value);
    ImGui::TextUnformatted(label);
    ImGui::PushID(label);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::InputScalar("##value", ImGuiDataType_U64, &candidate)
        && candidate <= std::numeric_limits<std::size_t>::max())
        value = static_cast<std::size_t>(candidate);
    ImGui::PopID();
}
void movementPermissionsInput(const NavigationConfiguration& configuration,
                              const char* label,
                              std::vector<std::string>& models,
                              std::string_view protectedModel = {}) {
    for (const auto& movement : configuration.movements()) {
        const auto key = movement.entry->key();
        if (key == protectedModel)
            continue;
        const auto found = std::find(models.begin(), models.end(), key);
        bool allowed = found != models.end();
        ImGui::PushID(key.data(), key.data() + key.size());
        ImGui::TextUnformatted(key.data(), key.data() + key.size());
        if (ImGui::Checkbox(label, &allowed)) {
            if (allowed)
                models.emplace_back(key);
            else
                models.erase(found);
        }
        ImGui::PopID();
    }
}
void smoothingKeyInput(std::string& strategy) {
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::BeginCombo("##smoothing-strategy", strategy.c_str())) {
        for (const auto key : {smoothingAlgorithms::greedyShortcut,
                               smoothingAlgorithms::catmullRom,
                               smoothingAlgorithms::gradientDescent})
            if (ImGui::Selectable(key.data(), strategy == key))
                strategy = key;
        ImGui::EndCombo();
    }
}
void smoothingSelectionInput(SmoothingSettings& settings) {
    bool chained = !settings.chain.empty();
    if (ImGui::Checkbox("Composer les passes", &chained)) {
        if (chained) {
            settings.chain.push_back(std::move(settings.strategy));
            settings.strategy.clear();
        } else {
            settings.strategy = std::move(settings.chain.front());
            settings.chain.clear();
        }
    }
    if (!chained) {
        ImGui::TextUnformatted("Strategie");
        smoothingKeyInput(settings.strategy);
        return;
    }
    countInput("Passes maximales", settings.maximumPasses);
    auto& chain = settings.chain;
    for (std::size_t i = 0; i < chain.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        ImGui::Text("Passe %zu", i + 1);
        smoothingKeyInput(chain[i]);
        ImGui::BeginDisabled(i == 0);
        if (ImGui::Button("Monter"))
            std::swap(chain[i], chain[i - 1]);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(i + 1 == chain.size());
        if (ImGui::Button("Descendre"))
            std::swap(chain[i], chain[i + 1]);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(chain.size() == 1);
        const bool removed = ImGui::Button("Retirer");
        ImGui::EndDisabled();
        ImGui::PopID();
        if (removed) {
            chain.erase(chain.begin() + static_cast<std::ptrdiff_t>(i));
            break;
        }
    }
    ImGui::BeginDisabled(chain.size() >= settings.maximumPasses);
    if (ImGui::Button("Ajouter une passe"))
        chain.emplace_back(smoothingAlgorithms::greedyShortcut);
    ImGui::EndDisabled();
}
void smoothingInput(JourneySmoothingSettings& smoothing,
                    const NavigationConfiguration& configuration,
                    std::string_view protectedModel) {
    ImGui::Checkbox("Lissage physique", &smoothing.enabled);
    if (!ImGui::TreeNode("Configuration du lissage"))
        return;
    ImGui::BeginDisabled(!smoothing.enabled);
    auto& settings = smoothing.settings;
    smoothingSelectionInput(settings);
    const auto selected = settings.strategies();
    if (std::ranges::any_of(selected, [](std::string_view key) {
            return key == smoothingAlgorithms::gradientDescent;
        })) {
        bool configured = settings.gradient.has_value();
        if (ImGui::Checkbox("Configurer le gradient", &configured)) {
            if (configured)
                settings.gradient.emplace();
            else
                settings.gradient.reset();
        }
        if (auto& gradient = settings.gradient) {
            scalarInput("Poids de fidelite", gradient->fidelityWeight);
            scalarInput("Pas du gradient", gradient->step);
            scalarInput("Deplacement maximal", gradient->maximumDisplacement);
            scalarInput("Seuil de convergence", gradient->convergenceDistance);
            countInput("Iterations maximales", gradient->maximumIterations);
        }
    }
    if (ImGui::TreeNode("Permissions du lissage")) {
        ImGui::Checkbox("Autoriser le remodelage des noeuds", &smoothing.allowReshape);
        movementPermissionsInput(
            configuration, "Autoriser au lissage", smoothing.models, protectedModel);
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Quotas du lissage")) {
        countInput("Tentatives de lissage", settings.maximumAttempts);
        countInput("Portee en phases", settings.maximumSpan);
        countInput("Modeles maximaux", settings.maximumModels);
        countInput("Jonctions fixes maximales", settings.maximumFixedJunctions);
        countInput("Octets temporaires de lissage", settings.maximumScratchBytes);
        countInput("Octets retenus de lissage", settings.maximumOutputBytes);
        ImGui::TreePop();
    }
    ImGui::EndDisabled();
    ImGui::TreePop();
}
void generationInput(const char* label, std::optional<double>& cap, double physicalRange) {
    ImGui::PushID(label);
    bool explicitCap = cap.has_value();
    if (ImGui::Checkbox(label, &explicitCap))
        cap = explicitCap ? std::optional<double>(physicalRange) : std::nullopt;
    if (cap)
        scalarInput("Distance maximale generee", *cap);
    ImGui::PopID();
}
void boxesInput(const char* label, std::vector<Aabb>& boxes, bool& invalid) {
    if (!ImGui::TreeNode(label))
        return;
    for (std::size_t i = 0; i < boxes.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::TreeNode("box", "Boite %zu", i + 1)) {
            auto low = boxes[i].minimum(), high = boxes[i].maximum();
            const auto lower = vectorInput("Minimum", low), upper = vectorInput("Maximum", high);
            if (lower || upper) {
                const auto candidate = Aabb::fromCorners(low, high);
                invalid = !candidate;
                if (candidate)
                    boxes[i] = *candidate;
            }
            ImGui::TreePop();
        }
        ImGui::PopID();
    }
    ImGui::TreePop();
}
}
void Workspace::initializeGraphics() {
    renderer_ = createViewportRenderer(settings_.viewport);
}
void Workspace::releaseGraphics() noexcept {
    renderer_.reset();
}
ViewCommand Workspace::draw(const Frame& frame) {
    const auto volume = scene_.definition().domain == SceneDomain::volume;
    const auto mixed = scene_.definition().domain == SceneDomain::mixed;
    const auto revision = scene_.revision();
    if (revision != draftRevision_) {
        draft_ = scene_.definition();
        draftSettings_ = journey_.settings();
        draftRevision_ = revision;
        framed_ = false;
        invalidBox_ = false;
    }
    ViewCommand command = ViewCommand::none;
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu("Fichier")) {
            if (ImGui::MenuItem("Quitter"))
                command = ViewCommand::close;
            ImGui::EndMenu();
        }
        ImGui::Text("RGN | Navigation Studio");
        ImGui::EndMainMenuBar();
    }
    const auto dock = ImGui::DockSpaceOverViewport();
    if (!layoutInitialized_) {
        // Reuse the former Studio's split/dock composition, with state owned by
        // this workspace and the split chosen through public settings.
        auto center = dock;
        const auto inspector = ImGui::DockBuilderSplitNode(
            center, ImGuiDir_Right, settings_.inspectorShare, nullptr, &center);
        ImGui::DockBuilderDockWindow("Espace de travail", center);
        ImGui::DockBuilderDockWindow("Inspection", inspector);
        ImGui::DockBuilderFinish(dock);
        layoutInitialized_ = true;
    }
    ImGui::Begin("Espace de travail");
    const auto report = journey_.report();
    const auto motion = journey_.view();
    ImGui::TextUnformatted(
        report.coordination    ? (mixed    ? "Ground et Volume | parcours coordonne"
                                  : volume ? "Volume | parcours coordonne a deux corps"
                                           : "Ground | parcours coordonne a deux corps")
        : report.localSteering ? (volume ? "Volume | steering local" : "Ground | steering local")
        : report.external      ? "Volume | voisin independant"
        : report.regional      ? "Volume | reprise regionale"
        : report.passage       ? "Volume | passage regional coordonne"
        : mixed                ? "Ground et Volume | trajet physique mixte"
        : volume               ? "Volume | espace libre 3D et obstacles"
                               : "Ground | geometrie physique et topologie");
    ImGui::Checkbox(volume ? "Domaine connu" : "Contours Ground", &showGround_);
    ImGui::SameLine();
    if (ImGui::Button("Cadrer"))
        framed_ = false;
    const auto& gazeSettings = journey_.settings().gaze;
    if (gazeSettings) {
        ImGui::SameLine();
        ImGui::Checkbox("Vue joueur", &playerView_);
    }
    if (report.localSteering || report.regional || report.passage) {
        ImGui::TextUnformatted("Scenario automatique");
        const bool waitsForDetail =
            (report.regional && report.recovery
             && report.recovery->phase == JourneyRecoveryPhase::waitingForDetail)
            || (report.passage && report.passage->missingDetail);
        if (waitsForDetail && ImGui::Button("Annuler la reprise"))
            journey_.request(JourneyAction::interrupt);
    } else {
        ImGui::BeginDisabled(settings_.scenario != Scenario::none || report.pending);
        if (ImGui::Button("Planifier"))
            journey_.request(JourneyAction::planForward);
        ImGui::SameLine();
        if (ImGui::Button("Retour"))
            journey_.request(JourneyAction::planReverse);
        ImGui::SameLine();
        if (ImGui::Button(report.playing ? "Pause" : "Executer"))
            journey_.request(report.playing ? JourneyAction::pause : JourneyAction::play);
        ImGui::SameLine();
        if (ImGui::Button("Pas"))
            journey_.request(JourneyAction::step);
        ImGui::SameLine();
        if (ImGui::Button("Interrompre"))
            journey_.request(JourneyAction::interrupt);
        if (!report.coordination && !report.external) {
            ImGui::SameLine();
            if (ImGui::Button("Inspecter les liens"))
                journey_.requestLinkInspection();
        }
        if (report.partialRoute && report.partialRoute->resumable) {
            ImGui::SameLine();
            if (ImGui::Button("Reprendre vers le but"))
                journey_.request(JourneyAction::resumePartial);
        }
        ImGui::EndDisabled();
    }
    const auto playerPerspective = playerView_ && gazeSettings.has_value();
    const auto available = ImGui::GetContentRegionAvail();
    if (available.x >= 1 && available.y >= 1) {
        const auto size = admitViewport(
            static_cast<int>(available.x), static_cast<int>(available.y), settings_.viewport);
        if (!size)
            throw std::length_error("Viewport attachment budget/dimension exceeded");
        const auto aspect = static_cast<double>(size->width) / size->height;
        std::optional<CameraMatrices> matrices;
        if (playerPerspective) {
            const auto eye =
                motion.observation.state.position + Vec3{0, gazeSettings->eyeHeight, 0};
            playerLook_ = advanceGaze(playerLook_,
                                      freeLook_,
                                      eye,
                                      motion.gaze,
                                      *gazeSettings,
                                      settings_.simulationDelta.value_or(frame.elapsedSeconds));
            matrices = camera_.playerMatrices(aspect, eye, gazeDirection(playerLook_));
        } else {
            if (!framed_) {
                if (!camera_.frame(scene_.bounds(), aspect))
                    throw std::runtime_error("Scene outside configured camera frustum");
                framed_ = true;
            }
            matrices = camera_.matrices(aspect);
        }
        if (!matrices)
            throw std::runtime_error("Invalid camera matrices");
        const auto image =
            renderer_->render(scene_, motion, *matrices, *size, {showGround_, !playerPerspective});
        const auto flip = renderer_->flipVertical();
        ImGui::Image(image,
                     ImVec2(static_cast<float>(size->width), static_cast<float>(size->height)),
                     ImVec2(0, flip ? 1.F : 0.F),
                     ImVec2(1, flip ? 0.F : 1.F));
    }
    ImGui::End();
    ImGui::Begin("Inspection");
    ImGui::Text("Noyau %s", rgn::version::text);
    if (settings_.scenario == Scenario::none && journey_.supportsDestinationRanking())
        drawDestinations(report);
    const auto& observed = motion.observation;
    ImGui::TextWrapped(
        "%s",
        report.coordination || report.passage
            ? "Corps vert et orange : positions observees. Lignes : routes proposees."
        : report.localSteering
            ? "Vert : corps observe. Orange : dernier echantillon du voisin. Croix : cible."
        : report.external
            ? "Vert : corps pilote. Orange : dernier echantillon du voisin independant."
        : report.regional
            ? "Vert | corps observe. Orange | guide prepare. Gris | passage ferme. Violet | arret confirme."
        : playerPerspective
            ? "Vue depuis le corps observe. Lignes colorees : guide de reference prepare, avant suivi."
            : "Corps vert : observation physique. Lignes colorees : guide de reference prepare, avant suivi.");
    ImGui::Text("Hitboxes : %zu", scene_.definition().body.parts().size());
    ImGui::TextWrapped("%s", journeyPhaseName(report.phase));
    if (const auto& partial = report.partialRoute) {
        const auto& goal = partial->route.originalGoal.position;
        const auto& stop = partial->route.stop.position;
        ImGui::Text("Trajet partiel | %s | cout %.6g",
                    partialModeLabel(partial->route.cause == SearchStatus::missingData
                                         ? NavigationPartialMode::missingData
                                         : NavigationPartialMode::disconnected),
                    partial->route.routeCost);
        ImGui::Text("But initial (%.6g, %.6g, %.6g)", goal.x, goal.y, goal.z);
        ImGui::Text("Arret %s (%.6g, %.6g, %.6g)",
                    partial->observed ? "confirme" : "prevu",
                    stop.x,
                    stop.y,
                    stop.z);
    }
    if (report.links) {
        const auto& links = *report.links;
        ImGui::TextWrapped("Liens au depart | %llu admis, %llu refuses, %llu credits",
                           static_cast<unsigned long long>(links.accepted),
                           static_cast<unsigned long long>(links.refused),
                           static_cast<unsigned long long>(links.work));
        if (links.status != SearchSourceStatus::ready)
            ImGui::TextWrapped("Inspection incomplete (%u)", static_cast<unsigned>(links.status));
        if (links.firstRefusedAt) {
            const auto& point = *links.firstRefusedAt;
            ImGui::TextWrapped("Premier refus | %.3f %.3f %.3f | motif %u",
                               point.x,
                               point.y,
                               point.z,
                               static_cast<unsigned>(links.firstRefusal));
        }
    }
    ImGui::TextWrapped("Temps physique : %.3f s", observed.time);
    ImGui::TextWrapped("%s : %.3f %.3f %.3f",
                       report.coordination || report.passage ? "Vert" : "Position",
                       observed.state.position.x,
                       observed.state.position.y,
                       observed.state.position.z);
    ImGui::Text("Vitesse : %.3f", observed.state.velocity.length());
    ImGui::Text("Controle : %s", observed.owner ? "tenu" : "libre");
    if (gazeSettings) {
        if (motion.gazeUnavailable)
            ImGui::TextUnformatted("Reperes du regard indisponibles");
        else if (motion.gaze) {
            const auto cue = *motion.gaze;
            ImGui::TextWrapped("Regard %s dans %.3f s : %.3f %.3f %.3f",
                               cue.landmark == GazeLandmark::departure ? "appel" : "reception",
                               cue.timeRemaining,
                               cue.point.x,
                               cue.point.y,
                               cue.point.z);
        } else if (playerView_)
            ImGui::TextUnformatted("Regard libre");
    }
    if (const auto& local = report.localSteering; local && motion.steeringTarget) {
        const auto target = motion.steeringTarget->position;
        ImGui::TextWrapped("Cible %s : %.3f %.3f %.3f",
                           local->targetChanged ? "modifiee" : "initiale",
                           target.x,
                           target.y,
                           target.z);
        if (local->boundary && local->boundary->owner)
            ImGui::TextWrapped("Controle a la jonction : %llu/%llu",
                               static_cast<unsigned long long>(local->boundary->owner->identity),
                               static_cast<unsigned long long>(local->boundary->owner->revision));
    }
    if (const auto& external = report.external) {
        ImGui::TextWrapped("Capteur : %s", external->sampled ? "actuel" : "perime ou absent");
        ImGui::Text("Borne : %s", external->boundsValid ? "valide" : "revoquee");
        if (external->detourPrepared)
            ImGui::TextUnformatted("Detour prepare depuis le depart refuse");
        if (const auto& peer = motion.companion)
            ImGui::TextWrapped("Orange : %.3f %.3f %.3f a %.3f s",
                               peer->state.position.x,
                               peer->state.position.y,
                               peer->state.position.z,
                               peer->time);
        if (const auto& receipt = external->receipt) {
            ImGui::TextWrapped("Recu physique %llu : %s",
                               static_cast<unsigned long long>(receipt->sequence),
                               receiptName(receipt->status));
            if (receipt->problem.movement != MovementStatus::ready)
                ImGui::Text("Motif physique : %u / %u",
                            static_cast<unsigned>(receipt->problem.movement),
                            static_cast<unsigned>(receipt->problem.refusal));
        }
    }
    if (const auto& regional = report.regional) {
        ImGui::Text("Port direct | %s", regional->directClosed ? "ferme" : "ouvert");
        ImGui::Text("Passage alternatif | %s",
                    regional->alternateObserved   ? "observe"
                    : regional->alternateSelected ? "prepare"
                                                  : "en attente");
        ImGui::Text("Fenetre(s) | %zu octets, pic %zu",
                    regional->residentBytes,
                    regional->peakResidentBytes);
        if (regional->lastReceipt)
            ImGui::Text("Dernier recu regional | %s", receiptName(*regional->lastReceipt));
    }
    if (const auto& passage = report.passage; passage && motion.companion) {
        const auto& other = *motion.companion;
        ImGui::Text("Orange | %.3f %.3f %.3f | %s",
                    other.state.position.x,
                    other.state.position.y,
                    other.state.position.z,
                    other.owner ? "tenu" : "libre");
        const auto label = [](std::size_t member) { return member == 0 ? "vert" : "orange"; };
        if (passage->order[0] && passage->order[1])
            ImGui::Text("Ordre | %s puis %s", label(*passage->order[0]), label(*passage->order[1]));
        ImGui::Text("Transferts confirmes | %zu", passage->transfers);
        ImGui::Text("Passages confirmes | %zu", passage->completedPassages);
        if (passage->missingDetail)
            ImGui::TextUnformatted("Attente du detail regional");
        else if (passage->detailCancelled)
            ImGui::TextUnformatted("Intention annulee");
        if (const auto& stream = passage->streaming) {
            ImGui::Text("Streaming | %zu frame(s), %zu soumises, %zu publiees",
                        stream->frames,
                        stream->submissions,
                        stream->publications);
            ImGui::Text("Cache | %zu octets, pic %zu, reserve %zu",
                        stream->residentBytes,
                        stream->peakBytes,
                        stream->reservedBytes);
        }
        ImGui::Text("Maintien protege | %s", passage->protectedHold ? "actif" : "libre");
        ImGui::Text("Recus inconnus | %zu", passage->unknownReceipts);
        if (passage->lastTransfer)
            ImGui::Text("Dernier transfert | %s", receiptName(*passage->lastTransfer));
        if (passage->lastStop)
            ImGui::Text("Repli | %s, %llu credits",
                        receiptName(*passage->lastStop),
                        static_cast<unsigned long long>(passage->fallbackWork));
        for (std::size_t member = 0; member < passage->arrivals.size(); ++member)
            if (passage->arrivals[member])
                ImGui::Text("Arrivee %s | %.3f s", label(member), *passage->arrivals[member]);
        ImGui::Text(
            "Fenetre(s) | %zu octets, pic %zu", passage->residentBytes, passage->peakResidentBytes);
        ImGui::Text("Itineraires | %zu octets, transaction | %zu",
                    passage->routeBytes,
                    passage->transactionBytes);
        ImGui::Text(
            "Detail natif | %zu octets, pic %zu", passage->detailBytes, passage->peakDetailBytes);
        ImGui::Text("Total regional | %zu octets, pic %zu",
                    passage->regionalBytes,
                    passage->peakRegionalBytes);
        ImGui::Text("Volumes | %zu construits, %zu reutilisations",
                    passage->detailBuilds,
                    passage->detailHits);
        ImGui::Text(
            "Index partage | %zu octets, pic %zu", passage->indexBytes, passage->peakIndexBytes);
    }
    if (const auto& coordination = report.coordination; coordination && motion.companion) {
        const auto& other = *motion.companion;
        ImGui::TextWrapped("Orange : %.3f %.3f %.3f | vitesse %.3f | %s",
                           other.state.position.x,
                           other.state.position.y,
                           other.state.position.z,
                           other.state.velocity.length(),
                           other.owner ? "tenu" : "libre");
        ImGui::Text("Creneaux confirmes : %zu", coordination->settledSlots);
        if (settings_.coordinationWindow)
            ImGui::Text("Fenetres confirmees : %zu", coordination->settledWindows);
        if (coordination->recovery) {
            const auto& recovery = *coordination->recovery;
            ImGui::TextUnformatted(journeyRecoveryPhaseName(recovery.phase));
            if (recovery.stop)
                ImGui::Text("Arret commun observe a %.3f s", recovery.stop->front().time);
        }
        if (coordination->moving[0] || coordination->moving[1])
            ImGui::Text("Avance : %s",
                        coordination->moving[0] && coordination->moving[1] ? "vert et orange"
                        : coordination->moving[0]                          ? "vert"
                                                                           : "orange");
        if (coordination->calendar.status == SearchStatus::noPath)
            ImGui::TextWrapped("Aucun calendrier compatible avec ces routes.");
        for (std::size_t i = 0; i < std::min(coordination->memberCount, std::size_t{2}); ++i) {
            const auto& route = coordination->routes[i];
            const auto color = i ? "Orange" : "Vert";
            if (route.status == SearchStatus::found)
                ImGui::TextWrapped("%s | route proposee : %zu etats", color, route.pathSize);
            if (const auto& receipt = coordination->receipts[i])
                ImGui::TextWrapped("%s | recu %llu/%llu : %s",
                                   color,
                                   static_cast<unsigned long long>(receipt->execution.revision),
                                   static_cast<unsigned long long>(receipt->sequence),
                                   receiptName(receipt->status));
        }
        if (journey_.settings().smoothing.enabled)
            smoothingInspection(report, journey_);
    } else if (!report.localSteering && !report.passage) {
        routeInspection(report, journey_.settings());
        ImGui::Text("Action : %zu", report.action);
        ImGui::Text("Modele : %.*s",
                    static_cast<int>(report.model.size()),
                    report.model.data() ? report.model.data() : "");
        if (report.search.status == SearchStatus::found)
            ImGui::TextWrapped(
                "Recherche : cout %.6g, %zu etats", report.search.cost, report.search.pathSize);
        if (report.proposal) {
            const auto& proposal = *report.proposal;
            ImGui::TextWrapped(
                "Proposition : cout %.6g, %zu phases", proposal.cost, proposal.phases);
            ImGui::TextWrapped("Revision : %llu:%llu",
                               static_cast<unsigned long long>(proposal.revision.identity),
                               static_cast<unsigned long long>(proposal.revision.revision));
        }
        smoothingInspection(report, journey_);
        if (report.following) {
            const auto& stage = *report.following;
            ImGui::TextWrapped("Suivi : %s ; preparation %d",
                               stage.committed ? "admis" : "refuse",
                               static_cast<int>(stage.problem.movement));
        } else
            ImGui::TextWrapped("Suivi : %s",
                               journey_.settings().following.enabled ? "en attente" : "desactive");
        if (report.policy) {
            const auto& policy = *report.policy;
            ImGui::TextWrapped("Derniere preparation : phase %zu, cible %s, statut %d",
                               policy.phase + 1,
                               policy.targetChanged ? "modifiee" : "conservee",
                               static_cast<int>(policy.status));
        }
        if (const auto& recovery = report.recovery) {
            ImGui::TextWrapped("Reprise | %s", journeyRecoveryPhaseName(recovery->phase));
            ImGui::TextWrapped("Raccords appliques | %zu", recovery->connections);
            if (recovery->stop)
                ImGui::TextWrapped("Arret confirme au temps %.6g", recovery->stop->time);
            if (recovery->trigger.issue != ExecutionIssue::none)
                ImGui::TextWrapped("Declencheur | %d / %d",
                                   static_cast<int>(recovery->trigger.issue),
                                   static_cast<int>(recovery->trigger.movement));
        }
        if (report.command) {
            const auto& command = *report.command;
            ImGui::TextWrapped("Derniere commande : %s, %llu, phase %zu",
                               commandName(command.kind),
                               static_cast<unsigned long long>(command.sequence),
                               command.phase + 1);
            if (command.kind == MovementCommandKind::interrupt)
                ImGui::TextWrapped(
                    "L'hote realise l'arret ; sa progression vient de l'observation physique.");
            else
                ImGui::TextWrapped("Sa vitesse terminale preparee : %.4g %.4g %.4g",
                                   command.terminalVelocity.x,
                                   command.terminalVelocity.y,
                                   command.terminalVelocity.z);
        }
    }
    const auto& profile = journey_.configuration();
    if (!report.passage && ImGui::TreeNode("Profil effectif")) {
        for (const auto& movement : profile.movements()) {
            const auto key = movement.entry->key();
            const auto revision = movement.entry->modelRevision();
            ImGui::Text("%.*s | v%llu",
                        static_cast<int>(key.size()),
                        key.data(),
                        static_cast<unsigned long long>(revision.revision));
        }
        const auto memory = profile.movementStatistics();
        ImGui::TextWrapped("Table mouvements : %zu octets locaux ; pic preparation : %zu",
                           memory.residentBytes,
                           memory.peakBytes);
        ImGui::TextWrapped("Les modeles partages et la geometrie ont leurs propres allocations.");
        ImGui::TreePop();
    }
    ImGui::TextWrapped("Travail nav / hote : %llu / %llu",
                       static_cast<unsigned long long>(report.navigationWork),
                       static_cast<unsigned long long>(report.physicalWork));
    ImGui::TextWrapped("Retard simule : %.4f s", report.backlog);
    if (!report.problem.empty())
        ImGui::TextWrapped("%.*s", static_cast<int>(report.problem.size()), report.problem.data());
    if (report.execution.issue != ExecutionIssue::none)
        ImGui::Text("Cause : %d / mouvement %d",
                    static_cast<int>(report.execution.issue),
                    static_cast<int>(report.execution.movement));
    if (!report.localSteering && !report.passage)
        ImGui::TextWrapped(
            "Pause gele le monde de test. Interrompre attend un freinage ou un atterrissage.");
    ImGui::Separator();
    ImGui::TextWrapped("%s",
                       volume
                           ? "Bleu : limites du domaine connu, pas une preuve de passage du corps."
                           : "Bleu : topologie Ground, pas une trajectoire physique.");
    ImGui::Separator();
    const auto edit = journey_.editReport();
    ImGui::Text("Revision scene : %llu", static_cast<unsigned long long>(edit.revision.revision));
    ImGui::TextWrapped("%s", editPhaseName(edit.phase));
    if (edit.issue != EditIssue::none)
        ImGui::TextWrapped("%s", editIssueName(edit.issue));
    if (settings_.scenario == Scenario::edit)
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (!report.external && !report.regional && !report.passage
        && ImGui::TreeNode("Editer scene / profil")) {
        ImGui::TextWrapped(
            "%s",
            report.coordination
                ? "Appliquer attend l'arret commun, construit sous quotas et admet les deux corps. Planifier reste explicite."
                : "Appliquer construit sous quotas, attend l'arret puis admet le corps actuel. Planifier reste explicite.");
        ImGui::BeginDisabled(settings_.scenario != Scenario::none || report.pending);
        vectorInput(report.coordination ? "Destination retour du corps vert" : "Depart",
                    draft_.spawn);
        vectorInput("Destination", draft_.goal);
        if (!volume)
            boxesInput("Plateformes coplanaires", draft_.platforms, invalidBox_);
        boxesInput("Obstacles", draft_.obstacles, invalidBox_);
        const auto validCoverage = !draft_.volume || volumeCoverageInput(draft_);
        if (!validCoverage)
            ImGui::TextUnformatted("Couverture refusee : bornes locales du domaine requises");
        if (volume || mixed) {
            scalarInput("Portee du mouvement", draftSettings_.volume->movement.limits.maximumRange);
            scalarInput("Duree par transition", draftSettings_.volume->duration);
            vectorInput("Gravite hote", draftSettings_.gravity);
            generationInput("Limiter la generation Volume",
                            draftSettings_.volume->generationDistance,
                            draftSettings_.volume->movement.limits.maximumRange);
        }
        if (!volume) {
            scalarInput("Portee marche", draftSettings_.walk.limits.maximumRange);
            scalarInput("Portee saut", draftSettings_.jump.limits.maximumRange);
            scalarInput("Portee dash", draftSettings_.dash.limits.maximumRange);
            generationInput("Limiter la generation marche",
                            draftSettings_.generationDistances[0],
                            draftSettings_.walk.limits.maximumRange);
            generationInput("Limiter la generation saut",
                            draftSettings_.generationDistances[1],
                            draftSettings_.jump.limits.maximumRange);
            generationInput("Limiter la generation dash",
                            draftSettings_.generationDistances[2],
                            draftSettings_.dash.limits.maximumRange);
        }
        auto validRoute = true, validPartial = true;
        if (report.coordination) {
            ImGui::Checkbox("Reprendre le groupe apres deviation",
                            &draftSettings_.resumeAfterDeviation);
        } else {
            if (!report.localSteering)
                validRoute = routePreferenceInput(draftSettings_.routePreference);
            const auto protectedModel =
                mixed ? simulation::demonstration::keys::transfer : std::string_view{};
            smoothingInput(draftSettings_.smoothing, journey_.configuration(), protectedModel);
            ImGui::Checkbox("Suivi physique du guide", &draftSettings_.following.enabled);
            if (!report.localSteering && !report.external && !report.regional && !report.passage)
                validPartial = partialRouteInput(draftSettings_, journey_.configuration());
            ImGui::BeginDisabled(report.external.has_value());
            ImGui::Checkbox("Reprendre apres deviation", &draftSettings_.resumeAfterDeviation);
            ImGui::EndDisabled();
            auto& following = draftSettings_.following;
            ImGui::TextUnformatted("Preference");
            ImGui::SetNextItemWidth(-FLT_MIN);
            if (ImGui::BeginCombo("##following-preference", following.settings.strategy.c_str())) {
                for (const auto key : {steeringAlgorithms::stop,
                                       steeringAlgorithms::seek,
                                       steeringAlgorithms::arrive})
                    if (ImGui::Selectable(key.data(), following.settings.strategy == key))
                        following.settings.strategy = key;
                ImGui::EndCombo();
            }
            scalarInput("Vitesse preferee maximale", following.steering.maximumSpeed);
            scalarInput("Acceleration preferee maximale", following.steering.maximumAcceleration);
            scalarInput("Rayon d'arrivee", following.steering.arrivalRadius);
            scalarInput("Rayon de ralentissement", following.steering.slowingRadius);
            scalarInput("Distance d'anticipation", following.settings.lookAheadDistance);
            scalarInput("Cout maximal par phase", following.settings.maximumPhaseCost);
            for (auto& weight : following.weights) {
                ImGui::PushID(&weight);
                scalarInput("Poids candidat", weight);
                ImGui::PopID();
            }
            ImGui::TextWrapped(
                "Poids decroissants : 1 suit la preference, 0 conserve la vitesse du guide.");
            movementPermissionsInput(
                journey_.configuration(), "Autoriser au suivi", following.models, protectedModel);
            if (ImGui::TreeNode("Quotas du suivi")) {
                countInput("Phases anticipees", following.settings.maximumLookAheadPhases);
                countInput("Phases de raccord apres deviation (0 = desactive)",
                           following.settings.maximumRecoveryPhases);
                countInput("Candidats maximaux", following.settings.maximumCandidates);
                countInput("Octets temporaires de suivi", following.settings.maximumScratchBytes);
                countInput("Octets retenus de policy", following.maximumPolicyBytes);
                countInput("Candidats de resolution",
                           draftSettings_.profile.maximumFollowingCandidates);
                countInput("Octets de resolution", draftSettings_.profile.maximumFollowingBytes);
                ImGui::TreePop();
            }
            ImGui::TextWrapped(
                "Applique au prochain plan apres publication de l'edition. Les mouvements autorises viennent du profil hote.");
        }
        if (invalidBox_)
            ImGui::TextWrapped(
                "Bornes refusees : minimum <= maximum et valeurs finies requis. La boite conserve ses dernieres valeurs valides.");
        ImGui::BeginDisabled(invalidBox_ || !validRoute || !validCoverage || !validPartial);
        if (ImGui::Button("Appliquer edition"))
            journey_.requestEdit(draft_, draftSettings_);
        ImGui::EndDisabled();
        if (ImGui::Button("Recharger brouillon")) {
            draft_ = scene_.definition();
            draftSettings_ = journey_.settings();
            invalidBox_ = false;
        }
        ImGui::EndDisabled();
        ImGui::TextWrapped(
            "%s",
            volume
                ? "Corps et horloge conserves. Controle libre sous gravite, boites sans rotation."
                : "Corps et horloge conserves. Supports horizontaux au meme niveau uniquement.");
        ImGui::TreePop();
    }
    ImGui::Separator();
    double yaw = camera_.settings().yaw, pitch = camera_.settings().pitch;
    const auto cameraOpen = ImGui::TreeNode("Camera");
    if (cameraOpen) {
        ImGui::TextWrapped("Radians, Y vertical");
        const auto yawChanged = ImGui::InputDouble("Azimut", &yaw);
        const auto pitchChanged = ImGui::InputDouble("Elevation", &pitch);
        if ((yawChanged || pitchChanged) && !camera_.setAngles(yaw, pitch))
            ImGui::TextUnformatted("Angle refuse : valeur non finie ou pole.");
        ImGui::Text("Distance : %.3f", camera_.distance());
        ImGui::Text("FOV : %.3f", settings_.camera.fieldOfView);
        ImGui::Text("Plans : %.3f / %.3f", settings_.camera.nearPlane, settings_.camera.farPlane);
        if (gazeSettings) {
            auto angles = freeLook_;
            const auto freeYaw = ImGui::InputDouble("Azimut du regard libre", &angles.yaw);
            const auto freePitch = ImGui::InputDouble("Elevation du regard libre", &angles.pitch);
            if ((freeYaw || freePitch) && std::isfinite(angles.yaw) && std::isfinite(angles.pitch))
                freeLook_ = angles;
        }
        ImGui::TreePop();
    }
    ImGui::Separator();
    ImGui::Text("Triangles : %zu", scene_.triangles().size());
    if ((volume || mixed) && scene_.volume().volume) {
        const auto& statistics = scene_.volume().statistics;
        ImGui::TextWrapped(
            "Volume : %zu feuilles, %zu libres", statistics.leaves, statistics.freeLeaves);
        ImGui::TextWrapped("Travail construction : %llu",
                           static_cast<unsigned long long>(statistics.work));
        ImGui::TextWrapped("Pic scratch : %zu octets", statistics.peakTemporaryBytes);
        ImGui::TextWrapped("Topologie : %zu octets", statistics.retainedBytes);
    }
    if (!volume && scene_.ground().mesh) {
        const auto& ground = scene_.ground();
        ImGui::Text("Polygones : %zu", ground.mesh->polygons().size());
        ImGui::Text("Travail Ground : %llu",
                    static_cast<unsigned long long>(ground.statistics.work));
        ImGui::Text("Pic scratch : %zu octets", ground.statistics.peakTemporaryBytes);
        ImGui::Text("Topologie : %zu octets", ground.statistics.retainedBytes);
    }
    ImGui::Text("Quota cible : %zu octets", settings_.viewport.maximumTargetBytes);
    ImGui::Text("Quota sommets : %d", settings_.viewport.maximumVertices);
    ImGui::Separator();
    ImGui::Text("Surface : %d x %d", frame.width, frame.height);
    ImGui::Text("Image : %llu", static_cast<unsigned long long>(frame.index));
    // Unit conversion, not a configurable simulation time step.
    constexpr double millisecondsPerSecond = 1000;
    ImGui::Text("Derniere image : %.3f ms", frame.elapsedSeconds * millisecondsPerSecond);
    ImGui::End();
    return command;
}
} // namespace rgn::studio
