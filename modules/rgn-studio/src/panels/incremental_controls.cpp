#include <rgn/planning/incremental/navigation_compute_backend.h>
#include <rgn/planning/incremental/navigation_incremental_routes.h>

#include <array>
#include <charconv>
#include <cstddef>
#include <cstring>
#include <imgui.h>
#include <limits>
#include <system_error>
#include <utility>

#include <rgn_editor/panels/incremental_controls.h>

namespace rgn_editor {
namespace {
constexpr std::array algorithms{
    std::pair{rgn::IncrementalAlgorithm::reverseLpa, "LPA* inverse"},
    std::pair{rgn::IncrementalAlgorithm::dStarLite, "D* Lite"},
    std::pair{rgn::IncrementalAlgorithm::batchBellmanFord, "Bellman-Ford par lots"}};
constexpr std::array backends{std::pair{rgn::NavigationComputeBackend::cpu, "CPU"},
                              std::pair{rgn::NavigationComputeBackend::vulkan, "Vulkan"}};

template <class Mode, std::size_t Count>
bool choice(const char* label,
            Mode& selected,
            const std::array<std::pair<Mode, const char*>, Count>& options) {
    const char* current = "Inconnu";
    for (const auto& [value, name] : options)
        if (value == selected)
            current = name;
    bool changed{};
    if (ImGui::BeginCombo(label, current)) {
        for (const auto& [value, name] : options)
            if (ImGui::Selectable(name, selected == value)) {
                selected = value;
                changed = true;
            }
        ImGui::EndCombo();
    }
    return changed;
}
bool quota(const char* label, std::size_t& value) {
    // ABI-sized decimal storage: maximum digits, an optional sign, and terminator.
    // Parse the text as an unsigned integer instead of wrapping a negative UI input.
    std::array<char, std::numeric_limits<std::size_t>::digits10 + 3> text{};
    const auto formatted = std::to_chars(text.data(), text.data() + text.size() - 1, value);
    if (formatted.ec != std::errc{})
        return false;
    *formatted.ptr = '\0';
    const bool submitted =
        ImGui::InputText(label,
                         text.data(),
                         text.size(),
                         ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_EnterReturnsTrue);
    std::size_t parsed{};
    const auto end = text.data() + std::strlen(text.data());
    const auto result = std::from_chars(text.data(), end, parsed);
    if (result.ec != std::errc{} || result.ptr != end || parsed == 0) {
        ImGui::TextUnformatted("Entier positif representable requis");
        return false;
    }
    if (!submitted || parsed == value)
        return false;
    value = parsed;
    return true;
}
} // namespace

bool drawIncrementalGraphControls(rgn::NavigationIncrementalSettings& settings) {
    ImGui::PushID(&settings);
    bool changed = choice("Algorithme retenu", settings.algorithm, algorithms);
    changed |= choice("Calcul", settings.computeBackend, backends);
    changed |= quota("Noeuds max", settings.maximumNodes);
    changed |= quota("Aretes max", settings.maximumPortals);
    changed |= quota("Expansions max", settings.maximumExpansions);
    ImGui::TextDisabled("Plafonds : valider avec Entree");
    ImGui::TextWrapped("Les combinaisons non prises en charge sont refusees ; "
                       "le backend choisi n'est jamais remplace automatiquement.");
    if (!settings.valid())
        ImGui::TextUnformatted("Configuration de routage invalide");
    ImGui::PopID();
    return changed;
}
} // namespace rgn_editor
