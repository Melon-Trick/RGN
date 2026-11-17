// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include <rgn/motion/steering_recipe.h>
#include <rgn/support/quota_resource.h>
#include <rgn/support/shared_resource_allocator.h>

namespace rgn {
namespace steering_detail {
struct RecipeStorage {
    explicit RecipeStorage(std::pmr::memory_resource& memory)
        : radial(&memory), tangential(&memory), linear(&memory), normal(&memory), facing(&memory),
          drive(&memory) {}
    std::pmr::string radial, tangential, linear, normal, facing, drive;
    bool normalVelocity{};
    SteeringRecipeStatistics statistics{};
};
}
namespace {
struct Leave {
    bool& busy;
    ~Leave() {
        busy = false;
    }
};
std::optional<std::string_view> selected(const std::pmr::string& key) noexcept {
    return key.empty() ? std::nullopt : std::optional<std::string_view>{key};
}
SteeringRecipeAxes axes(const steering_detail::RecipeStorage& data) noexcept {
    return {selected(data.radial),
            selected(data.tangential),
            selected(data.linear),
            selected(data.normal),
            selected(data.facing),
            selected(data.drive),
            data.normalVelocity};
}
template <class T>
std::optional<T> copied(const T* value) noexcept {
    return value ? std::optional<T>{*value} : std::nullopt;
}
}
SteeringRecipe::SteeringRecipe(std::shared_ptr<const steering_detail::RecipeStorage> data)
    : data_(std::move(data)) {}
SteeringRecipeAxes SteeringRecipe::axes() const& noexcept {
    return data_ ? rgn::axes(*data_) : SteeringRecipeAxes{};
}
SteeringRecipeStatistics SteeringRecipe::statistics() const noexcept {
    return data_ ? data_->statistics : SteeringRecipeStatistics{};
}
SteeringRecipeBinding SteeringRecipe::bind(const SteeringComposition& input,
                                           WorkBudget& work) const noexcept {
    const auto before = work.used();
    const auto failed = [&](SteeringStatus status) {
        return SteeringRecipeBinding{status, {}, work.used() - before};
    };
    if (!data_)
        return failed(SteeringStatus::invalidInput);
    if (!work.consume(1))
        return failed(SteeringStatus::workLimit);
    const auto keys = axes();
    if (bool(input.facing) != bool(keys.facing))
        return failed(keys.facing ? SteeringStatus::missingFacingObservation
                                  : SteeringStatus::invalidInput);
    if (bool(input.normal) != bool(keys.normal))
        return failed(keys.normal ? SteeringStatus::missingPlane : SteeringStatus::invalidInput);
    if (bool(input.drive) != bool(keys.drive) || bool(input.normalVelocity) != keys.normalVelocity)
        return failed(SteeringStatus::invalidInput);
    auto status = SteeringStatus::invalidInput;
    const auto matches = [&](std::optional<std::string_view> supplied,
                             std::optional<std::string_view> expected) {
        if (!supplied)
            return true;
        if (!expected)
            return false;
        if (supplied->empty())
            return true;
        if (!supplied->data() || supplied->size() != expected->size())
            return false;
        if (!work.consume(supplied->size())) {
            status = SteeringStatus::workLimit;
            return false;
        }
        return *supplied == *expected;
    };
    // B supplied key characters: O(B) charged comparison, O(1) record/stack
    // storage, no allocation. All seven pointed-to records are copied by value.
    // No host query, clock update or retained per-agent history. Atomic shared
    // ownership operations and downstream validation/evaluation costs are extra.
    if (!matches(input.radial, keys.radial) || !matches(input.tangential, keys.tangential)
        || !matches(input.linear, keys.linear)
        || !matches(input.facing ? std::optional{input.facing->strategy} : std::nullopt,
                    keys.facing)
        || !matches(input.normal ? std::optional{input.normal->strategy} : std::nullopt,
                    keys.normal)
        || !matches(input.drive ? std::optional{input.drive->strategy} : std::nullopt, keys.drive))
        return failed(status);
    return {SteeringStatus::ready, BoundSteeringComposition(data_, input), work.used() - before};
}
BoundSteeringComposition::BoundSteeringComposition(
    std::shared_ptr<const steering_detail::RecipeStorage> data,
    const SteeringComposition& input) noexcept
    : data_(std::move(data)), values_(input), targetMotion_(copied(input.target.motion)),
      facingTargetMotion_(
          copied(input.facing && input.facing->target ? input.facing->target->motion : nullptr)),
      facing_(copied(input.facing ? input.facing->observed : nullptr)),
      attitude_(copied(input.facing ? input.facing->attitudeTarget : nullptr)),
      prediction_(copied(input.facing ? input.facing->prediction : nullptr)),
      angularVelocity_(copied(input.facing ? input.facing->angularVelocityTarget : nullptr)),
      orbitFrame_(copied(input.orbitFrame)) {
    // Store no borrowed key/observation, even internally. view reconstructs
    // every pointer after copies/moves instead of copying self-referential views.
    values_.target.motion = nullptr;
    values_.radial.reset();
    values_.tangential.reset();
    values_.linear.reset();
    values_.orbitFrame = nullptr;
    if (values_.facing) {
        auto& facing = *values_.facing;
        facing.strategy = {};
        facing.observed = nullptr;
        facing.prediction = nullptr;
        facing.attitudeTarget = nullptr;
        facing.angularVelocityTarget = nullptr;
        if (facing.target)
            facing.target->motion = nullptr;
    }
    if (values_.normal)
        values_.normal->strategy = {};
    if (values_.drive)
        values_.drive->strategy = {};
}
SteeringComposition BoundSteeringComposition::view() const& noexcept {
    if (!data_)
        return {};
    const auto keys = rgn::axes(*data_);
    auto result = values_;
    result.radial = keys.radial;
    result.tangential = keys.tangential;
    result.linear = keys.linear;
    result.target.motion = targetMotion_ ? &*targetMotion_ : nullptr;
    result.orbitFrame = orbitFrame_ ? &*orbitFrame_ : nullptr;
    if (result.facing) {
        auto& facing = *result.facing;
        facing.strategy = *keys.facing;
        facing.observed = facing_ ? &*facing_ : nullptr;
        facing.prediction = prediction_ ? &*prediction_ : nullptr;
        facing.attitudeTarget = attitude_ ? &*attitude_ : nullptr;
        facing.angularVelocityTarget = angularVelocity_ ? &*angularVelocity_ : nullptr;
        if (facing.target)
            facing.target->motion = facingTargetMotion_ ? &*facingTargetMotion_ : nullptr;
    }
    if (result.normal)
        result.normal->strategy = *keys.normal;
    if (result.drive)
        result.drive->strategy = *keys.drive;
    return result;
}
bool SteeringRecipeBuilder::charge(std::size_t count) noexcept {
    if (!work_.consume(count)) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::workLimit;
        return false;
    }
    used_ += count;
    return true;
}
void SteeringRecipeBuilder::allocationFailure() noexcept {
    if (status_ == SteeringStatus::ready)
        status_ = memory_ && memory_->exhausted() ? SteeringStatus::memoryLimit
                                                  : SteeringStatus::allocationFailure;
}
SteeringRecipeBuilder::SteeringRecipeBuilder(SteeringRecipeLimits limits,
                                             WorkBudget& work,
                                             std::pmr::memory_resource& upstream) noexcept
    : limits_(limits), work_(work) {
    if (!charge())
        return;
    try {
        memory_ = std::allocate_shared<QuotaResource>(
            std::pmr::polymorphic_allocator<QuotaResource>(&upstream),
            limits.maximumBytes,
            upstream);
        data_ = std::allocate_shared<steering_detail::RecipeStorage>(
            SharedResourceAllocator<steering_detail::RecipeStorage>(memory_), *memory_);
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        status_ = SteeringStatus::callbackFailure;
    }
}
bool SteeringRecipeBuilder::enter() noexcept {
    if (sealed_ || busy_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return false;
    }
    if (status_ != SteeringStatus::ready)
        return false;
    busy_ = true;
    return true;
}
SteeringRecipeBuilder& SteeringRecipeBuilder::key(Key member, std::string_view value) noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    if (value.empty() || !value.data()) {
        status_ = SteeringStatus::invalidInput;
        return *this;
    }
    auto& key = (*data_).*member;
    const auto remaining = keyBytes_ - key.size();
    if (value.size() > limits_.maximumKeyBytes - remaining) {
        status_ = SteeringStatus::termLimit;
        return *this;
    }
    if (!charge() || !charge(value.size()))
        return *this;
    try {
        // B characters across explicit setters: O(B) charged copies plus
        // amortized string allocation/capacity work. Six fixed axes, no mode
        // factories or per-preset owner. Growth peaks share the setup quota.
        key.assign(value);
        keyBytes_ = remaining + value.size();
    } catch (const std::bad_alloc&) {
        allocationFailure();
    } catch (...) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::callbackFailure;
    }
    return *this;
}
SteeringRecipeBuilder& SteeringRecipeBuilder::radial(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::radial, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::tangential(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::tangential, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::linear(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::linear, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::normal(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::normal, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::facing(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::facing, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::drive(std::string_view value) noexcept {
    return key(&steering_detail::RecipeStorage::drive, value);
}
SteeringRecipeBuilder& SteeringRecipeBuilder::normalVelocity() noexcept {
    if (!enter())
        return *this;
    Leave leave{busy_};
    if (charge())
        data_->normalVelocity = true;
    return *this;
}
SteeringRecipeStatistics SteeringRecipeBuilder::statistics() const noexcept {
    return {used_,
            keyBytes_,
            memory_ ? memory_->resident() : 0,
            memory_ ? memory_->peak() : 0,
            memory_ ? sizeof(QuotaResource) : 0};
}
SteeringRecipeBuild SteeringRecipeBuilder::build(const SteeringRegistry& registry) noexcept {
    if (sealed_ || busy_) {
        if (status_ == SteeringStatus::ready)
            status_ = SteeringStatus::invalidInput;
        return {status_, {}, statistics()};
    }
    busy_ = true;
    Leave leave{busy_};
    sealed_ = true;
    if (status_ == SteeringStatus::ready && charge()) {
        const auto keys = rgn::axes(*data_);
        const auto bases = unsigned(bool(keys.linear)) + bool(keys.radial) + bool(keys.drive);
        if (bases > 1
            || !(bases || keys.tangential || keys.facing || keys.normal || keys.normalVelocity))
            status_ = SteeringStatus::invalidInput;
        else if (keys.normal && keys.normalVelocity)
            status_ = SteeringStatus::incompatibleAxis;
    }
    if (status_ == SteeringStatus::ready) {
        const auto checked =
            [&](const std::pmr::string& key, SteeringAxis axis, bool correctsTranslation = false) {
                if (key.empty() || status_ != SteeringStatus::ready)
                    return;
                if (!charge())
                    return;
                status_ = registry.roleStatus(key, axis, correctsTranslation);
            };
        // One lookup per selected axis, O(K log R) time for up to six keys
        // of total length K in a registry of R strategies. O(1) scratch and
        // no allocation. Registry construction and physical checks are separate.
        checked(data_->radial, SteeringAxis::radial);
        checked(data_->tangential, SteeringAxis::tangential);
        checked(data_->linear, SteeringAxis::linear);
        checked(data_->normal, SteeringAxis::normal);
        checked(data_->facing, SteeringAxis::angular);
        checked(data_->drive,
                SteeringAxis::drive,
                !data_->tangential.empty() || !data_->normal.empty() || data_->normalVelocity);
    }
    if (status_ != SteeringStatus::ready) {
        data_.reset();
        return {status_, {}, statistics()};
    }
    data_->statistics = statistics();
    auto result = SteeringRecipeBuild{status_, SteeringRecipe(data_), data_->statistics};
    data_.reset();
    return result;
}
} // namespace rgn
