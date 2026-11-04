// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include "scene/preview.h"
#include "simulation/ground_world.h"
#include <rgn/movement/movement_builder.h>
#include <rgn/movement/movement_registry.h>
#include <rgn/navigation/navigation.h>
#include <array>
#include <string>

namespace rgn::studio {
struct JourneySettings {
    MovementDescription walk,dash,jump;
    std::array<double,3> durations;
    GroundMovementSettings generation;GroundMovementLimits sourceLimits;
    MovementChecks checks;SearchLimits searchLimits;MovementExecutionSettings execution;
    simulation::ForceBodySettings physics;Vec3 gravity;
    unsigned maximumSubdivision;
    std::uint64_t navigationWork,physicalWork,searchExpansionsPerTick;
    double physicalStep,playbackRate;
    std::size_t maximumStepsPerFrame,previewSamplesPerAction,maximumPreviewBytes,maximumPathBytes;
    MovementSequenceLimits sequenceLimits;
    std::string strategy;std::size_t maximumStrategyKeyLength;
};
JourneySettings defaultJourneySettings();
enum class JourneyPhase { idle,planning,ready,executing,stopping,arrived,stopped,failed };
struct PredictionSegment{Vec3 from,to;std::size_t model;};
struct JourneyView {
    MovementObservation observation;
    std::span<const PredictionSegment> prediction;
};
enum class JourneyAction{none,planForward,planReverse,play,pause,step,interrupt};
enum class EditPhase{none,queued,waitingForStop,published,refused};
enum class EditIssue{none,geometryLimit,buildOrDefinition,settings,bodyShape,bodyState,collision,allocation,revisionExhausted};
struct EditReport{EditPhase phase;EditIssue issue;SourceRevision revision;};
struct JourneyReport {
    JourneyPhase phase;bool playing,pending;
    std::uint64_t navigationWork,physicalWork;double backlog;
    std::size_t action;std::string_view model,problem;
    SearchStatus search;SearchSourceStatus source;ExecutionProblem execution;
    NavigationProblem navigation;
};
// GUI submits bounded intents and borrows read-only facts. It cannot call the
// actuator or advance physics. Composition schedules frame() independently.
class IJourneyControl {
public:
    virtual ~IJourneyControl()=default;
    virtual bool request(JourneyAction)noexcept=0;
    virtual JourneyReport report()const noexcept=0;
    virtual JourneyView view()const noexcept=0;
    virtual bool requestEdit(const PreviewDefinition&,const JourneySettings&)=0;
    virtual EditReport editReport()const noexcept=0;
    virtual const JourneySettings& settings()const noexcept=0;
};
// Private development composition. Kernel contracts choose/validate/track;
// the shared development host alone owns physical effects. No GPU or IO.
class GroundJourney final:public IJourneyControl {
public:
    GroundJourney(PreviewScene&,const GroundBuilder&,JourneySettings,MovementBody,std::pmr::memory_resource&);
    ~GroundJourney();
    bool plan(bool reverse=false);
    void play()noexcept;
    void pause()noexcept{playing_=false;}
    void interrupt()noexcept;
    void step();
    void frame(double elapsedSeconds);
    JourneyView view()const noexcept override{return {host_.snapshot(),prediction_};}
    bool request(JourneyAction)noexcept override;
    JourneyReport report()const noexcept override;
    bool requestEdit(const PreviewDefinition&,const JourneySettings&)override;
    EditReport editReport()const noexcept override{return {editPhase_,editIssue_,scene_.ground().mesh->revision()};}
    const JourneySettings& settings()const noexcept override{return settings_;}
    JourneyPhase phase()const noexcept{return phase_;}
    bool playing()const noexcept{return playing_;}
    double backlogSeconds()const noexcept{return accumulated_;}
    std::string_view problem()const noexcept{return problem_;}
    std::uint64_t navigationUsed()const noexcept{return navigation_?navigation_->used():0;}
    std::uint64_t physicalUsed()const noexcept{return physical_?physical_->used():0;}
    const SearchReport& searchReport()const noexcept{return navigationReport_.search;}
    const ExecutionProblem& executionProblem()const noexcept{return executionProblem_;}
    std::size_t actionIndex()const noexcept{return next_;}
    std::string_view currentModel()const noexcept{return modelName_;}
private:
    static simulation::GroundWorld world(const PreviewScene&,const JourneySettings&,MovementBody);
    struct Profile{
        MovementRegistry registry;std::array<std::shared_ptr<const MovementModel>,3> models;
    };
    static Profile profile(const JourneySettings&,std::uint64_t revision);
    static NavigationConfiguration configuration(const JourneySettings&,SourceRevision);
    struct EditRequest{PreviewDefinition definition;JourneySettings settings;};
    struct EditCandidate;
    void stageEdit();void publishEdit();void retireRoute()noexcept;
    void advance();void found();void synchronize();void fail(const char*);
    std::size_t modelIndex(const MovementModel&)const;
    PreviewScene& scene_;const GroundBuilder& builder_;JourneySettings settings_;MovementBody body_;std::pmr::memory_resource& memory_;
    simulation::GroundWorld world_;simulation::ForceHost host_;
    MovementRegistry models_;std::array<std::shared_ptr<const MovementModel>,3> configured_;
    std::optional<WorkBudget> navigation_,physical_;
    std::unique_ptr<NavigationPlan> plan_;
    std::vector<PredictionSegment> prediction_;
    std::optional<MovementExecution> execution_;
    NavigationReport navigationReport_{};ExecutionProblem executionProblem_{};
    JourneyPhase phase_{JourneyPhase::idle};bool playing_{};double accumulated_{};
    std::uint64_t attempt_{};std::size_t next_{};std::string problem_;std::string_view modelName_;
    JourneyAction queued_{JourneyAction::none};
    std::optional<EditRequest> requestedEdit_;std::unique_ptr<EditCandidate> pendingEdit_;
    EditPhase editPhase_{EditPhase::none};EditIssue editIssue_{EditIssue::none};
};
const char* journeyPhaseName(JourneyPhase)noexcept;
const char* editPhaseName(EditPhase)noexcept;
const char* editIssueName(EditIssue)noexcept;
} // namespace rgn::studio
