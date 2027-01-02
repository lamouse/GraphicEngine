module;
module render.vulkan;
import std;
import :resource_pool;
namespace render::vulkan {
ResourcePool::ResourcePool(MasterSemaphore& master_semaphore, std::size_t grow_step)
    : m_master_semaphore{master_semaphore}, m_grow_step{grow_step} {}

auto ResourcePool::commitResource() -> std::size_t {
    // Refresh semaphore to query updated results
    m_master_semaphore.refresh();
    const u64 gpu_tick = m_master_semaphore.knownGpuTick();
    const auto search = [this, gpu_tick](std::size_t begin,
                                         std::size_t end) -> std::optional<std::size_t> {
        for (std::size_t iterator = begin; iterator < end; ++iterator) {
            if (gpu_tick >= m_ticks[iterator]) {
                m_ticks[iterator] = m_master_semaphore.currentTick();
                return iterator;
            }
        }
        return std::nullopt;
    };
    // Try to find a free resource from the hinted position to the end.
    std::optional<std::size_t> found = search(m_hint_iterator, m_ticks.size());
    if (!found) {
        // Search from beginning to the hinted position.
        found = search(0, m_hint_iterator);
        if (!found) {
            // Both searches failed, the pool is full; handle it.
            const std::size_t free_resource = manageOverflow();

            m_ticks[free_resource] = m_master_semaphore.currentTick();
            found = free_resource;
        }
    }
    // Free iterator is hinted to the resource after the one that's been committed.
    m_hint_iterator = (*found + 1) % m_ticks.size();
    return *found;
}

auto ResourcePool::manageOverflow() -> std::size_t {
    const std::size_t old_capacity = m_ticks.size();
    grow();

    // The last entry is guaranteed to be free, since it's the first element of the freshly
    // allocated resources.
    return old_capacity;
}

void ResourcePool::grow() {
    const std::size_t old_capacity = m_ticks.size();
    m_ticks.resize(old_capacity + m_grow_step);
    allocate(old_capacity, old_capacity + m_grow_step);
}
}  // namespace render::vulkan
