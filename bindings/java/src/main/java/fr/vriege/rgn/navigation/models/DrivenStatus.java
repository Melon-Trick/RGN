package fr.vriege.rgn.navigation.models;
/** Native physical step outcome. */
public enum DrivenStatus {
    /** Integrated movement accepted. */
    ADVANCED,
    /** Settled pose requires the host to hold it. */
    PARKED,
    /** Invalid configuration or observation. */
    INVALID_REQUEST,
    /** Unsupported continuous plan or selected controller prediction policy. */
    UNSUPPORTED_PLAN,
    /** Controller refused its next command. */
    COMMAND_REJECTED,
    /** Actual model displacement leaves retained terrain support. */
    SUPPORT_REJECTED
}
