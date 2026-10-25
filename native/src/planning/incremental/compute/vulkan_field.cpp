#if defined(RGN_NATIVE_ENABLE_VULKAN) && RGN_NATIVE_ENABLE_VULKAN
    #include <rgn/planning/incremental/compute/batch_types.h>
    #include <rgn/planning/incremental/compute/vulkan_field.h>

    #include <cstdint>
    #include <exception>
    #include <memory>
    #include <optional>
    #include <ratio>
    #include <span>
    #include <string>
    #include <vector>

    #include "rgn/framework/memory/retained_memory_budget.h"
    #include "rgn/planning/incremental/navigation_compute_backend.h"
    #include <rgn/planning/incremental/compute_shader.h>
    #include <rgn/planning/incremental/vulkan_functions.h>
    #define VK_NO_PROTOTYPES
    #include <rgn/planning/incremental/vulkan_extensions.h>

    #include <vulkan/vulkan_core.h>

    #ifdef _WIN32
        #include <bit>
        #ifndef NOMINMAX
            #define NOMINMAX
        #endif
        #include <libloaderapi.h>
        #include <minwindef.h>
    #else
        #include <dlfcn.h>
    #endif
    #include <rgn/planning/core/navigation_pathing_types.h>
    #include <rgn/planning/core/query_interruption.h>
    #include <rgn/planning/core/query_options.h>

    #include <algorithm>
    #include <array>
    #include <cfenv>
    #include <chrono>
    #include <cstring>
    #include <limits>
    #include <stdexcept>
    #include <utility>
namespace rgn::compute_detail {
namespace {
using Clock = std::chrono::steady_clock;
template <class T>
T structure(VkStructureType type) {
    T result{};
    result.sType = type;
    return result;
}
double since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
void check(VkResult result, const char* where) {
    if (result == VK_ERROR_OUT_OF_HOST_MEMORY || result == VK_ERROR_OUT_OF_DEVICE_MEMORY)
        throw std::bad_alloc();
    if (result != VK_SUCCESS)
        throw NavigationComputeNotSupported(std::string(where) + ": " + std::to_string(result));
}
} // namespace
struct VulkanField::Impl {
    Impl() = default;
    Impl(const Impl&) = delete;
    Impl& operator=(const Impl&) = delete;
    Impl(Impl&&) = delete;
    Impl& operator=(Impl&&) = delete;
    std::shared_ptr<RetainedMemoryBudget> budget;
    std::optional<RetainedMemoryBudget::Reservation> reservation;
    #ifdef _WIN32
    HMODULE library{};
    #else
    void* library{};
    #endif
    PFN_vkGetInstanceProcAddr getProc{};
    #define DECLARE(name) PFN_vk##name name{};
    RGN_VULKAN_FUNCTIONS(DECLARE)
    #undef DECLARE
    VkInstance instance{};
    VkPhysicalDevice physical{};
    VkDevice device{};
    VkQueue queue{};
    VkPhysicalDeviceProperties properties{};
    VkPhysicalDeviceMemoryProperties memory{};
    std::uint32_t family{}, timestampBits{};
    VkDescriptorSetLayout descriptorLayout{};
    VkPipelineLayout pipelineLayout{};
    VkPipeline pipeline{};
    VkDescriptorPool descriptorPool{};
    VkDescriptorSet descriptor{};
    VkCommandPool commandPool{};
    VkCommandBuffer command{};
    VkFence fence{};
    VkQueryPool queries{};
    VkBuffer buffer{};
    VkDeviceMemory allocation{};
    void* mapped{};
    VkDeviceSize capacity{};
    bool coherent{};
    ~Impl() {
        if (device && DeviceWaitIdle)
            DeviceWaitIdle(device);
        releaseBuffer();
        if (queries)
            DestroyQueryPool(device, queries, nullptr);
        if (fence)
            DestroyFence(device, fence, nullptr);
        if (commandPool)
            DestroyCommandPool(device, commandPool, nullptr);
        if (descriptorPool)
            DestroyDescriptorPool(device, descriptorPool, nullptr);
        if (pipeline)
            DestroyPipeline(device, pipeline, nullptr);
        if (pipelineLayout)
            DestroyPipelineLayout(device, pipelineLayout, nullptr);
        if (descriptorLayout)
            DestroyDescriptorSetLayout(device, descriptorLayout, nullptr);
        if (device)
            DestroyDevice(device, nullptr);
        if (instance && DestroyInstance)
            DestroyInstance(instance, nullptr);
    #ifdef _WIN32
        if (library)
            FreeLibrary(library);
    #else
        if (library)
            dlclose(library);
    #endif
    }
    void releaseBuffer() {
        if (mapped)
            UnmapMemory(device, allocation);
        if (buffer)
            DestroyBuffer(device, buffer, nullptr);
        if (allocation)
            FreeMemory(device, allocation, nullptr);
        mapped = nullptr;
        buffer = {};
        allocation = {};
        capacity = 0;
        reservation.reset();
    }
    void open() {
    #ifdef _WIN32
        library = LoadLibraryExW(L"vulkan-1.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (library) {
            const auto address = GetProcAddress(library, "vkGetInstanceProcAddr");
            static_assert(sizeof(getProc) == sizeof(address));
            // Win32 returns a generic function pointer for this exact export.
            // Preserve its representation and the Khronos calling convention;
            // the existing library owner keeps its code alive through all calls.
            // NOLINTNEXTLINE(bugprone-bitwise-pointer-cast)
            getProc = std::bit_cast<PFN_vkGetInstanceProcAddr>(address);
        }
    #else
        #ifdef __APPLE__
        library = dlopen("libvulkan.1.dylib", RTLD_NOW | RTLD_LOCAL);
        #else
        library = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
        #endif
        if (library)
            getProc = reinterpret_cast<PFN_vkGetInstanceProcAddr>(
                dlsym(library, "vkGetInstanceProcAddr"));
    #endif
        if (!getProc)
            throw NavigationComputeNotSupported("Vulkan loader unavailable");
        CreateInstance =
            reinterpret_cast<PFN_vkCreateInstance>(getProc(nullptr, "vkCreateInstance"));
        if (!CreateInstance)
            throw std::runtime_error("vkCreateInstance unavailable");
        auto app = structure<VkApplicationInfo>(VK_STRUCTURE_TYPE_APPLICATION_INFO);
        app.pApplicationName = "RGN compute";
        app.apiVersion = VK_API_VERSION_1_0;
        auto info = structure<VkInstanceCreateInfo>(VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
        info.pApplicationInfo = &app;
        const auto instanceExtensionNames = instanceExtensions(getProc, info.flags);
        info.enabledExtensionCount = static_cast<std::uint32_t>(instanceExtensionNames.size());
        info.ppEnabledExtensionNames = instanceExtensionNames.data();
        check(CreateInstance(&info, nullptr, &instance), "create instance");
    #define LOAD(name)                                                                             \
        (name) = reinterpret_cast<PFN_vk##name>(getProc(instance, "vk" #name));                    \
        if (!(name))                                                                               \
            throw std::runtime_error("missing vk" #name);
        RGN_VULKAN_FUNCTIONS(LOAD)
    #undef LOAD
        std::uint32_t count{};
        check(EnumeratePhysicalDevices(instance, &count, nullptr), "device count");
        std::vector<VkPhysicalDevice> devices(count);
        check(EnumeratePhysicalDevices(instance, &count, devices.data()), "devices");
        for (auto candidate : devices) {
            VkPhysicalDeviceFeatures features{};
            GetPhysicalDeviceFeatures(candidate, &features);
            VkPhysicalDeviceProperties props{};
            GetPhysicalDeviceProperties(candidate, &props);
            if (!features.shaderInt64
                || (props.deviceType != VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU
                    && props.deviceType != VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU))
                continue;
            std::uint32_t queues{};
            GetPhysicalDeviceQueueFamilyProperties(candidate, &queues, nullptr);
            std::vector<VkQueueFamilyProperties> families(queues);
            GetPhysicalDeviceQueueFamilyProperties(candidate, &queues, families.data());
            for (std::uint32_t i = 0; i < queues; ++i)
                if (families[i].queueFlags & VK_QUEUE_COMPUTE_BIT) {
                    physical = candidate;
                    properties = props;
                    family = i;
                    timestampBits = families[i].timestampValidBits;
                    break;
                }
            if (physical)
                break;
        }
        if (!physical)
            throw NavigationComputeNotSupported(
                "no hardware Vulkan compute device with shaderInt64");
        float priority = 1;
        auto qi = structure<VkDeviceQueueCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO);
        qi.queueFamilyIndex = family;
        qi.queueCount = 1;
        qi.pQueuePriorities = &priority;
        VkPhysicalDeviceFeatures enabled{};
        enabled.shaderInt64 = VK_TRUE;
        auto di = structure<VkDeviceCreateInfo>(VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO);
        di.queueCreateInfoCount = 1;
        di.pQueueCreateInfos = &qi;
        di.pEnabledFeatures = &enabled;
        const auto deviceExtensionNames = deviceExtensions(getProc, instance, physical);
        di.enabledExtensionCount = static_cast<std::uint32_t>(deviceExtensionNames.size());
        di.ppEnabledExtensionNames = deviceExtensionNames.data();
        check(CreateDevice(physical, &di, nullptr, &device), "create device");
        GetDeviceQueue(device, family, 0, &queue);
        GetPhysicalDeviceMemoryProperties(physical, &memory);
        VkDescriptorSetLayoutBinding binding{};
        binding.binding = 0;
        binding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        binding.descriptorCount = 1;
        binding.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        auto dl = structure<VkDescriptorSetLayoutCreateInfo>(
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO);
        dl.bindingCount = 1;
        dl.pBindings = &binding;
        check(CreateDescriptorSetLayout(device, &dl, nullptr, &descriptorLayout),
              "descriptor layout");
        VkPushConstantRange push{VK_SHADER_STAGE_COMPUTE_BIT, 0, 16};
        auto pl =
            structure<VkPipelineLayoutCreateInfo>(VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO);
        pl.setLayoutCount = 1;
        pl.pSetLayouts = &descriptorLayout;
        pl.pushConstantRangeCount = 1;
        pl.pPushConstantRanges = &push;
        check(CreatePipelineLayout(device, &pl, nullptr, &pipelineLayout), "pipeline layout");
        auto sm = structure<VkShaderModuleCreateInfo>(VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO);
        sm.codeSize = sizeof(routeShader);
        sm.pCode = routeShader;
        VkShaderModule shader{};
        check(CreateShaderModule(device, &sm, nullptr, &shader), "shader");
        const VkComputePipelineCreateInfo cp{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
                                             nullptr,
                                             0,
                                             {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
                                              nullptr,
                                              0,
                                              VK_SHADER_STAGE_COMPUTE_BIT,
                                              shader,
                                              "main",
                                              nullptr},
                                             pipelineLayout,
                                             VK_NULL_HANDLE,
                                             -1};
        const auto status =
            CreateComputePipelines(device, VK_NULL_HANDLE, 1, &cp, nullptr, &pipeline);
        DestroyShaderModule(device, shader, nullptr);
        check(status, "compute pipeline");
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1};
        auto dp =
            structure<VkDescriptorPoolCreateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO);
        dp.maxSets = 1;
        dp.poolSizeCount = 1;
        dp.pPoolSizes = &size;
        check(CreateDescriptorPool(device, &dp, nullptr, &descriptorPool), "descriptor pool");
        auto da =
            structure<VkDescriptorSetAllocateInfo>(VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO);
        da.descriptorPool = descriptorPool;
        da.descriptorSetCount = 1;
        da.pSetLayouts = &descriptorLayout;
        check(AllocateDescriptorSets(device, &da, &descriptor), "descriptor set");
        auto cm = structure<VkCommandPoolCreateInfo>(VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
        cm.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
        cm.queueFamilyIndex = family;
        check(CreateCommandPool(device, &cm, nullptr, &commandPool), "command pool");
        auto ca =
            structure<VkCommandBufferAllocateInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
        ca.commandPool = commandPool;
        ca.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        ca.commandBufferCount = 1;
        check(AllocateCommandBuffers(device, &ca, &command), "command buffer");
        auto fi = structure<VkFenceCreateInfo>(VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
        check(CreateFence(device, &fi, nullptr, &fence), "fence");
        if (timestampBits) {
            auto qp = structure<VkQueryPoolCreateInfo>(VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO);
            qp.queryType = VK_QUERY_TYPE_TIMESTAMP;
            qp.queryCount = 2;
            check(CreateQueryPool(device, &qp, nullptr, &queries), "query pool");
        }
    }
    void allocate(std::size_t bytes) {
        if (bytes > properties.limits.maxStorageBufferRange)
            throw std::length_error("GPU storage buffer limit");
        if (bytes <= capacity)
            return;
        releaseBuffer();
        try {
            auto bi = structure<VkBufferCreateInfo>(VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
            bi.size = bytes;
            bi.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
            bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
            check(CreateBuffer(device, &bi, nullptr, &buffer), "buffer");
            VkMemoryRequirements mr{};
            GetBufferMemoryRequirements(device, buffer, &mr);
            std::uint32_t selected = memory.memoryTypeCount;
            for (std::uint32_t i = 0; i < memory.memoryTypeCount; ++i)
                if ((mr.memoryTypeBits & (1u << i))
                    && (memory.memoryTypes[i].propertyFlags
                        & VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT)) {
                    selected = i;
                    if (memory.memoryTypes[i].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                        break;
                }
            if (selected == memory.memoryTypeCount)
                throw NavigationComputeNotSupported("no host visible GPU memory");
            coherent =
                (memory.memoryTypes[selected].propertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                != 0;
            auto ma = structure<VkMemoryAllocateInfo>(VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);
            ma.allocationSize = mr.size;
            ma.memoryTypeIndex = selected;
            if (budget) {
                reservation = budget->tryReserve(static_cast<std::size_t>(mr.size));
                if (!reservation)
                    throw foundation_detail::MemoryBudgetExceeded();
            }
            check(AllocateMemory(device, &ma, nullptr, &allocation), "device allocation");
            check(BindBufferMemory(device, buffer, allocation, 0), "bind buffer");
            check(MapMemory(device, allocation, 0, VK_WHOLE_SIZE, 0, &mapped), "map buffer");
            capacity = bytes;
            VkDescriptorBufferInfo db{buffer, 0, bytes};
            auto write = structure<VkWriteDescriptorSet>(VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET);
            write.dstSet = descriptor;
            write.dstBinding = 0;
            write.descriptorCount = 1;
            write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            write.pBufferInfo = &db;
            UpdateDescriptorSets(device, 1, &write, 0, nullptr);
        } catch (...) {
            releaseBuffer();
            throw;
        }
    }
    void flush(bool invalidate) const {
        if (coherent)
            return;
        auto range = structure<VkMappedMemoryRange>(VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE);
        range.memory = allocation;
        range.offset = 0;
        range.size = VK_WHOLE_SIZE;
        check(invalidate ? InvalidateMappedMemoryRanges(device, 1, &range)
                         : FlushMappedMemoryRanges(device, 1, &range),
              invalidate ? "invalidate" : "flush");
    }
    double dispatch(std::uint32_t nodes,
                    std::uint32_t mode,
                    std::uint32_t& readAt,
                    std::uint32_t& writeAt,
                    std::uint32_t rounds = 1) {
        if ((std::uint64_t(nodes) + 63) / 64 > properties.limits.maxComputeWorkGroupCount[0])
            throw std::length_error("GPU dispatch limit");
        check(ResetCommandBuffer(command, 0), "reset command");
        auto begin =
            structure<VkCommandBufferBeginInfo>(VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(BeginCommandBuffer(command, &begin), "begin");
        if (queries) {
            CmdResetQueryPool(command, queries, 0, 2);
            CmdWriteTimestamp(command, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, queries, 0);
        }
        auto barrier = structure<VkMemoryBarrier>(VK_STRUCTURE_TYPE_MEMORY_BARRIER);
        barrier.srcAccessMask = VK_ACCESS_HOST_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
        CmdPipelineBarrier(command,
                           VK_PIPELINE_STAGE_HOST_BIT,
                           VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                           0,
                           1,
                           &barrier,
                           0,
                           nullptr,
                           0,
                           nullptr);
        CmdBindPipeline(command, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        CmdBindDescriptorSets(
            command, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayout, 0, 1, &descriptor, 0, nullptr);
        for (std::uint32_t round = 0; round < rounds; ++round) {
            if (mode == 1) {
                barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
                barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                CmdPipelineBarrier(command,
                                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                   0,
                                   1,
                                   &barrier,
                                   0,
                                   nullptr,
                                   0,
                                   nullptr);
                CmdFillBuffer(command, buffer, 12, 4, 0);
                barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
                barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
                CmdPipelineBarrier(command,
                                   VK_PIPELINE_STAGE_TRANSFER_BIT,
                                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                                   0,
                                   1,
                                   &barrier,
                                   0,
                                   nullptr,
                                   0,
                                   nullptr);
            }
            const std::array<std::uint32_t, 4> params{mode, readAt, writeAt, 0};
            CmdPushConstants(
                command, pipelineLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, 16, params.data());
            CmdDispatch(command, (nodes + 63) / 64, 1, 1);
            barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
            CmdPipelineBarrier(command,
                               VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                               VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                               0,
                               1,
                               &barrier,
                               0,
                               nullptr,
                               0,
                               nullptr);
            if (mode == 1)
                std::swap(readAt, writeAt);
        }
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        CmdPipelineBarrier(command,
                           VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                           VK_PIPELINE_STAGE_HOST_BIT,
                           0,
                           1,
                           &barrier,
                           0,
                           nullptr,
                           0,
                           nullptr);
        if (queries)
            CmdWriteTimestamp(command, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, queries, 1);
        check(EndCommandBuffer(command), "end");
        check(ResetFences(device, 1, &fence), "reset fence");
        auto submit = structure<VkSubmitInfo>(VK_STRUCTURE_TYPE_SUBMIT_INFO);
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &command;
        check(QueueSubmit(queue, 1, &submit, fence), "submit");
        check(WaitForFences(device, 1, &fence, VK_TRUE, 30000000000ull), "wait");
        flush(true);
        if (!queries)
            return 0;
        std::array<std::uint64_t, 2> stamps{};
        check(GetQueryPoolResults(device,
                                  queries,
                                  0,
                                  2,
                                  sizeof(stamps),
                                  stamps.data(),
                                  8,
                                  VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT),
              "timestamps");
        const auto mask =
            timestampBits == 64 ? ~std::uint64_t(0) : (std::uint64_t(1) << timestampBits) - 1;
        return static_cast<double>((stamps[1] - stamps[0]) & mask)
               * static_cast<double>(properties.limits.timestampPeriod) / 1e6;
    }
};
VulkanField::VulkanField(std::shared_ptr<RetainedMemoryBudget> budget)
    : impl_(std::make_unique<Impl>()) {
    if (std::fegetround() != FE_TONEAREST)
        throw NavigationComputeNotSupported(
            "GPU binary64 requires round-to-nearest host arithmetic");
    impl_->budget = std::move(budget);
    try {
        impl_->open();
    } catch (const std::bad_alloc&) {
        throw;
    } catch (const std::exception& error) {
        throw NavigationComputeNotSupported(error.what());
    }
}
VulkanField::~VulkanField() = default;
NavigationComputeCapabilities VulkanField::capabilities() const {
    return {NavigationComputeSupport::supported,
            true,
            true,
            impl_->timestampBits != 0,
            impl_->properties.limits.maxStorageBufferRange,
            impl_->properties.deviceName,
            {}};
}
BatchResult VulkanField::solve(std::span<const Edge> edges,
                               std::size_t goal,
                               std::span<Score> scores,
                               std::span<std::size_t> selected,
                               std::size_t maximumExpansions,
                               const QueryControl* execution) {
    auto& metrics = metrics_;
    metrics = {};
    if (std::fegetround() != FE_TONEAREST)
        throw NavigationComputeNotSupported(
            "GPU binary64 requires round-to-nearest host arithmetic");
    const auto count = scores.size();
    if (!count || count > std::numeric_limits<std::uint32_t>::max() || goal >= count
        || selected.size() != count)
        throw std::invalid_argument("invalid GPU graph");
    if (maximumExpansions < count)
        return {};
    const auto words = 9ull + std::uint64_t(edges.size()) * 4 + std::uint64_t(count) * 9;
    if (words > std::numeric_limits<std::uint32_t>::max() / 4)
        throw std::length_error("GPU graph address limit");
    const auto nodes = static_cast<std::uint32_t>(count),
               edgeCount = static_cast<std::uint32_t>(edges.size());
    const auto first = 9 + edgeCount * 4 + nodes, second = first + nodes * 4;
    const auto total = Clock::now();
    impl_->allocate(static_cast<std::size_t>(words * 4));
    const auto upload = Clock::now();
    auto* data = static_cast<std::uint32_t*>(impl_->mapped);
    data[0] = nodes;
    data[1] = edgeCount;
    data[2] = static_cast<std::uint32_t>(goal);
    data[3] = 0;
    for (std::uint32_t i = 0; i < edgeCount; ++i) {
        data[8 + i * 4] = static_cast<std::uint32_t>(edges[i].from);
        data[9 + i * 4] = static_cast<std::uint32_t>(edges[i].to);
        const double cost = edges[i].cost == 0.0 ? 0.0 : edges[i].cost;
        std::memcpy(data + 10 + static_cast<std::size_t>(i) * 4, &cost, 8);
    }
    for (std::uint32_t i = 0; i < nodes; ++i) {
        const auto at = first + i * 4;
        std::memcpy(data + at, &scores[i].cost, 8);
        data[at + 2] =
            scores[i].hops == absent ? UINT32_MAX : static_cast<std::uint32_t>(scores[i].hops);
        data[at + 3] = selected[i] == absent ? UINT32_MAX : static_cast<std::uint32_t>(selected[i]);
    }
    impl_->flush(false);
    metrics.uploadMs = since(upload);
    metrics.bytes = static_cast<std::size_t>(impl_->capacity);
    std::uint32_t read = second, write = first;
    metrics.constructionMs = impl_->dispatch(nodes, 0, read, write);
    read = first;
    write = second;
    const auto limit = std::min(maximumExpansions / count, count + 1);
    BatchResult result;
    // C existing bounded dispatches/F signals: borrowing controls adds O(C*(1+F))
    // host checks and O(1) state, without increasing GPU work, transfers or scratch.
    // Each completed dispatch is a resumable score state. Its fence wait and the
    // O(V+E) upload/O(V) download remain uninterruptible; this is no latency bound.
    while (metrics.iterations < limit) {
        if (execution) {
            result.interruption = query_detail::interruptionStatus(*execution);
            if (result.interruption != PathStatus::success)
                break;
        }
        const auto rounds =
            static_cast<std::uint32_t>(std::min<std::size_t>(64, limit - metrics.iterations));
        metrics.searchMs += impl_->dispatch(nodes, 1, read, write, rounds);
        metrics.iterations += rounds;
        if (data[3] == 0) {
            result.converged = true;
            break;
        }
    }
    const auto download = Clock::now();
    for (std::uint32_t i = 0; i < nodes; ++i) {
        const auto at = read + i * 4;
        std::memcpy(&scores[i].cost, data + at, 8);
        scores[i].hops = data[at + 2] == UINT32_MAX ? absent : data[at + 2];
        selected[i] = data[at + 3] == UINT32_MAX ? absent : data[at + 3];
    }
    metrics.downloadMs = since(download);
    metrics.totalMs = since(total);
    result.expanded = metrics.iterations * count;
    return result;
}
} // namespace rgn::compute_detail
#endif
