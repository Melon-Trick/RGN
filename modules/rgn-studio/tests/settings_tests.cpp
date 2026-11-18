// Original RGN code; see modules/LICENSE.
#include "application/settings.h"
#include <array>
#include <cstdio>
#include <initializer_list>

using rgn::studio::parseArguments;
using namespace std::literals;

namespace {
bool accepts(std::initializer_list<std::string_view> arguments) {
    const auto result = parseArguments({arguments.begin(), arguments.size()});
    return result.settings.has_value() && result.settings->valid();
}
bool refuses(std::initializer_list<std::string_view> arguments) {
    const auto result = parseArguments({arguments.begin(), arguments.size()});
    return !result.settings && !result.help && !result.error.empty();
}
}
int main() {
    if (!accepts({}) || !accepts({"--width", "640", "--height", "480", "--font-size", "14"}))
        return 1;
    const auto inherited = parseArguments({});
    const auto enabled = parseArguments(std::array{"--following"sv, "on"sv});
    const auto disabled = parseArguments(std::array{"--following"sv, "off"sv});
    const auto replaced =
        parseArguments(std::array{"--following"sv, "on"sv, "--following"sv, "off"sv});
    if (inherited.settings->following || !enabled.settings || !disabled.settings
        || !replaced.settings || enabled.settings->following != true
        || disabled.settings->following != false || replaced.settings->following != false
        || !refuses({"--following"}) || !refuses({"--following", "true"})
        || !refuses({"--following", ""})
        || !refuses({"--following", "on", "--following", "invalid"})
        || !accepts({"--following",
                     "on",
                     "--domain",
                     "volume",
                     "--scenario",
                     "forward",
                     "--frames",
                     "20",
                     "--simulation-delta",
                     "0.05"}))
        return 9;
    const auto smoothed = parseArguments(
        std::array{"--domain"sv, "mixed"sv, "--coordination"sv, "on"sv, "--smoothing"sv, "on"sv});
    if (inherited.settings->smoothing || !smoothed.settings || smoothed.settings->smoothing != true
        || !accepts({"--smoothing", "on", "--smoothing", "off", "--coordination", "on"})
        || !refuses({"--smoothing", "maybe"})
        || !refuses({"--domain", "volume", "--coordination", "on", "--smoothing", "on"})
        || !refuses({"--domain", "volume", "--neighbor", "passage", "--smoothing", "on"}))
        return 22;
    if (!accepts({"--domain", "ground"}) || !accepts({"--domain", "volume"})
        || !refuses({"--domain", "unknown"}))
        return 8;
    const auto coordinated =
        parseArguments(std::array{"--domain"sv, "volume"sv, "--coordination"sv, "on"sv});
    const auto simultaneous =
        parseArguments(std::array{"--domain"sv, "volume"sv, "--coordination"sv, "simultaneous"sv});
    const auto rolling = parseArguments(
        std::array{"--coordination-window"sv, "2"sv, "--coordination"sv, "simultaneous"sv});
    if (!coordinated.settings || !coordinated.settings->coordinated
        || coordinated.settings->simultaneousCoordination || !simultaneous.settings
        || !simultaneous.settings->coordinated || !simultaneous.settings->simultaneousCoordination
        || !rolling.settings || rolling.settings->coordinationWindow != 2
        || !refuses({"--coordination-window", "2"})
        || !refuses({"--coordination", "on", "--coordination-window", "0"})
        || !accepts({"--domain",
                     "volume",
                     "--coordination",
                     "on",
                     "--scenario",
                     "resume",
                     "--frames",
                     "20"})
        || !accepts({"--domain", "ground", "--coordination", "on"})
        || !accepts({"--domain", "mixed", "--coordination", "on"})
        || !refuses({"--domain", "mixed", "--coordination", "on", "--coordination-window", "2"})
        || !refuses({"--domain", "volume", "--coordination", "on", "--following", "on"})
        || !refuses({"--domain", "volume", "--coordination", "true"}))
        return 10;
    if (!accepts({"--domain", "volume", "--neighbor", "passage"})
        || !accepts({"--domain", "volume", "--neighbor", "detour"})
        || !accepts({"--domain", "volume", "--neighbor", "transition-detour"})
        || !accepts({"--domain",
                     "volume",
                     "--neighbor",
                     "signal-loss",
                     "--scenario",
                     "forward",
                     "--frames",
                     "30"})
        || !refuses({"--domain", "volume", "--neighbor", "unknown"})
        || !refuses({"--domain", "ground", "--neighbor", "conflict"})
        || !refuses({"--domain", "volume", "--neighbor", "conflict", "--coordination", "on"})
        || !refuses({"--domain", "volume", "--neighbor", "passage", "--following", "on"}))
        return 11;
    if (!accepts({"--domain", "ground", "--local-steering", "retarget"})
        || !accepts({"--domain",
                     "volume",
                     "--local-steering",
                     "signal-loss",
                     "--simulation-delta",
                     "0.125"})
        || !accepts({"--domain", "volume", "--local-steering", "revoked", "--frames", "12"})
        || !refuses({"--local-steering", "unknown"})
        || !refuses({"--domain", "mixed", "--local-steering", "retarget"})
        || !refuses({"--domain", "volume", "--local-steering", "retarget", "--coordination", "on"})
        || !refuses({"--domain", "volume", "--local-steering", "retarget", "--neighbor", "passage"})
        || !refuses({"--local-steering", "retarget", "--following", "on"})
        || !refuses({"--local-steering", "retarget", "--scenario", "forward", "--frames", "12"}))
        return 12;
    const auto playerView = parseArguments(std::array{"--player-view"sv, "on"sv});
    if (inherited.settings->playerView || !playerView.settings || !playerView.settings->playerView
        || !refuses({"--player-view", "yes"}))
        return 2;
    const std::array explicitArguments{"--width"sv,
                                       "900"sv,
                                       "--frames"sv,
                                       "7"sv,
                                       "--frame-profile"sv,
                                       "4"sv,
                                       "--capture"sv,
                                       "chosen.ppm"sv,
                                       "--capture-bytes"sv,
                                       "12345"sv};
    const auto chosen = parseArguments(explicitArguments);
    if (!chosen.settings || chosen.settings->width != 900 || chosen.settings->maximumFrames != 7
        || chosen.settings->frameProfileSamples != 4 || chosen.settings->capturePath != "chosen.ppm"
        || chosen.settings->maximumCaptureBytes != 12345)
        return 2;
    if (!refuses({"--width", "-1"}) || !refuses({"--height", "0"})
        || !refuses({"--font-size", "nan"}) || !refuses({"--font-size", "inf"})
        || !refuses({"--inspector-share", "0"}) || !refuses({"--inspector-share", "1"}))
        return 3;
    if (!refuses({"--capture", "image.ppm"}) || !refuses({"--capture-bytes", "0"})
        || !refuses({"--frame-profile", "2"}) || !refuses({"--frames", "7", "--frame-profile", "8"})
        || !refuses({"--frames", "7", "--frame-profile", "0"})
        || !refuses({"--frames", "18446744073709551616"}))
        return 4;
    if (!refuses({"--width"}) || !refuses({"--unknown", "2"}) || !refuses({"--width", "640junk"})
        || !parseArguments(std::array{"--help"sv}).help)
        return 5;
    if (!accepts({"--yaw",
                  "-0.8",
                  "--pitch",
                  "0.6",
                  "--field-of-view",
                  "1.1",
                  "--target-bytes",
                  "80000"})
        || !refuses({"--pitch", "nan"}) || !refuses({"--field-of-view", "0"})
        || !refuses({"--render-vertices", "0"}) || !refuses({"--render-commands", "0"}))
        return 6;
    if (!accepts({"--scenario", "forward", "--frames", "20", "--simulation-delta", "0.05"})
        || !accepts({"--scenario", "edit", "--frames", "20", "--simulation-delta", "0.05"})
        || !refuses({"--scenario", "forward"}) || !refuses({"--simulation-delta", "0.05"})
        || !refuses({"--scenario", "unknown", "--frames", "20"}))
        return 7;
    if (!accepts({"--domain",
                  "ground",
                  "--scenario",
                  "recovery",
                  "--frames",
                  "20",
                  "--recovery-impulse",
                  ".25"})
        || !accepts({"--domain",
                     "volume",
                     "--scenario",
                     "recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     "-.25"})
        || !refuses({"--scenario", "recovery", "--frames", "20"})
        || !accepts({"--domain",
                     "ground",
                     "--coordination",
                     "on",
                     "--scenario",
                     "recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25"})
        || !refuses({"--domain",
                     "volume",
                     "--coordination",
                     "on",
                     "--scenario",
                     "regional-recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25"})
        || !refuses({"--scenario", "recovery", "--frames", "20", "--recovery-impulse", "0"})
        || !accepts({"--domain",
                     "mixed",
                     "--scenario",
                     "recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25"})
        || !refuses({"--domain",
                     "mixed",
                     "--coordination",
                     "on",
                     "--scenario",
                     "recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25"})
        || !refuses({"--scenario", "forward", "--frames", "20", "--recovery-impulse", ".25"}))
        return 13;
    if (!accepts({"--domain",
                  "volume",
                  "--scenario",
                  "regional-recovery",
                  "--frames",
                  "20",
                  "--recovery-impulse",
                  ".25"})
        || !refuses({"--domain",
                     "ground",
                     "--scenario",
                     "regional-recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25"})
        || !refuses({"--domain",
                     "volume",
                     "--scenario",
                     "regional-recovery",
                     "--frames",
                     "20",
                     "--recovery-impulse",
                     ".25",
                     "--following",
                     "on"}))
        return 14;
    if (!accepts({"--domain", "volume", "--scenario", "regional-passage", "--frames", "144"})
        || !accepts(
            {"--domain", "volume", "--scenario", "regional-passage-unknown", "--frames", "144"})
        || !accepts(
            {"--domain", "volume", "--scenario", "regional-passage-revoked", "--frames", "40"})
        || !accepts(
            {"--domain", "volume", "--scenario", "regional-passage-brake", "--frames", "64"})
        || !accepts({"--domain", "ground", "--scenario", "regional-passage", "--frames", "144"})
        || !accepts(
            {"--domain", "ground", "--scenario", "regional-passage-unknown", "--frames", "180"})
        || !accepts(
            {"--domain", "ground", "--scenario", "regional-passage-closure", "--frames", "256"})
        || !accepts(
            {"--domain", "ground", "--scenario", "regional-passage-joint", "--frames", "256"})
        || !accepts(
            {"--domain", "volume", "--scenario", "regional-passage-joint-brake", "--frames", "256"})
        || !accepts({"--domain",
                     "volume",
                     "--scenario",
                     "regional-availability",
                     "--recovery-impulse",
                     "0.25",
                     "--frames",
                     "256"})
        || !refuses({"--domain", "volume", "--scenario", "regional-availability"})
        || !accepts({"--domain",
                     "ground",
                     "--scenario",
                     "regional-passage-availability",
                     "--frames",
                     "256"})
        || !refuses({"--domain", "mixed", "--scenario", "regional-passage", "--frames", "180"})
        || !refuses({"--domain",
                     "volume",
                     "--scenario",
                     "regional-passage",
                     "--frames",
                     "144",
                     "--coordination",
                     "on"}))
        return 15;
    std::puts("5 settings categories passed; parsing performs no IO or graphics initialization.");
    return 0;
}
