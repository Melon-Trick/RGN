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
        &&(!values.checks||valid(*values.checks))&&(!values.execution||valid(*values.execution));
}
bool keyLimit(const NavigationOverrides* layer,std::size_t maximum){return layer&&layer->strategy&&layer->strategy->size()>maximum;}
bool forbidden(const NavigationOverrides& patch,NavigationOverridePolicy allowed){
    return (patch.strategy&&!allowed.strategy)||(patch.search&&!allowed.search)||(patch.checks&&!allowed.checks)
        ||(patch.sequence&&!allowed.sequence)||(patch.execution&&!allowed.execution)||(patch.maximumPathBytes&&!allowed.path);
}
void apply(NavigationSettings& values,NavigationOrigins& origins,const NavigationOverrides& patch,ConfigurationOrigin origin){
    if(patch.strategy){values.strategy=*patch.strategy;origins.strategy=origin;}
    if(patch.search){values.search=*patch.search;origins.search=origin;}
    if(patch.checks){values.checks=*patch.checks;origins.checks=origin;}
    if(patch.sequence){values.sequence=*patch.sequence;origins.sequence=origin;}
    if(patch.execution){values.execution=*patch.execution;origins.execution=origin;}
    if(patch.maximumPathBytes){values.maximumPathBytes=*patch.maximumPathBytes;origins.path=origin;}
}
}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::common(const NavigationSettings& v,SourceRevision r)noexcept{common_=&v;commonRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::profile(const NavigationOverrides& v,SourceRevision r)noexcept{profile_=&v;profileRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::request(const NavigationOverrides& v,SourceRevision r)noexcept{request_=&v;requestRevision_=r;return *this;}
NavigationConfigurationBuilder& NavigationConfigurationBuilder::requestPolicy(NavigationOverridePolicy v)noexcept{policy_=v;return *this;}
NavigationConfigurationResult NavigationConfigurationBuilder::resolve(SourceRevision revision,std::size_t maximum)const noexcept try {
    if(!common_||!policy_)return {ConfigurationStatus::invalidSettings,{}};
    if(common_->strategy.size()>maximum||keyLimit(profile_,maximum)||keyLimit(request_,maximum))return {ConfigurationStatus::keyLimit,{}};
    if(common_->strategy.empty()||!valid(common_->checks)||!valid(common_->execution)
        ||(profile_&&!valid(*profile_,maximum))||(request_&&!valid(*request_,maximum)))return {ConfigurationStatus::invalidSettings,{}};
    if(request_&&forbidden(*request_,*policy_))return {ConfigurationStatus::forbiddenOverride,{}};
    auto values=*common_;constexpr auto common=ConfigurationOrigin::common;
    NavigationOrigins origins{common,common,common,common,common,common};
    if(profile_)apply(values,origins,*profile_,ConfigurationOrigin::profile);
    if(request_)apply(values,origins,*request_,ConfigurationOrigin::request);
    return {ConfigurationStatus::ready,NavigationConfiguration(std::move(values),origins,{revision,commonRevision_,profileRevision_,requestRevision_})};
}catch(const std::bad_alloc&){return {ConfigurationStatus::allocationFailure,{}};}
} // namespace rgn
