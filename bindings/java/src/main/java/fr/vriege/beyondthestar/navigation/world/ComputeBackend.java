package fr.vriege.beyondthestar.navigation.world;
/** Execution backend for native cost-to-go fields. Unsupported pairs are refused. */
public enum ComputeBackend {
    /** Native CPU implementation. */
    CPU,
    /** Hardware Vulkan compute; currently requires complete batch Bellman-Ford fields. */
    VULKAN
}
