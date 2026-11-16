// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "query.h"
#include "../detail/factory_state.h"
#include "../../../support/callback_dispatch.h"
namespace rgn_java::jni::navigation::raw {
enum class GraphAccounting : unsigned char {
    typed,
    wire
};
class Host {
public:
    Host(JNIEnv&,
         jobject,
         bool graph,
         std::size_t maximumCallbackBytes,
         GraphAccounting = GraphAccounting::typed);
    rgn::SourceRevision revision() const noexcept;
    bool matchesSource(jobject source) const {
        return dispatch_.call(false, [&](JNIEnv& env, jclass, jobject retained) {
            return env.IsSameObject(retained, source) == JNI_TRUE;
        });
    }
    bool invalidMetadata() const noexcept {
        return invalidMetadata_;
    }
    rgn::SearchSourceStatus exhaustion() const noexcept;
    rgn::SearchEvaluation evaluate(rgn::SearchState, rgn::WorkContext&);
    rgn::SearchSourceStatus expand(rgn::SearchState, rgn::SearchTransitionSink&, rgn::WorkContext&);
    rgn::SearchPresence presence(rgn::SearchState, rgn::WorkContext&);
    rgn::SearchBound estimate(rgn::SearchState, rgn::SearchState, rgn::WorkContext&);
    rgn::SearchSourceStatus
    arcs(rgn::SearchState, rgn::SearchAdjacency, rgn::SearchArcSink&, rgn::WorkContext&);

private:
    template <class Result, class Function>
    Result run(rgn::WorkContext&, std::size_t, Result, Function&&);
    CallbackDispatch dispatch_;
    const std::size_t callbackBytes_;
    jmethodID revision_{}, exhaustion_{}, evaluate_{}, expand_{}, presence_{}, estimate_{}, arcs_{};
    const GraphAccounting accounting_;
    bool busy_{};
    mutable bool invalidMetadata_{};
};
class Space final : public rgn::SearchSpace {
public:
    Space(JNIEnv& env, jobject source, std::size_t cap) : host_(env, source, false, cap) {}
    rgn::SourceRevision revision() const noexcept override {
        return host_.revision();
    }
    bool matchesSource(jobject source) const {
        return host_.matchesSource(source);
    }
    bool invalidMetadata() const noexcept {
        return host_.invalidMetadata();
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

private:
    Host host_;
};
class Graph final : public rgn::RevisableSearchGraph {
public:
    Graph(JNIEnv& env,
          jobject source,
          std::size_t cap,
          GraphAccounting accounting = GraphAccounting::typed)
        : host_(env, source, true, cap, accounting) {}
    rgn::SourceRevision revision() const noexcept override {
        return host_.revision();
    }
    bool invalidMetadata() const noexcept {
        return host_.invalidMetadata();
    }
    rgn::SearchSourceStatus exhaustionStatus() const noexcept override {
        return host_.exhaustion();
    }
    rgn::SearchPresence presence(rgn::SearchState s, rgn::WorkContext& w) const override {
        return host_.presence(s, w);
    }
    rgn::SearchBound
    estimate(rgn::SearchState a, rgn::SearchState b, rgn::WorkContext& w) const override {
        return host_.estimate(a, b, w);
    }
    rgn::SearchSourceStatus arcs(rgn::SearchState s,
                                 rgn::SearchAdjacency a,
                                 rgn::SearchArcSink& sink,
                                 rgn::WorkContext& w) const override {
        return host_.arcs(s, a, sink, w);
    }

private:
    mutable Host host_;
};
}
