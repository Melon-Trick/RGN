// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#include "profile_probe.h"
#include "profile_binding.h"
#include "profile_fixture.h"
#include "jni/support/objects.h"
#include "jni/support/text.h"
#include <rgn/support/quota_resource.h>
#include <optional>
#include <stdexcept>

namespace rgn_probe {
namespace {
struct Storage {
    explicit Storage(std::size_t bytes) : memory(bytes, *std::pmr::new_delete_resource()) {}
    rgn::QuotaResource memory;
};
}
struct ProfileAssembly::Impl {
    explicit Impl(const ProfileSetup& setup)
        : storage(std::make_shared<Storage>(setup.storageBytes)), work(setup.work),
          maximumKeyBytes(setup.composition.maximumKeyBytes),
          maximumPeerBytes(setup.maximumPeerBytes) {
        auto input = profileFixtureInput(setup.capture, setup.requestPolicy, work, storage->memory);
        builder = std::make_unique<rgn::NavigationProfileBuilder>(std::move(input),
                                                                  setup.profile,
                                                                  setup.effective,
                                                                  setup.composition,
                                                                  work,
                                                                  storage->memory);
    }
    std::shared_ptr<Storage> storage;
    rgn::WorkBudget work;
    std::size_t maximumKeyBytes, maximumPeerBytes;
    std::unique_ptr<rgn::NavigationProfileBuilder> builder;
    std::optional<rgn::NavigationProfileBuilder::Routing> routing;
};
struct ProfileResult::Impl {
    Impl(std::shared_ptr<Storage> owner, rgn::NavigationProfileBuild built)
        : storage(std::move(owner)), value(std::move(built)) {}
    // Destruction of value precedes destruction of its PMR owner; no grant retained.
    std::shared_ptr<Storage> storage;
    rgn::NavigationProfileBuild value;
};
ProfileAssembly::ProfileAssembly(const ProfileSetup& setup)
    : data_(std::make_unique<Impl>(setup)) {}
ProfileAssembly::~ProfileAssembly() = default;
rgn::NavigationProfileBuilder& ProfileAssembly::builder() noexcept {
    return *data_->builder;
}
std::uint64_t ProfileAssembly::workUsed() const noexcept {
    return data_->work.used();
}
std::size_t ProfileAssembly::storageOwners() const noexcept {
    return data_->storage.use_count();
}
ProfileResult::ProfileResult(std::unique_ptr<Impl> data) : data_(std::move(data)) {}
ProfileResult::ProfileResult(const ProfileResult& source)
    : data_(std::make_unique<Impl>(*source.data_)) {
    // O(1) native snapshot/control copy, no configuration table or strategy copy.
    // Standard controller/VM allocation costs are excluded from PMR payloads.
    if (data_->value.profile
        && &data_->value.profile->configuration.values()
               != &source.data_->value.profile->configuration.values())
        throw std::logic_error("Native profile copy did not share its configuration");
}
ProfileResult::ProfileResult(ProfileResult&&) noexcept = default;
ProfileResult::~ProfileResult() = default;
rgn::ConfigurationStatus ProfileResult::status() const noexcept {
    return data_->value.status;
}
bool ProfileResult::hasProfile() const noexcept {
    return data_->value.profile.has_value();
}
bool ProfileResult::hasRepair() const noexcept {
    return hasProfile() && data_->value.profile->repair.has_value();
}
std::string_view ProfileResult::strategy() const {
    if (!hasProfile())
        throw std::logic_error("No native profile");
    return data_->value.profile->configuration.values().strategy;
}
std::string_view ProfileResult::repairStrategy() const {
    if (!hasRepair())
        throw std::logic_error("No native repair profile");
    return data_->value.profile->repair->values().strategy;
}
rgn::NavigationProvenance ProfileResult::provenance() const {
    if (!hasProfile())
        throw std::logic_error("No native profile");
    return data_->value.profile->configuration.provenance();
}
rgn::NavigationProfileMemory ProfileResult::memory() const noexcept {
    return data_->value.memory;
}
std::size_t ProfileResult::storageOwners() const noexcept {
    return data_->storage.use_count();
}
std::size_t ProfileResult::residentBytes() const noexcept {
    return data_->storage->memory.resident();
}
ProfileResult ProfileResult::share(std::size_t maximumPeerBytes) const {
    if (maximumPeerBytes < sizeof(ProfileResult) + sizeof(Impl))
        throw std::bad_alloc();
    return ProfileResult(*this);
}
rgn::SearchReport ProfileResult::solve(std::uint64_t work,
                                       std::size_t scratchBytes,
                                       std::uint64_t maximumExpansions) const {
    if (!hasProfile())
        throw std::logic_error("No native profile");
    return profileFixtureSearch(*data_->value.profile, work, scratchBytes, maximumExpansions);
}
using namespace rgn_java::jni;
namespace {
ProfileAssembly& assembly(jlong handle) {
    return *reinterpret_cast<ProfileAssembly*>(static_cast<std::uintptr_t>(handle));
}
}
rgn::NavigationProfileBuilder* ProfileAccess::builder(jlong handle) noexcept {
    return &assembly(handle).builder();
}
rgn::NavigationProfileBuilder::Routing* ProfileAccess::routing(jlong handle) {
    auto& value = assembly(handle).data_->routing;
    if (!value)
        throw std::logic_error("Routing view has not been created");
    return &*value;
}
void ProfileAccess::routing(jlong handle, rgn::NavigationProfileBuilder::Routing value) {
    if (&value.end() != builder(handle))
        throw std::logic_error("Routing belongs to another parent");
    assembly(handle).data_->routing.emplace(value);
}
void ProfileAccess::checkBuilder(jlong handle, rgn::NavigationProfileBuilder* value) {
    if (builder(handle) != value)
        throw std::logic_error("Returned another builder");
}
rgn::WorkBudget* ProfileAccess::work(jlong handle) noexcept {
    return &assembly(handle).data_->work;
}
std::pmr::memory_resource* ProfileAccess::memory(jlong handle) noexcept {
    return &assembly(handle).data_->storage->memory;
}
std::pmr::vector<char> ProfileAccess::text(JNIEnv& env, jlong handle, jstring value) {
    auto& owner = *assembly(handle).data_;
    return readText(env, value, owner.maximumKeyBytes, &owner.work, owner.storage->memory);
}
jobject ProfileAccess::publish(JNIEnv& env, jlong handle, rgn::NavigationProfileBuild value) {
    auto& owner = *assembly(handle).data_;
    if (owner.maximumPeerBytes < sizeof(ProfileResult) + sizeof(ProfileResult::Impl))
        throw std::bad_alloc();
    return publish(
        env, ProfileResult(std::make_unique<ProfileResult::Impl>(owner.storage, std::move(value))));
}
jobject ProfileAccess::publish(JNIEnv& env, ProfileResult value) {
    return publishPeer(env, std::make_unique<ProfileResult>(std::move(value)), [&](jlong handle) {
        return construct(env, "rgn/generated/probe/ProfileResult", "(JZ)V", handle, jboolean{true});
    });
}
}
