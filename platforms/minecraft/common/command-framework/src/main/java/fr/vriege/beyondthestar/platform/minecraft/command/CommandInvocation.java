package fr.vriege.beyondthestar.platform.minecraft.command;

import java.util.Objects;

/** Typed view over arguments parsed by a platform command adapter. */
public final class CommandInvocation {
    private final ArgumentLookup arguments;

    /** Creates an invocation backed by a platform-specific argument lookup. */
    public CommandInvocation(ArgumentLookup arguments) {
        this.arguments = Objects.requireNonNull(arguments, "arguments");
    }

    /** Returns one parsed argument with a checked runtime type. */
    public <T> T argument(String name, Class<T> type) {
        Objects.requireNonNull(name, "name");
        Objects.requireNonNull(type, "type");
        return type.cast(arguments.find(name, type));
    }

    /** Returns one parsed word argument. */
    public String word(String name) {
        return argument(name, String.class);
    }

    /** Returns one parsed double argument. */
    public double decimal(String name) {
        return argument(name, Double.class);
    }

    /** Resolves an argument from an adapter-specific command context. */
    @FunctionalInterface
    public interface ArgumentLookup {
        /** Finds the argument named {@code name} and represented by {@code type}. */
        Object find(String name, Class<?> type);
    }
}
