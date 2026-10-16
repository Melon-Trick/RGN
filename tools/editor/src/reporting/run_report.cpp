#include <algorithm>

#include <rgn_editor/reporting/run_report.h>

namespace rgn_editor {
const char* verdictName(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "not_applicable";
        case RunVerdict::running:
            return "running";
        case RunVerdict::succeeded:
            return "succeeded";
        case RunVerdict::failed:
            return "failed";
        case RunVerdict::incomplete:
            return "incomplete";
    }
    return "incomplete";
}
const char* verdictLabel(RunVerdict verdict) {
    switch (verdict) {
        case RunVerdict::empty:
            return "Aucun trajet";
        case RunVerdict::running:
            return "En cours";
        case RunVerdict::succeeded:
            return "Arrivee reussie";
        case RunVerdict::failed:
            return "Echec";
        case RunVerdict::incomplete:
            return "Incomplet";
    }
    return "Incomplet";
}
RunVerdict RunReport::navigation() const {
    if (!error.empty())
        return RunVerdict::failed;
    bool any = false, pending = false;
    for (const auto& actor : agents) {
        if (actor.navigation == RunVerdict::failed || actor.failure)
            return RunVerdict::failed;
        any |= actor.navigation != RunVerdict::empty;
        pending |= actor.navigation == RunVerdict::running;
    }
    return !any      ? RunVerdict::empty
           : pending ? (stopped ? RunVerdict::incomplete : RunVerdict::running)
                     : RunVerdict::succeeded;
}
bool RunReport::failed() const {
    return navigation() == RunVerdict::failed
           || std::any_of(agents.begin(), agents.end(), [](const auto& actor) {
                  return actor.failure.has_value();
              });
}
bool RunReport::hasOnlyStallFailures() const {
    if (!error.empty())
        return false;
    bool stalled = false;
    for (const auto& actor : agents) {
        if (actor.bodyFailed || (actor.navigation == RunVerdict::failed && !actor.failure)
            || (actor.failure && actor.failure->code != "stalled"))
            return false;
        stalled |= actor.failure.has_value();
    }
    return stalled;
}
} // namespace rgn_editor
