package fr.vriege.rgn.navigation.models;

/** Producer of one native proposal; not an actuator command or an execution grant. */
public enum DrivenStepOrigin {
    /** Model-integrated body. */
    MODEL,
    /** Host parking promise, which still requires an appropriate host backend. */
    HOST_PARKING,
    /** Explicit hold admitted by the reservation owner. */
    RESERVED_HOLD,
    /** Pure prediction of a host action, before its observed acknowledgement. */
    ACTION_PREDICTION,
    /** Consumption of an observed host action; never permission to replay its prediction. */
    OBSERVED_ACTION_ACKNOWLEDGEMENT
}
