// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "../search/raw/source.h"
#include <rgn/planning/regional_route.h>

namespace rgn_java::jni::navigation::regional {
// Call-local adapter over the same SearchSpace used to produce the guide.
// No query, copied graph, authority or retained guide is added here.
class Topology final : public rgn::RegionalRouteTopology {
public:
    enum class Input {
        captured,
        declared
    };
    Topology(JNIEnv&, jobject, std::size_t maximumCallbackBytes, Input = Input::captured);
    rgn::SourceRevision revision() const noexcept override {
        return host_.revision();
    }
    rgn::SearchSourceStatus exhaustionStatus() const noexcept override {
        return host_.exhaustion();
    }
    rgn::SearchEvaluation evaluate(rgn::SearchState s, rgn::WorkContext& w) override {
        return host_.evaluate(s, w);
    }
    rgn::SearchSourceStatus
    expand(rgn::SearchState s, rgn::SearchTransitionSink& sink, rgn::WorkContext& w) override {
        return host_.expand(s, sink, w);
    }
    rgn::RegionalRouteAnchor anchor(rgn::SearchState, rgn::WorkContext&) override;
    rgn::RegionalRouteLink
    link(rgn::SearchState, rgn::SearchState, rgn::SearchAction, rgn::WorkContext&) override;
    rgn::RegionalRouteLink linkSelected(rgn::SearchState,
                                        rgn::SearchState,
                                        rgn::SearchAction,
                                        const rgn::NavigationConfiguration&,
                                        rgn::WorkContext&) override;

private:
    template <class Result, class Function>
    Result query(rgn::WorkContext&, Function&&);
    rgn::RegionalRouteLink readLink(rgn::SearchState,
                                    rgn::SearchState,
                                    rgn::SearchAction,
                                    rgn::WorkContext&,
                                    const rgn::NavigationConfiguration*);
    raw::Host host_;
    CallbackDispatch dispatch_;
    const std::size_t callbackBytes_;
    const Input input_;
    jmethodID anchor_{}, link_{};
};
}
