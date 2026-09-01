package fr.vriege.beyondthestar.platform.minecraft.command;

import java.util.ArrayList;
import java.util.Collection;
import java.util.List;
import java.util.Objects;
import java.util.Optional;
import java.util.OptionalDouble;

/** Immutable command tree consumed by host adapters such as Fabric Brigadier. */
public final class CommandSpec {
    private final String name;
    private final Kind kind;
    private final OptionalDouble minimum;
    private final OptionalDouble maximum;
    private final List<String> suggestions;
    private final Optional<CommandHandler> handler;
    private final List<CommandSpec> children;

    private CommandSpec(Builder builder) {
        name = builder.name;
        kind = builder.kind;
        minimum = builder.minimum;
        maximum = builder.maximum;
        suggestions = List.copyOf(builder.suggestions);
        handler = Optional.ofNullable(builder.handler);
        children = builder.children.stream().map(Builder::build).toList();
    }

    /** Starts a literal command node. */
    public static Builder literal(String name) {
        return new Builder(name, Kind.LITERAL, OptionalDouble.empty(), OptionalDouble.empty());
    }

    /** Starts a single-word string argument node. */
    public static Builder word(String name) {
        return new Builder(name, Kind.WORD, OptionalDouble.empty(), OptionalDouble.empty());
    }

    /** Starts an unbounded floating-point argument node. */
    public static Builder decimal(String name) {
        return new Builder(name, Kind.DOUBLE, OptionalDouble.empty(), OptionalDouble.empty());
    }

    /** Starts a bounded floating-point argument node. */
    public static Builder decimal(String name, double minimum, double maximum) {
        if (!Double.isFinite(minimum) || !Double.isFinite(maximum) || minimum > maximum) {
            throw new IllegalArgumentException("invalid command argument bounds");
        }
        return new Builder(name, Kind.DOUBLE, OptionalDouble.of(minimum), OptionalDouble.of(maximum));
    }

    public String name() {
        return name;
    }

    public Kind kind() {
        return kind;
    }

    public OptionalDouble minimum() {
        return minimum;
    }

    public OptionalDouble maximum() {
        return maximum;
    }

    public List<String> suggestions() {
        return suggestions;
    }

    public Optional<CommandHandler> handler() {
        return handler;
    }

    public List<CommandSpec> children() {
        return children;
    }

    /** Supported host-neutral node forms. */
    public enum Kind {
        LITERAL,
        WORD,
        DOUBLE
    }

    /** Fluent builder used only while declaring a command catalog. */
    public static final class Builder {
        private final String name;
        private final Kind kind;
        private final OptionalDouble minimum;
        private final OptionalDouble maximum;
        private final List<String> suggestions = new ArrayList<>();
        private final List<Builder> children = new ArrayList<>();
        private CommandHandler handler;

        private Builder(String name, Kind kind, OptionalDouble minimum, OptionalDouble maximum) {
            this.name = requireName(name);
            this.kind = kind;
            this.minimum = minimum;
            this.maximum = maximum;
        }

        /** Adds a child literal or argument node. */
        public Builder then(Builder child) {
            children.add(Objects.requireNonNull(child, "child"));
            return this;
        }

        /** Assigns the action executed when parsing ends on this node. */
        public Builder executes(CommandHandler handler) {
            this.handler = Objects.requireNonNull(handler, "handler");
            return this;
        }

        /** Adds completion candidates to a word argument. */
        public Builder suggests(Collection<String> values) {
            if (kind != Kind.WORD) {
                throw new IllegalStateException("suggestions are only valid for word arguments");
            }
            values.stream().map(Builder::requireSuggestion).forEach(suggestions::add);
            return this;
        }

        /** Freezes this node and its complete subtree. */
        public CommandSpec build() {
            return new CommandSpec(this);
        }

        private static String requireName(String value) {
            String name = Objects.requireNonNull(value, "name").trim();
            if (name.isEmpty() || name.chars().anyMatch(Character::isWhitespace)) {
                throw new IllegalArgumentException("command node names must be nonblank words");
            }
            return name;
        }

        private static String requireSuggestion(String value) {
            String suggestion = Objects.requireNonNull(value, "suggestion").trim();
            if (suggestion.isEmpty()) {
                throw new IllegalArgumentException("command suggestions cannot be blank");
            }
            return suggestion;
        }
    }
}
