// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/movement/movement_registry.h>
#include <utility>
namespace rgn {
bool MovementRegistry::add(std::string key,std::shared_ptr<const MovementModel> model){
    if(key.empty()||!model)return false;
    return models_.emplace(std::move(key),std::move(model)).second;
}
std::shared_ptr<const MovementModel> MovementRegistry::find(std::string_view key)const noexcept{
    const auto found=models_.find(key);return found==models_.end()?nullptr:found->second;
}
}
