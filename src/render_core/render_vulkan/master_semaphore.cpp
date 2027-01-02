module;
#include "common/log.hpp"
module render.vulkan;

import :sync_semaphore;
namespace {
    constexpr auto LOG_TAG = common::logger::Module::RenderVulkan;
constexpr u64 FENCE_RESERVE_SIZE = 8;
constexpr std::array<vk::PipelineStageFlags, 2> wait_stage_masks{
    ::vk::PipelineStageFlagBits::eAllCommands, ::vk::PipelineStageFlagBits::eColorAttachmentOutput};
}  // namespace
namespace render::vulkan {

MasterSemaphore::MasterSemaphore(const Device& device) : m_device(device) {
    if (!device.hasTimelineSemaphore()) {
        static constexpr vk::FenceCreateInfo fence_ci;
        m_free_queue.resize(FENCE_RESERVE_SIZE);
        std::ranges::generate(m_free_queue, [&] { return device.logical().createFence(fence_ci); });
        m_wait_thread =
            std::jthread([this](std::stop_token token) { waitThread(std::move(token)); });
        return;
    }

    constexpr vk::SemaphoreTypeCreateInfo semaphore_type_ci{
        .semaphoreType = vk::SemaphoreType::eTimeline,
        .initialValue = 0,
    };

    vk::SemaphoreCreateInfo semaphore_ci = vk::SemaphoreCreateInfo().setPNext(&semaphore_type_ci);
    m_semaphore = device.logical().createSemaphore(semaphore_ci);

    // if (not settings::values.render_debug.GetValue()) {
    //     return;
    // }
    // Validation layers have a bug where they fail to track resource usage when using timeline
    // semaphores and synchronizing with GetSemaphoreCounterValue. To workaround this issue, have
    // a separate thread waiting for each timeline semaphore value.
    // NOLINTNEXTLINE
    // m_debug_thread = std::jthread([this](std::stop_token stop_token) {
    //     u64 counter = 0;
    //     while (!stop_token.stop_requested()) {
    //         if (m_semaphore.Wait(counter, 10'000'000)) {
    //             ++counter;
    //         }
    //     }
    // });
}

void MasterSemaphore::waitThread(std::stop_token token) {
    while (!token.stop_requested()) {
        u64 host_tick{};
        Fence fence;
        {
            std::unique_lock lock{m_wait_mutex};
            m_wait_cv.wait(lock, token, [this] { return !m_wait_queue.empty(); });
            if (token.stop_requested()) {
                return;
            }
            std::tie(host_tick, fence) = std::move(m_wait_queue.front());
            m_wait_queue.pop();
        }

        auto waitResult = fence.Wait();
        if (waitResult != ::vk::Result::eSuccess) {
            throw ::std::runtime_error("wait fences");
        }
        fence.Reset();

        {
            std::scoped_lock lock{m_free_mutex};
            m_free_queue.push_front(std::move(fence));
            m_gpu_tick.store(host_tick);
        }
        m_free_cv.notify_one();
    }
}

auto MasterSemaphore::getFreeFence() -> Fence {
    std::scoped_lock lock{m_free_mutex};
    if (m_free_queue.empty()) {
        return m_device.logical().createFence(vk::FenceCreateInfo{});
    }

    auto fence = std::move(m_free_queue.back());
    m_free_queue.pop_back();
    return fence;
}

void MasterSemaphore::submitQueueFence(vk::CommandBuffer& cmdbuf, vk::CommandBuffer& upload_cmdbuf,
                                       vk::Semaphore signal_semaphore, vk::Semaphore wait_semaphore,
                                       uint64_t host_tick) {
    const u32 num_signal_semaphores = signal_semaphore ? 1 : 0;
    const u32 num_wait_semaphores = wait_semaphore ? 1 : 0;

    const std::array cmdbuffers{upload_cmdbuf, cmdbuf};

    vk::SubmitInfo submit_info = vk::SubmitInfo()
                                     .setWaitSemaphoreCount(num_wait_semaphores)
                                     .setWaitSemaphores(wait_semaphore)
                                     .setWaitDstStageMask(wait_stage_masks)
                                     .setCommandBuffers(cmdbuffers)
                                     .setSignalSemaphoreCount(num_signal_semaphores)
                                     .setSignalSemaphores(signal_semaphore);

    auto fence = getFreeFence();
    try {
        m_device.getGraphicsQueue().submit(submit_info, *fence);
        std::scoped_lock lock{m_wait_mutex};
        m_wait_queue.emplace(host_tick, std::move(fence));
        m_wait_cv.notify_one();
    } catch (std::exception& e) {
        LOG_ERROR(LOG_TAG, "GraphicsQueue submit error: {}", e.what());
        std::scoped_lock lock{m_wait_mutex};
        m_wait_queue.emplace(host_tick, std::move(fence));
        m_wait_cv.notify_one();
        throw e;
    }
}


void MasterSemaphore::submitQueueTimeline(vk::CommandBuffer& cmdbuf,
                                          vk::CommandBuffer& upload_cmdbuf,
                                          vk::Semaphore signal_semaphore,
                                          vk::Semaphore wait_semaphore, uint64_t host_tick) {
    const vk::Semaphore timeline_semaphore = *m_semaphore;

    std::vector<u64> signal_values{host_tick};
    std::vector<vk::Semaphore> signal_semaphores = {timeline_semaphore};
    if (signal_semaphore) {
        signal_values.push_back(u64(0));
        signal_semaphores.push_back(signal_semaphore);
    }
    const std::array cmdbuffers{upload_cmdbuf, cmdbuf};
    const vk::TimelineSemaphoreSubmitInfo timeline_si =
        vk::TimelineSemaphoreSubmitInfo().setSignalSemaphoreValues(signal_values);
    vk::SubmitInfo submit_info = vk::SubmitInfo()
                                     .setPNext(&timeline_si)
                                     .setWaitDstStageMask(wait_stage_masks)
                                     .setCommandBuffers(cmdbuffers)
                                     .setSignalSemaphores(signal_semaphores);
    if (wait_semaphore) {
        submit_info.setWaitSemaphores(wait_semaphore);
    } else {
        submit_info.setWaitSemaphoreCount(0);
    }
    try {
        m_device.getGraphicsQueue().submit(submit_info);
    } catch (std::exception& e) {
        LOG_ERROR(LOG_TAG, "GraphicsQueue submit error: {}", e.what());
    }
}

/**
 * @brief 刷新时间线信号量的计数器。
 *
 * 该函数用于刷新 GPU 时间线信号量的计数器。它首先检查是否支持时间线信号量，
 * 如果不支持，则直接返回。然后，它获取当前的 GPU 计数器值，并与时间线信号量的计数器值进行比较。
 * 如果时间线信号量的计数器值小于当前的 GPU 计数器值，则直接返回。
 * 否则，它会更新 GPU 计数器值，直到成功为止。
 */
void MasterSemaphore::refresh() {
    if (!m_semaphore) {
        // If we don't support timeline semaphores, there's nothing to refresh
        return;
    }
    uint64_t this_tick{};
    uint64_t counter{};
    do {
        this_tick = m_gpu_tick.load(std::memory_order_acquire);
        counter = m_semaphore.getCounter();
        if (counter < this_tick) {
            return;
        }
    } while (!m_gpu_tick.compare_exchange_weak(this_tick, counter, std::memory_order_release,
                                              std::memory_order_relaxed));
}

void MasterSemaphore::wait(u64 tick) {
    if (!m_semaphore) {
        // If we don't support timeline semaphores, wait for the value normally
        std::unique_lock lk{m_free_mutex};
        m_free_cv.wait(lk, [&] { return m_gpu_tick.load(std::memory_order_relaxed) >= tick; });
        return;
    }

    // No need to wait if the GPU is ahead of the tick
    if (isFree(tick)) {
        return;
    }

    // Update the GPU tick and try again
    refresh();

    if (isFree(tick)) {
        return;
    }

    // If none of the above is hit, fallback to a regular wait
    while (!m_semaphore.Wait(tick)) {
    }

    refresh();
}

void MasterSemaphore::submitQueue(vk::CommandBuffer& cmdbuf, vk::CommandBuffer& upload_cmdbuf,
                                  vk::Semaphore signal_semaphore, vk::Semaphore wait_semaphore,
                                  u64 host_tick) {
    if (m_semaphore) {
        return submitQueueTimeline(cmdbuf, upload_cmdbuf, signal_semaphore, wait_semaphore,
                                   host_tick);
    }
    return submitQueueFence(cmdbuf, upload_cmdbuf, signal_semaphore, wait_semaphore, host_tick);
}

}  // namespace render::vulkan