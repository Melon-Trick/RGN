#pragma once

#include <rgn/framework/memory/retained_memory_budget.h>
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
struct NavigationReservationCbsSettings {
    std::size_t maximumNodes{configuration::defaults::runtime::reservationCbs::maximumNodes};
    std::size_t maximumExpansions{
        configuration::defaults::runtime::reservationCbs::maximumExpansions};
    std::size_t maximumBytes{configuration::defaults::runtime::reservationCbs::maximumBytes};
    std::shared_ptr<RetainedMemoryBudget> memoryBudget;
    QueryControl execution;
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
        return maximumNodes > 0 && maximumExpansions > 0 && maximumBytes > 0
               && (!memoryBudget || !execution.memoryBudget
                   || memoryBudget == execution.memoryBudget);
    }
};
} // namespace rgn
