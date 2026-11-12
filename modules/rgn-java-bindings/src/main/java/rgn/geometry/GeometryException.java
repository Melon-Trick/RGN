// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.geometry;

import rgn.support.Status;

/** A resource operation refused before it could return a value. */
public final class GeometryException extends IllegalStateException {
    private final Status status;
    public GeometryException(Status status) { this(status, null); }
    public GeometryException(Status status, Throwable cause) {
        super("RGN geometry: " + status, cause);
        this.status = status;
    }
    public Status status() { return status; }
}
