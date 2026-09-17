package fr.vriege.beyondthestar.navigation.events;
/** Bounded stream counters.
 * @param buffered currently retained events
 * @param published successfully published total
 * @param dropped events evicted by capacity pressure
 */
public record EventStreamStats(long buffered, long published, long dropped) {}
