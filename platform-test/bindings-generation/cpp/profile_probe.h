// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/navigation/profile.h>
#include <rgn/planning/search.h>
#include <memory>
#include <string_view>

namespace rgn_probe {
static_assert(sizeof(std::size_t) == sizeof(std::uint64_t), "This probe qualifies 64-bit hosts");
struct ProfileSetup {
    rgn::NavigationCaptureLimits capture;
    rgn::NavigationCompositionLimits composition;
    rgn::SourceRevision profile, effective;
    std::uint64_t work;
    std::size_t storageBytes, maximumPeerBytes;
    rgn::NavigationOverridePolicy requestPolicy;
};
struct ProfileAccess;
class ProfileResult {
public:
    ~ProfileResult();
    ProfileResult(const ProfileResult&);
    ProfileResult(ProfileResult&&) noexcept;
    rgn::ConfigurationStatus status() const noexcept;
    bool hasProfile() const noexcept;
    bool hasRepair() const noexcept;
    std::string_view strategy() const;
    std::string_view repairStrategy() const;
    rgn::NavigationProvenance provenance() const;
    rgn::NavigationProfileMemory memory() const noexcept;
    std::size_t storageOwners() const noexcept;
    std::size_t residentBytes() const noexcept;
    ProfileResult share(std::size_t maximumPeerBytes) const;
    rgn::SearchReport
    solve(std::uint64_t work, std::size_t scratchBytes, std::uint64_t maximumExpansions) const;

private:
    friend struct ProfileAccess;
    struct Impl;
    explicit ProfileResult(std::unique_ptr<Impl>);
    std::unique_ptr<Impl> data_;
};
class ProfileAssembly {
public:
    explicit ProfileAssembly(const ProfileSetup&);
    ~ProfileAssembly();
    ProfileAssembly(const ProfileAssembly&) = delete;
    ProfileAssembly& operator=(const ProfileAssembly&) = delete;
    rgn::NavigationProfileBuilder& builder() noexcept;
    std::uint64_t workUsed() const noexcept;
    std::size_t storageOwners() const noexcept;

private:
    friend struct ProfileAccess;
    struct Impl;
    std::unique_ptr<Impl> data_;
};
}
