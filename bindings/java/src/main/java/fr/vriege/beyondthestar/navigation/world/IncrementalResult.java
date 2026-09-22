package fr.vriege.beyondthestar.navigation.world;

import java.util.Optional;

/** @param info operation report @param route empty on refusal; coarse route on success */
public record IncrementalResult(IncrementalInfo info, Optional<CoarseRoute> route) {}
