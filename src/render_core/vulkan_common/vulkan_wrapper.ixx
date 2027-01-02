module;
#include <vulkan/vulkan_core.h>

VK_DEFINE_HANDLE(VmaAllocator)
VK_DEFINE_HANDLE(VmaAllocation)

export module render.vulkan.common:vulkan_wrapper;
import common.types;
import vulkan;
import std;
export {
    using ::VmaAllocation;
    using ::VmaAllocator;
}
export namespace render::vulkan {
namespace wrapper {
struct NoOwner {
        NoOwner() = default;
        NoOwner(std::nullptr_t) {}
        operator bool() const { return false; }  // NOLINT
};

inline void destroy(vk::Instance owner, vk::SurfaceKHR val) noexcept { owner.destroy(val); }
inline void destroy(vk::Instance owner, vk::DebugUtilsMessengerEXT handle) noexcept {
    owner.destroyDebugUtilsMessengerEXT(handle, nullptr);
}
inline void destroy(vk::Instance owner, vk::DebugReportCallbackEXT handle) noexcept {
    owner.destroyDebugReportCallbackEXT(handle, nullptr);
}

template <typename Type, typename OwnerType>
class Handle {
    public:
        /// Construct a handle and hold it's ownership.
        explicit Handle(Type handle_, OwnerType owner_) noexcept : handle{handle_}, owner{owner_} {}

        /// Construct an empty handle.
        Handle() = default;

        /// Construct an empty handle.
        // NOLINTNEXTLINE
        Handle(std::nullptr_t) {}

        /// Copying Vulkan objects is not supported and will never be.
        Handle(const Handle&) = delete;
        auto operator=(const Handle&) -> Handle& = delete;

        /// Construct a handle transferring the ownership from another handle.
        Handle(Handle&& rhs) noexcept
            : handle{std::exchange(rhs.handle, nullptr)}, owner{rhs.owner} {}

        /// Assign the current handle transferring the ownership from another handle.
        /// Destroys any previously held object.
        auto operator=(Handle&& rhs) noexcept -> Handle& {
            Release();
            handle = std::exchange(rhs.handle, nullptr);
            owner = rhs.owner;
            return *this;
        }

        /// Destroys the current handle if it existed.
        ~Handle() noexcept { Release(); }

        /// Destroys any held object.
        void reset() noexcept {
            Release();
            handle = nullptr;
        }

        /// Returns the address of the held object.
        /// Intended for Vulkan structures that expect a pointer to an array.
        [[nodiscard]] auto address() const noexcept -> const Type* {
            return std::addressof(handle);
        }

        /// Returns the held Vulkan handle.
        auto operator*() const noexcept -> Type { return handle; }

        /// Returns true when there's a held object.
        explicit operator bool() const noexcept { return handle != nullptr; }

    protected:
        Type handle = nullptr;
        OwnerType owner = nullptr;

    private:
        /// Destroys the held object if it exists.
        void Release() noexcept {
            if (!handle) {
                return;
            }
            if constexpr (std::is_same_v<vk::Device, OwnerType>) {
                if constexpr (std::is_same_v<vk::DeviceMemory, Type>) {
                    owner.free(handle);
                } else {
                    owner.destroy(handle);
                }
            } else if constexpr (std::is_same_v<NoOwner, OwnerType>) {
                handle.destroy();
            } else {
                destroy(owner, handle);
            }
        }
};

/// Array of a pool allocation.
/// Analogue to std::vector
template <typename AllocationType, typename PoolType>
class PoolAllocations {
    public:
        /// Construct an empty allocation.
        PoolAllocations() = default;
        ~PoolAllocations() = default;
        PoolAllocations(const PoolAllocations&) = delete;
        auto operator=(const PoolAllocations&) -> PoolAllocations = delete;
        /// Construct an allocation. Errors are reported through IsOutOfPoolMemory().
        explicit PoolAllocations(std::vector<AllocationType> allocations_, vk::Device device_,
                                 PoolType pool) noexcept
            : allocations_{std::move(allocations_)},
              num_{allocations_.size()},
              device_{device_},
              pool_{pool} {}
        explicit PoolAllocations(vk::Device device, PoolType pool, std::size_t num) noexcept
            : num_{num}, device_{device}, pool_{pool} {
            if constexpr (std::is_same_v<vk::CommandPool, PoolType> &&
                          std::is_same_v<vk::CommandBuffer, AllocationType>) {
                const ::vk::CommandBufferAllocateInfo allocInfo{
                    pool_, ::vk::CommandBufferLevel::ePrimary, num_};
                allocations_ = device_.allocateCommandBuffers(allocInfo);
            }
        }
        explicit PoolAllocations(vk::Device device, std::size_t num,
                                 uint32_t graphics_family) noexcept
            : allocations_{std::move(allocations_)}, num_{num}, device_{device} {
            ::vk::CommandPoolCreateInfo createInfo;
            createInfo.setQueueFamilyIndex(graphics_family)
                .setFlags(::vk::CommandPoolCreateFlagBits::eResetCommandBuffer |
                          ::vk::CommandPoolCreateFlagBits::eTransient);
            pool_ = device.createCommandPool(createInfo);
            if constexpr (std::is_same_v<vk::CommandPool, PoolType> &&
                          std::is_same_v<vk::CommandBuffer, AllocationType>) {
                const ::vk::CommandBufferAllocateInfo allocInfo{
                    pool_, ::vk::CommandBufferLevel::ePrimary, num_};
                allocations_ = device_.allocateCommandBuffers(allocInfo);
            }
        }
        /// Construct an allocation transferring ownership from another allocation.
        PoolAllocations(PoolAllocations&& rhs) noexcept
            : allocations_{std::move(rhs.allocations_)},
              num_{rhs.num_},
              device_{rhs.device_},
              pool_{rhs.pool_} {
            rhs.device_ = nullptr;
            rhs.pool_ = nullptr;
        }

        /// Assign an allocation transferring ownership from another allocation.
        auto operator=(PoolAllocations&& rhs) noexcept -> PoolAllocations& {
            allocations_ = std::move(rhs.allocations_);
            num_ = rhs.num_;
            device_ = rhs.device_;
            pool_ = rhs.pool_;
            rhs.device_ = nullptr;
            rhs.pool_ = nullptr;
            return *this;
        }

        /// Returns the number of allocations.
        [[nodiscard]] auto size() const noexcept -> std::size_t { return num_; }

        /// Returns a pointer to the array of allocations.
        auto data() const noexcept -> AllocationType const* { return allocations_.data(); }

        /// Returns the allocation in the specified index.
        /// @pre index < size()
        auto operator[](std::size_t index) const noexcept -> AllocationType {
            return allocations_[index];
        }

        /// True when a pool fails to construct.
        [[nodiscard]] auto isOutOfPoolMemory() const noexcept -> bool { return !device_; }

    private:
        std::vector<AllocationType> allocations_;
        std::size_t num_ = 0;
        vk::Device device_ = nullptr;
        PoolType pool_ = nullptr;
};

}  // namespace wrapper

class VulkanException final : public std::exception {
    public:
        /// @pre result != VK_SUCCESS
        explicit VulkanException(vk::Result result_) : result{result_} {}
        [[nodiscard]] auto what() const noexcept -> const char* override;
        [[nodiscard]] auto getResult() const noexcept -> vk::Result { return result; }

    private:
        vk::Result result;
};

/// Throws a Vulkan exception if result is not success.
inline void check(vk::Result result) {
    if (result != vk::Result::eSuccess) {
        throw VulkanException(result);
    }
}

using DebugUtilsMessenger = wrapper::Handle<vk::DebugUtilsMessengerEXT, vk::Instance>;
using DebugReportCallback = wrapper::Handle<vk::DebugReportCallbackEXT, vk::Instance>;
using SurfaceKHR = wrapper::Handle<vk::SurfaceKHR, vk::Instance>;

class Instance : public wrapper::Handle<vk::Instance, wrapper::NoOwner> {
        using Handle<vk::Instance, wrapper::NoOwner>::Handle;

    public:
        /// Creates a Vulkan instance.
        /// @throw Exception on initialization error.
        static auto Create(const vk::ApplicationInfo& appInfo, std::span<const char*> layers,
                           std::span<const char*> extensions) -> Instance;

        /// Enumerates physical devices.
        /// @return Physical devices and an empty handle on failure.
        /// @throw Exception on Vulkan error.
        [[nodiscard]] auto EnumeratePhysicalDevices() const -> std::vector<vk::PhysicalDevice>;

        /// Creates a debug callback messenger.
        /// @throw Exception on creation failure.
        [[nodiscard]] auto CreateDebugUtilsMessenger(
            const vk::DebugUtilsMessengerCreateInfoEXT& create_info) const -> DebugUtilsMessenger;

        /// Creates a debug report callback.
        /// @throw Exception on creation failure.
        [[nodiscard]] auto CreateDebugReportCallback(
            const vk::DebugReportCallbackCreateInfoEXT& create_info) const -> DebugReportCallback;
};

class Semaphore : public wrapper::Handle<vk::Semaphore, vk::Device> {
        using Handle<vk::Semaphore, vk::Device>::Handle;

    public:
        /// Set object name.
        void SetObjectNameEXT(const char* name) const;

        [[nodiscard]] auto getCounter() const -> u64 {
            return owner.getSemaphoreCounterValue(handle);
        }

        /**
         * Waits for a timeline semaphore on the host.
         *
         * @param value   Value to wait
         * @param timeout Time in nanoseconds to timeout
         * @return        True on successful wait, false on timeout
         */
        [[nodiscard]] auto Wait(u64 value, u64 timeout = std::numeric_limits<u64>::max()) const
            -> bool {
            switch (auto result = owner.waitSemaphores(
                        vk::SemaphoreWaitInfo().setSemaphores(handle).setValues(value), timeout)) {
                case vk::Result::eSuccess:
                    return true;
                case vk::Result::eTimeout:
                    return false;
                default:
                    throw VulkanException(result);
            }
        }
};

class Fence : public wrapper::Handle<vk::Fence, vk::Device> {
        using Handle<vk::Fence, vk::Device>::Handle;

    public:
        /// Set object name.
        void SetObjectNameEXT(const char* name) const;

        [[nodiscard]] auto Wait(u64 timeout = std::numeric_limits<u64>::max()) const noexcept
            -> vk::Result {
            return owner.waitForFences(handle, true, timeout);
        }

        [[nodiscard]] auto GetStatus() const noexcept -> vk::Result {
            return owner.getFenceStatus(handle);
        }

        void Reset() const { owner.resetFences(handle); }
};

class LogicDevice : public wrapper::Handle<vk::Device, wrapper::NoOwner> {
        using Handle<vk::Device, wrapper::NoOwner>::Handle;

    public:
        static auto Create(vk::PhysicalDevice physical_device,
                           const std::vector<vk::DeviceQueueCreateInfo>& queues_ci,
                           const std::vector<const char*>& enabled_extensions, const void* next)
            -> LogicDevice;
        [[nodiscard]] auto createFence(const vk::FenceCreateInfo& ci) const -> Fence;
        [[nodiscard]] auto createSemaphore(const vk::SemaphoreCreateInfo& ci) const -> Semaphore;
        [[nodiscard]] auto createSemaphore() const -> Semaphore;
};

}  // namespace render::vulkan
