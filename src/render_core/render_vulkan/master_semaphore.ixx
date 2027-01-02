export module render.vulkan:sync_semaphore;

import std;
import vulkan;
import render.vulkan.common;
import common.types;

export namespace render::vulkan {
class MasterSemaphore {
        using Waitable = std::pair<u64, Fence>;

    public:
        MasterSemaphore(const MasterSemaphore&) = delete;
        MasterSemaphore(MasterSemaphore&&) noexcept = delete;
        auto operator=(const MasterSemaphore&) -> MasterSemaphore& = delete;
        auto operator=(MasterSemaphore&&) noexcept -> MasterSemaphore& = delete;
        explicit MasterSemaphore(const Device& device);
        ~MasterSemaphore() = default;
        /// Returns the current logical tick.
        [[nodiscard]] auto currentTick() const noexcept -> u64 {
            return m_current_tick.load(std::memory_order_acquire);
        }

        /// Returns the last known GPU tick.
        [[nodiscard]] auto knownGpuTick() const noexcept -> u64 {
            return m_gpu_tick.load(std::memory_order_acquire);
        }

        /// Returns true when a tick has been hit by the GPU.
        [[nodiscard]] auto isFree(u64 tick) const noexcept -> bool {
            return knownGpuTick() >= tick;
        }

        /// Advance to the logical tick and return the old one
        [[nodiscard]] auto nextTick() noexcept -> u64 {
            return m_current_tick.fetch_add(1, std::memory_order_release);
        }

        /// Refresh the known GPU tick
        void refresh();

        /// Waits for a tick to be hit on the GPU
        void wait(u64 tick);

        /// Submits the device graphics queue, updating the tick as necessary
        void submitQueue(vk::CommandBuffer& cmdbuf, vk::CommandBuffer& upload_cmdbuf,
                         vk::Semaphore signal_semaphore, vk::Semaphore wait_semaphore,
                         u64 host_tick);

    private:
        void submitQueueTimeline(vk::CommandBuffer& cmdbuf, vk::CommandBuffer& upload_cmdbuf,
                                 vk::Semaphore signal_semaphore, vk::Semaphore wait_semaphore,
                                 u64 host_tick);
        void submitQueueFence(vk::CommandBuffer& cmdbuf, vk::CommandBuffer& upload_cmdbuf,
                              vk::Semaphore signal_semaphore, vk::Semaphore wait_semaphore,
                              u64 host_tick);

        void waitThread(std::stop_token token);

        auto getFreeFence() -> Fence;

        const Device& m_device;              ///< Device.
        Semaphore m_semaphore;               ///< Timeline semaphore.
        std::atomic<u64> m_gpu_tick{0};      ///< Current known GPU tick.
        std::atomic<u64> m_current_tick{1};  ///< Current logical tick.
        std::mutex m_wait_mutex;
        std::mutex m_free_mutex;
        std::condition_variable m_free_cv;
        std::condition_variable_any m_wait_cv;
        std::queue<Waitable>
            m_wait_queue;  ///< Queue for the fences to be waited on by the wait thread.
        std::deque<Fence> m_free_queue;  ///< Holds available fences for submission.
        std::jthread m_debug_thread;     ///< Debug thread to workaround validation layer bugs.
        std::jthread m_wait_thread;      ///< Helper thread that waits for submitted fences.
};
}  // namespace render::vulkan