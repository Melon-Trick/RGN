#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
#include <rgn/motion/control/navigation_reservation_cbs_search.h>
#include <rgn/navigation/configuration/navigation_defaults.h>
#include <rgn/planning/core/query_options.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>

namespace rgn {
enum class NavigationReservationAlgorithm : std::uint32_t {
    priority = 0,
    cbs = 1
};
/// Search configuration and owned/shared limits for physical CBS preparation.
/// Exact/factor one remain the defaults; family capabilities validate the factor.
/// Query-thread numerical support is checked when admitting a bounded search.
struct NavigationReservationCbsSettings {
    std::size_t maximumNodes{configuration::defaults::runtime::reservationCbs::maximumNodes};
    std::size_t maximumExpansions{
        configuration::defaults::runtime::reservationCbs::maximumExpansions};
    std::size_t maximumBytes{configuration::defaults::runtime::reservationCbs::maximumBytes};
    std::shared_ptr<RetainedMemoryBudget> memoryBudget;
    QueryControl execution;
    NavigationReservationCbsSearchAlgorithm searchAlgorithm{
        static_cast<NavigationReservationCbsSearchAlgorithm>(
            configuration::defaults::runtime::reservationCbs::searchAlgorithm)};
    double maximumObjectiveFactor{
        configuration::defaults::runtime::reservationCbs::maximumObjectiveFactor};
    NavigationReservationCbsSettings&
    search(NavigationReservationCbsSearchAlgorithm value) noexcept {
        searchAlgorithm = value;
        return *this;
    }
    NavigationReservationCbsSettings& factor(double value) noexcept {
        maximumObjectiveFactor = value;
        return *this;
    }
    NavigationReservationCbsSettings& control(QueryControl value) noexcept {
        execution = std::move(value);
        return *this;
    }
    [[nodiscard]] std::shared_ptr<RetainedMemoryBudget> sharedMemory() const noexcept {
        return execution.memoryBudget ? execution.memoryBudget : memoryBudget;
    }
    NavigationReservationCbsSettings& nodes(std::size_t value) noexcept {
        maximumNodes = value;
        return *this;
    }
    NavigationReservationCbsSettings& expansions(std::size_t value) noexcept {
        maximumExpansions = value;
        return *this;
    }
    NavigationReservationCbsSettings& bytes(std::size_t value) noexcept {
        maximumBytes = value;
        return *this;
    }
    NavigationReservationCbsSettings& memory(std::shared_ptr<RetainedMemoryBudget> value) noexcept {
        memoryBudget = std::move(value);
        return *this;
    }
    [[nodiscard]] bool valid() const noexcept {
        const auto* capabilities = reservationCbsSearchCapabilities(searchAlgorithm);
        return capabilities && capabilities->acceptsFactor(maximumObjectiveFactor)
               && maximumNodes > 0 && maximumExpansions > 0 && maximumBytes > 0
               && (!memoryBudget || !execution.memoryBudget
                   || memoryBudget == execution.memoryBudget);
    }
};
} // namespace rgn
