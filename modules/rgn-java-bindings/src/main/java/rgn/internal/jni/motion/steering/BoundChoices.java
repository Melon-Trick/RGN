// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.internal.jni.motion.steering;

import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.function.Supplier;
import rgn.motion.steering.SteeringChoice;
import rgn.motion.steering.SteeringGuard;
import rgn.motion.steering.SteeringProgram;
import rgn.support.Status;

/** Language value adaptation over the actual captured owner. Never creates a native choice from metadata. */
public final class BoundChoices {
    private BoundChoices() {}
    public record Read(Status status, Optional<SteeringChoice> choice, long work) {}
    public static Read capture(Supplier<NativeChoice.Build> source,
                               NativeChoice.InspectionLimits limits) {
        Objects.requireNonNull(source);
        Objects.requireNonNull(limits);
        return BoundRecipe.call(() -> {
            var built = Objects.requireNonNull(source.get());
            if (built.choice().isEmpty())
                return new Read(built.report().status(), Optional.empty(),
                                built.report().statistics().work());
            return adopt(built.choice().orElseThrow(), limits);
        });
    }
    /** Consumes this newly captured peer, including on refused inspection/conversion. */
    public static Read adopt(NativeChoice peer, NativeChoice.InspectionLimits limits) {
        Objects.requireNonNull(peer);
        Objects.requireNonNull(limits);
        return BoundRecipe.call(() -> {
            peer.checkOpen();
            boolean published = false;
            try {
                var read = peer.inspect(limits);
                if (read.status() != Status.READY)
                    return new Read(read.status(), Optional.empty(), read.work());
                var value = read.snapshot().orElseThrow();
                long conversionWork = (long)value.nodes().size() + 2L * value.choices().size();
                if (read.work() > limits.work() || conversionWork > limits.work() - read.work())
                    return new Read(Status.WORK_LIMIT, Optional.empty(), read.work());
                SteeringChoice choice;
                if (value.kind() == NativeChoice.Kind.RECIPE) {
                    require(value.choices().size() == 1 && value.nodes().isEmpty() &&
                            value.conditions() == 0);
                    choice = BoundRecipe.adopt(peer, value.choices().getFirst());
                } else {
                    choice = BoundProgram.adopt(peer, snapshot(value));
                }
                var result =
                    new Read(Status.READY, Optional.of(choice), read.work() + conversionWork);
                published = true;
                return result;
            } finally {
                if (!published)
                    peer.close();
            }
        });
    }
    private static void require(boolean value) {
        if (!value)
            throw new LinkageError("Invalid native steering snapshot");
    }
    private static int end(List<NativeChoice.Node> nodes, int index) {
        long end = nodes.get(index).end();
        require(end > index && end <= nodes.size());
        return (int)end;
    }
    private static SteeringProgram.Snapshot snapshot(NativeChoice.Snapshot value) {
        var nodes = value.nodes();
        require(value.conditions() == (long)value.choices().size() - 1);
        // N preorder nodes / C choices: O(N+C) time, O(N) temporary references
        // and O(N+C) owned Java values, no recursion or native owner rebuild.
        // Reserve one conversion credit per node and two per choice above.
        // Native copying, key work, JVM/allocator memory and later selection are separate.
        var guards = new SteeringGuard[nodes.size()];
        for (int i = nodes.size() - 1; i >= 0; --i) {
            var node = nodes.get(i);
            int finish = end(nodes, i);
            require(node.parent() >= 0 && node.parent() <= i);
            if (node.kind() == SteeringGuard.Kind.PREDICATE) {
                require(finish == i + 1 && node.predicate().isPresent());
                guards[i] = SteeringGuard.test(node.predicate().orElseThrow());
            } else {
                int left = i + 1;
                require(left < finish && nodes.get(left).parent() == i &&
                        node.predicate().isEmpty());
                if (node.kind() == SteeringGuard.Kind.NOT) {
                    require(end(nodes, left) == finish);
                    guards[i] = SteeringGuard.not(guards[left]);
                } else {
                    int right = end(nodes, left);
                    require(right < finish && nodes.get(right).parent() == i &&
                            end(nodes, right) == finish);
                    guards[i] = switch (node.kind()) {
                        case ALL -> SteeringGuard.all(guards[left], guards[right]);
                        case ANY -> SteeringGuard.any(guards[left], guards[right]);
                        default -> throw new LinkageError("Invalid native steering operator");
                    };
                }
            }
            require(guards[i].nodes() == finish - i && guards[i].depth() <= value.maximumDepth());
        }
        var branches = new ArrayList<SteeringProgram.Branch>();
        for (int root = 0; root < nodes.size(); root = end(nodes, root)) {
            require(nodes.get(root).parent() == root && branches.size() < value.conditions());
            branches.add(
                new SteeringProgram.Branch(guards[root], value.choices().get(branches.size())));
        }
        require(branches.size() == value.conditions());
        return new SteeringProgram.Snapshot(branches, value.choices().getLast(), nodes.size());
    }
}
