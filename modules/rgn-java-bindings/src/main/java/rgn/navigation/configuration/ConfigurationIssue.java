// Copyright (c) 2026 RGN contributors. All rights reserved. See modules/LICENSE.
package rgn.navigation.configuration;

/** Closed native configuration outcomes; detailed movement issues remain separate. */
public enum ConfigurationIssue {
    NONE,
    INVALID,
    FORBIDDEN_OVERRIDE,
    KEY_LIMIT,
    ALLOCATION_FAILURE,
    MOVEMENT,
    RESOURCES_REQUIRED,
    COLLECTION_LIMIT,
    WORK_LIMIT,
    MEMORY_LIMIT,
    CALLBACK_FAILURE
}
