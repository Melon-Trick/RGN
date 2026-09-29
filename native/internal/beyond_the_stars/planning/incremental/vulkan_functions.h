#pragma once

// Required compute entry points, shared by declaration and loader validation.
#define BTS_VULKAN_FUNCTIONS(X)                                                                    \
    X(CreateInstance)                                                                              \
    X(DestroyInstance)                                                                             \
    X(EnumeratePhysicalDevices)                                                                    \
    X(GetPhysicalDeviceFeatures)                                                                   \
    X(GetPhysicalDeviceProperties)                                                                 \
    X(GetPhysicalDeviceQueueFamilyProperties)                                                      \
    X(GetPhysicalDeviceMemoryProperties) X(CreateDevice) X(DestroyDevice) X(GetDeviceQueue)        \
        X(CreateBuffer) X(DestroyBuffer) X(GetBufferMemoryRequirements) X(AllocateMemory) X(       \
            FreeMemory) X(BindBufferMemory) X(MapMemory) X(UnmapMemory) X(FlushMappedMemoryRanges) \
            X(InvalidateMappedMemoryRanges) X(CreateDescriptorSetLayout)                           \
                X(DestroyDescriptorSetLayout) X(CreatePipelineLayout) X(DestroyPipelineLayout)     \
                    X(CreateShaderModule) X(DestroyShaderModule) X(CreateComputePipelines)         \
                        X(DestroyPipeline) X(CreateDescriptorPool) X(DestroyDescriptorPool) X(     \
                            AllocateDescriptorSets) X(UpdateDescriptorSets) X(CreateCommandPool)   \
                            X(DestroyCommandPool) X(AllocateCommandBuffers) X(ResetCommandBuffer)  \
                                X(BeginCommandBuffer) X(EndCommandBuffer) X(CmdBindPipeline)       \
                                    X(CmdBindDescriptorSets) X(CmdPushConstants) X(CmdDispatch)    \
                                        X(CmdPipelineBarrier) X(CreateFence) X(DestroyFence)       \
                                            X(ResetFences) X(QueueSubmit) X(WaitForFences)         \
                                                X(DeviceWaitIdle) X(CreateQueryPool)               \
                                                    X(DestroyQueryPool) X(CmdResetQueryPool)       \
                                                        X(CmdWriteTimestamp)                       \
                                                            X(GetQueryPoolResults)                 \
                                                                X(CmdFillBuffer)
