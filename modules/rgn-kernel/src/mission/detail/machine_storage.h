// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/mission/state_machine.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <vector>

namespace rgn::mission_detail {
struct StateEntry {
    MissionStateId id;
    bool terminal;
};

struct EventEntry {
    MissionEventId id;
    MissionValueKind kind;
};

struct FactEntry {
    MissionFactId id;
    MissionValueKind kind;
    std::optional<MissionValue> initial;
};

struct FactWriteEntry {
    MissionFactWrite write;
    std::size_t slot{};
};

struct TransitionEntry {
    MissionTransition transition;
    std::size_t ordinal, firstWrite, lastWrite;
    std::size_t destination{};
    std::optional<std::size_t> matchFact;

    [[nodiscard]] auto key() const noexcept {
        return std::pair{transition.from, transition.event};
    }
};

struct MachineStorage {
    explicit MachineStorage(std::pmr::memory_resource& memory)
        : states(&memory), events(&memory), facts(&memory), transitions(&memory), writes(&memory) {}
    std::uint64_t revision{};
    std::size_t initial{};
    std::pmr::vector<StateEntry> states;
    std::pmr::vector<EventEntry> events;
    std::pmr::vector<FactEntry> facts;
    std::pmr::vector<TransitionEntry> transitions;
    std::pmr::vector<FactWriteEntry> writes;
};

constexpr bool validKind(MissionValueKind kind) noexcept {
    return kind >= MissionValueKind::unit && kind <= MissionValueKind::real;
}

inline bool accepts(MissionValueKind kind, const MissionValue& value) noexcept {
    return value.index() == static_cast<std::size_t>(kind)
           && (kind != MissionValueKind::real || std::isfinite(std::get<double>(value)));
}

template <class Entry, class Id>
std::optional<std::size_t>
findSlot(const std::pmr::vector<Entry>& entries, Id id, WorkBudget& work) noexcept {
    // N declarations: O(log N) comparisons, O(1) scratch. Reserve the upper
    // bound before looking up the ID, independent of hit or insertion point.
    if (!work.consume(std::bit_width(entries.size()) + 1))
        return {};
    const auto entry = std::ranges::lower_bound(entries, id, {}, &Entry::id);
    if (entry == entries.end() || entry->id != id)
        return {};
    return static_cast<std::size_t>(entry - entries.begin());
}
}
