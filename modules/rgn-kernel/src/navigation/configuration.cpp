// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/navigation/configuration.h>
#include <cmath>

namespace rgn {
namespace {
bool nonnegative(double value){return std::isfinite(value)&&value>=0;}
bool valid(const MovementChecks& checks){return nonnegative(checks.positionTolerance)&&nonnegative(checks.velocityTolerance);}
bool valid(const MovementExecutionSettings& settings){return nonnegative(settings.positionTolerance)&&nonnegative(settings.velocityTolerance)
    &&nonnegative(settings.timeTolerance)&&std::isfinite(settings.maximumStep)&&settings.maximumStep>0;}
bool valid(const NavigationOverrides& values,std::size_t maximum){
    return (!values.strategy||(!values.strategy->empty()&&values.strategy->size()<=maximum))
        &&(!values.checks||valid(*values.checks))&&(!values.execution||valid(*values.execution))
        &&(!values.steering||validSteeringSettings(*values.steering))
        &&(!values.smoothing||(validSmoothingSettings(*values.smoothing)&&values.smoothing->strategy.size()<=maximum));
}
bool keyLimit(const NavigationOverrides* layer,std::size_t maximum){return layer&&((layer->strategy&&layer->strategy->size()>maximum)
    ||(layer->smoothing&&layer->smoothing->strategy.size()>maximum));}
bool forbidden(const NavigationOverrides& patch,NavigationOverridePolicy allowed){
    return (patch.strategy&&!allowed.strategy)||(patch.search&&!allowed.search)||(patch.checks&&!allowed.checks)
        ||(patch.sequence&&!allowed.sequence)||(patch.execution&&!allowed.execution)||(patch.maximumPathBytes&&!allowed.path)
        ||(patch.incremental&&!allowed.incremental)||(patch.steering&&!allowed.steering)||(patch.smoothing&&!allowed.smoothing);
}
void apply(NavigationSettings& values,NavigationOrigins& origins,const NavigationOverrides& patch,ConfigurationOrigin origin){
    if(patch.strategy){values.strategy=*patch.strategy;origins.strategy=origin;}
    if(patch.search){values.search=*patch.search;origins.search=origin;}
    if(patch.checks){values.checks=*patch.checks;origins.checks=origin;}
    if(patch.sequence){values.sequence=*patch.sequence;origins.sequence=origin;}
    if(patch.execution){values.execution=*patch.execution;origins.execution=origin;}
    if(patch.maximumPathBytes){values.maximumPathBytes=*patch.maximumPathBytes;origins.path=origin;}
    if(patch.incremental){values.incremental=*patch.incremental;origins.incremental=origin;}
    if(patch.steering){values.steering=*patch.steering;origins.steering=origin;}
    if(patch.smoothing){values.smoothing=*patch.smoothing;origins.smoothing=origin;}
}
}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::common(const NavigationSettings& v,SourceRevision r)noexcept{common_=&v;commonRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::profile(const NavigationOverrides& v,SourceRevision r)noexcept{profile_=&v;profileRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::request(const NavigationOverrides& v,SourceRevision r)noexcept{request_=&v;requestRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::requestPolicy(NavigationOverridePolicy v)noexcept{policy_=v;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::base(const NavigationConfiguration& value)noexcept{base_=&value;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::movements(const MovementCatalogue& catalogue,std::span<const std::string_view> selection,
    SourceRevision revision,std::span<const MovementOverride> overrides)noexcept{
    catalogue_=&catalogue;selection_=selection;movementProfileRevision_=revision;movementOverrides_=overrides;return *this;
}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::movementRequest(const MovementRequestOverrides& value,SourceRevision revision)noexcept{
    movementRequest_=&value;movementRequestRevision_=revision;return *this;
}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::movementRequestPolicy(MovementRequestPolicy value)noexcept{movementPolicy_=value;return *this;}
NavigationConfigurationResult NavigationConfigurationBuilder::resolveNavigation(SourceRevision revision,std::size_t maximum)const noexcept try {
    if(base_&&(common_||profile_||base_->provenance_.request||(base_->movementProvenance_&&base_->movementProvenance_->request)
        ||(base_->hasMovements()&&catalogue_)))return {ConfigurationStatus::invalidSettings,{}};
    const auto* common=base_?&base_->values_:common_;
    const auto policy=policy_?policy_:(base_?std::optional{base_->requestPolicy_}:std::nullopt);
    if(!common||!policy)return {ConfigurationStatus::invalidSettings,{}};
    if(base_){const auto& p=*policy;const auto& allowed=base_->requestPolicy_;
        if((p.strategy&&!allowed.strategy)||(p.search&&!allowed.search)||(p.checks&&!allowed.checks)
            ||(p.sequence&&!allowed.sequence)||(p.execution&&!allowed.execution)||(p.path&&!allowed.path)
            ||(p.incremental&&!allowed.incremental)||(p.steering&&!allowed.steering)||(p.smoothing&&!allowed.smoothing))return {ConfigurationStatus::forbiddenOverride,{}};
    }
    if(common->strategy.size()>maximum||(common->smoothing&&common->smoothing->strategy.size()>maximum)
        ||keyLimit(profile_,maximum)||keyLimit(request_,maximum))return {ConfigurationStatus::keyLimit,{}};
    if(common->strategy.empty()||!valid(common->checks)||!valid(common->execution)||(common->steering&&!validSteeringSettings(*common->steering))
        ||(common->smoothing&&!validSmoothingSettings(*common->smoothing))
        ||(profile_&&!valid(*profile_,maximum))||(request_&&!valid(*request_,maximum)))return {ConfigurationStatus::invalidSettings,{}};
    if(request_&&forbidden(*request_,*policy))return {ConfigurationStatus::forbiddenOverride,{}};
    auto values=*common;constexpr auto fromCommon=ConfigurationOrigin::common;
    NavigationOrigins origins=base_?base_->origins_:NavigationOrigins{fromCommon,fromCommon,fromCommon,fromCommon,fromCommon,fromCommon,
        common->incremental?std::optional{fromCommon}:std::nullopt,common->steering?std::optional{fromCommon}:std::nullopt,
        common->smoothing?std::optional{fromCommon}:std::nullopt};
    if(profile_)apply(values,origins,*profile_,ConfigurationOrigin::profile);
    if(request_)apply(values,origins,*request_,ConfigurationOrigin::request);
    NavigationConfiguration result(std::move(values),origins,{revision,base_?base_->provenance_.common:commonRevision_,base_?base_->provenance_.profile:profileRevision_,requestRevision_});
    result.requestPolicy_=*policy;return {ConfigurationStatus::ready,std::move(result)};
}catch(const std::bad_alloc&){return {ConfigurationStatus::allocationFailure,{}};}
NavigationConfigurationResult NavigationConfigurationBuilder::resolve(SourceRevision revision,std::size_t maximum)const noexcept{
    if(catalogue_||movementRequest_||movementPolicy_||(base_&&base_->hasMovements()))return {ConfigurationStatus::resourcesRequired,{}};
    return resolveNavigation(revision,maximum);
}
} // namespace rgn
