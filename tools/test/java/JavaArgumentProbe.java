// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
import java.nio.charset.StandardCharsets;
import java.util.Base64;

/** Launcher argfile oracle: emit the actual application arguments without parsing them again. */
public final class JavaArgumentProbe {
    public static void main(String[] arguments) {
        for (var argument : arguments)
            System.out.println(
                Base64.getEncoder().encodeToString(argument.getBytes(StandardCharsets.UTF_8)));
    }
}
