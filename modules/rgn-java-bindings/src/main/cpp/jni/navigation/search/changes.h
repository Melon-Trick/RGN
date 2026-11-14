// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
#pragma once
#include <rgn/planning/search_graph.h>
#include <jni.h>

namespace rgn_java::jni::navigation {
// JNI projection controls, not a second search or language-neutral ABI.
struct ChangesLimits {
    std::size_t maximumInputStates, inputBytes, maximumBytes;
    std::uint64_t work;
    std::size_t maximumHandleBytes;
};
struct ChangesInfo {
    rgn::SourceRevision from, to;
    rgn::SearchChangeStatistics statistics;
};
struct ChangesControls {
    std::size_t peerBytes, createWireBytes, inspectWireBytes, stateBytes;
};
struct ChangesReport {
    rgn::SearchChangeStatus status;
    std::uint64_t work;
    std::size_t conversionPeakBytes, handleBytes;
    std::optional<rgn::SearchChangeStatistics> statistics;
    std::size_t wireBytes;
};
struct ChangesBuild {
    ChangesReport report;
    std::optional<rgn::SearchChangeSet> changes;
};
enum class ChangesPageStatus {
    ready,
    invalidRange,
    memoryLimit,
    workLimit
};
struct ChangesPage {
    ChangesPageStatus status;
    std::uint64_t work;
    // Borrowed through the synchronous generated copy only; never retained by Java.
    std::span<const rgn::SearchState> states;
};
// Borrowed JVM argument, not a persistent callback or a native collection.
struct ChangesInput {
    jlongArray value;
};
class ChangesPeer {
public:
    explicit ChangesPeer(rgn::SearchChangeSet snapshot) : value(std::move(snapshot)) {}
    const rgn::SearchChangeSet value;
    static ChangesControls controls() noexcept;
    static ChangesBuild create(rgn::SourceRevision from,
                               rgn::SourceRevision to,
                               ChangesInput input,
                               ChangesLimits limits);
    ChangesInfo inspect() const noexcept;
    ChangesBuild share(std::size_t maximumHandleBytes) const;
    ChangesPage states(std::size_t begin,
                       std::size_t count,
                       std::uint64_t work,
                       std::size_t maximumOutputBytes) const;
};
}
