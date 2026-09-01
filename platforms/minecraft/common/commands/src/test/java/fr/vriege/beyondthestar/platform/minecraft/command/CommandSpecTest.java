package fr.vriege.beyondthestar.platform.minecraft.command;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;

import java.util.List;
import org.junit.jupiter.api.Test;

final class CommandSpecTest {
    @Test
    void buildsAnImmutableTypedTree() {
        CommandSpec root = CommandSpec.literal("bts")
                .then(CommandSpec.literal("camera")
                        .then(CommandSpec.word("strategy").suggests(List.of("snap", "spring"))))
                .then(CommandSpec.decimal("distance", 0.0, 10.0))
                .build();

        assertEquals(CommandSpec.Kind.LITERAL, root.kind());
        assertEquals(
                List.of("snap", "spring"),
                root.children().getFirst().children().getFirst().suggestions());
        assertThrows(UnsupportedOperationException.class, () -> root.children().clear());
    }

    @Test
    void invocationProvidesTypedAccess() {
        CommandInvocation invocation = new CommandInvocation((name, type) -> switch (name) {
            case "mode" -> "spring";
            case "frequency" -> 4.5D;
            default -> throw new IllegalArgumentException(name);
        });

        assertEquals("spring", invocation.word("mode"));
        assertEquals(4.5D, invocation.decimal("frequency"));
        assertThrows(ClassCastException.class, () -> invocation.word("frequency"));
    }

    @Test
    void rejectsMalformedDeclarations() {
        assertThrows(IllegalArgumentException.class, () -> CommandSpec.literal("two words"));
        assertThrows(IllegalArgumentException.class, () -> CommandSpec.decimal("value", 2.0, 1.0));
        assertThrows(
                IllegalStateException.class, () -> CommandSpec.literal("status").suggests(List.of("x")));
    }
}
