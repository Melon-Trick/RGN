package fr.vriege.beyondthestar.platform.minecraft.fabric.command;

import com.mojang.brigadier.arguments.DoubleArgumentType;
import com.mojang.brigadier.arguments.StringArgumentType;
import com.mojang.brigadier.builder.ArgumentBuilder;
import com.mojang.brigadier.builder.LiteralArgumentBuilder;
import fr.vriege.beyondthestar.platform.minecraft.command.CommandInvocation;
import fr.vriege.beyondthestar.platform.minecraft.command.CommandSpec;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandManager;
import net.fabricmc.fabric.api.client.command.v2.ClientCommandRegistrationCallback;
import net.fabricmc.fabric.api.client.command.v2.FabricClientCommandSource;
import net.minecraft.commands.SharedSuggestionProvider;

/** Translates host-neutral command specifications to Fabric Brigadier nodes. */
public final class FabricClientCommandAdapter {
    private FabricClientCommandAdapter() {}

    public static void register(CommandSpec root) {
        if (root.kind() != CommandSpec.Kind.LITERAL) {
            throw new IllegalArgumentException("a Fabric command root must be a literal");
        }
        ClientCommandRegistrationCallback.EVENT.register(
                (dispatcher, registryAccess) -> dispatcher.register(toLiteral(root)));
    }

    private static LiteralArgumentBuilder<FabricClientCommandSource> toLiteral(CommandSpec spec) {
        @SuppressWarnings("unchecked")
        LiteralArgumentBuilder<FabricClientCommandSource> literal =
                (LiteralArgumentBuilder<FabricClientCommandSource>) toBuilder(spec);
        return literal;
    }

    private static ArgumentBuilder<FabricClientCommandSource, ?> toBuilder(CommandSpec spec) {
        ArgumentBuilder<FabricClientCommandSource, ?> builder =
                switch (spec.kind()) {
                    case LITERAL -> ClientCommandManager.literal(spec.name());
                    case WORD ->
                        ClientCommandManager.argument(spec.name(), StringArgumentType.word())
                                .suggests((context, suggestions) ->
                                        SharedSuggestionProvider.suggest(spec.suggestions(), suggestions));
                    case DOUBLE -> decimalArgument(spec);
                };

        spec.handler()
                .ifPresent(handler -> builder.executes(context ->
                        handler.execute(new CommandInvocation((name, type) -> context.getArgument(name, type)))));
        spec.children().forEach(child -> builder.then(toBuilder(child)));
        return builder;
    }

    private static ArgumentBuilder<FabricClientCommandSource, ?> decimalArgument(CommandSpec spec) {
        if (spec.minimum().isPresent() && spec.maximum().isPresent()) {
            return ClientCommandManager.argument(
                    spec.name(),
                    DoubleArgumentType.doubleArg(
                            spec.minimum().getAsDouble(), spec.maximum().getAsDouble()));
        }
        return ClientCommandManager.argument(spec.name(), DoubleArgumentType.doubleArg());
    }
}
