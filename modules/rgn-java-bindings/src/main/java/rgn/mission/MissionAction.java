// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.mission;

import java.util.Objects;
import java.util.Optional;
import rgn.mission.MissionValue.Kind;

/** Typed local orders and receipts for actions owned by a mission host. */
public final class MissionAction {
    private MissionAction() {}

    public record Id(long value) {}
    public record Resource(long value) {}
    /** The host allocates distinct owner lifetimes and run generations. */
    public record Scope(long owner, long generation) {}
    /** Invocation is the preorder index in the immutable plan. */
    public record Ticket(Scope scope, long attempt, long invocation) {
        public Ticket {
            Objects.requireNonNull(scope);
            if (invocation < 0)
                throw new IllegalArgumentException("Negative action invocation");
        }
    }

    public record Schema(Id action, Kind input, Kind output, boolean resumable) {
        public Schema {
            Objects.requireNonNull(action);
            Objects.requireNonNull(input);
            Objects.requireNonNull(output);
        }
    }
    public enum Command { START, STOP }
    public enum ReceiptKind { ACCEPTED, REJECTED, SUCCEEDED, FAILED, CANCELLED }
    public enum Phase { IDLE, RUNNING, STOPPING, SUCCEEDED, FAILED, CANCELLED }
    public enum Wait { NONE, RECEIPT, RESOURCE, CONCURRENCY }

    public record Order(Command command, Ticket ticket, Id action, MissionValue input) {}
    public record Receipt(Ticket ticket, ReceiptKind kind, Optional<MissionValue> value) {
        public Receipt {
            Objects.requireNonNull(ticket);
            Objects.requireNonNull(kind);
            Objects.requireNonNull(value);
        }
    }
    public record Poll(MissionStatus status, Phase phase, Wait reason, Optional<Order> order) {}
    public record Limits(long maximumConcurrent, long maximumBytes) {
        public Limits {
            if (maximumConcurrent < 0 || maximumBytes < 0)
                throw new IllegalArgumentException("Negative action limits");
        }
    }
    public record Statistics(long active, long succeeded, long residentBytes, long peakBytes) {}
    public record Binding(MissionActionPlan plan, Limits limits, MissionEvent.Id succeeded,
                          MissionEvent.Id failed, MissionEvent.Id cancelled) {
        public Binding {
            Objects.requireNonNull(plan);
            Objects.requireNonNull(limits);
            Objects.requireNonNull(succeeded);
            Objects.requireNonNull(failed);
            Objects.requireNonNull(cancelled);
        }
    }
    public record Output(long invocation, MissionFact.Id fact) {
        public Output {
            Objects.requireNonNull(fact);
            if (invocation < 0)
                throw new IllegalArgumentException("Negative action output invocation");
        }
    }
}
