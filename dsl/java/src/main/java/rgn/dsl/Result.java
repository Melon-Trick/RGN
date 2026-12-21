// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.dsl;

import java.util.Objects;
import java.util.Optional;
import rgn.mission.MissionStatus;

/** Native refusal and original callback cause stay available without throwing. */
public final class Result<T> {
    private final MissionStatus status;
    private final T value;
    private final Optional<Throwable> cause;

    private Result(MissionStatus status, T value, Optional<Throwable> cause) {
        this.status = status;
        this.value = value;
        this.cause = cause;
    }

    static <T> Result<T> ready(T value) {
        return new Result<>(MissionStatus.READY, Objects.requireNonNull(value), Optional.empty());
    }

    static <T> Result<T> failure(MissionStatus status, Optional<Throwable> cause) {
        return new Result<>(status, null, cause);
    }

    public MissionStatus status() { return status; }
    public Optional<Throwable> cause() { return cause; }
    public Optional<T> value() { return Optional.ofNullable(value); }

    public T orThrow() {
        if (value == null)
            throw new IllegalStateException(status.name(), cause.orElse(null));
        return value;
    }
}
