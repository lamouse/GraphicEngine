export module render.vulkan:resource_pool;
import common.types;
import :sync_semaphore;
export namespace render::vulkan {

class ResourcePool {
    public:
        explicit ResourcePool(MasterSemaphore& master_semaphore, std::size_t grow_step);

        virtual ~ResourcePool() = default;
        ResourcePool() = default;
        ResourcePool(const ResourcePool&) = delete;
        ResourcePool(ResourcePool&&) noexcept = default;
        auto operator=(const ResourcePool&) -> ResourcePool& = delete;
        auto operator=(ResourcePool&&) noexcept -> ResourcePool& = default;

    protected:
        auto commitResource() -> std::size_t;

        /// Called when a chunk of resources have to be allocated.
        virtual void allocate(std::size_t begin, std::size_t end) = 0;

    private:
        /// Manages pool overflow allocating new resources.
        auto manageOverflow() -> std::size_t;

        /// Allocates a new page of resources.
        void grow();

        MasterSemaphore& m_master_semaphore;
        std::size_t m_grow_step = 0;  ///< Number of new resources created after an overflow
        std::size_t m_hint_iterator =
            0;                     ///< Hint to where the next free resources is likely to be found
        std::vector<u64> m_ticks;  ///< Ticks for each resource
};

}  // namespace render::vulkan