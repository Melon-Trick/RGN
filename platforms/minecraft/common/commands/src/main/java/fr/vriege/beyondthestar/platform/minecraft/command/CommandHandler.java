package fr.vriege.beyondthestar.platform.minecraft.command;

/** Executes one platform-independent command after its adapter has parsed arguments. */
@FunctionalInterface
public interface CommandHandler {
    /** Executes the command and returns the host command result code. */
    int execute(CommandInvocation invocation);
}
