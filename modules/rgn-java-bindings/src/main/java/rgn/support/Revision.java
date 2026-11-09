// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.support;

/** Identity/version token. Equality expresses provenance, not validation. */
public record Revision(long identity, long revision) {}
