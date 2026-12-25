export module th.render_system.deletion_scheduler;

import std;

import th.render_system.vulkan;

namespace th {

struct DeletionQueue {
    std::vector<std::function<void()>> on_post_delete_actions;
    std::vector<ImageMemoryImageView2> image_memory_image_views;
};

export class DeletionScheduler {
public:
    explicit DeletionScheduler(std::uint32_t queues);

    void setCurrentDeletionQueue(std::uint32_t current_queue);

    void putImage(ImageMemoryImageView2 image_view);

    void scheduleDeletion(std::function<void()> on_delete);

    void purgeQueue(const std::uint32_t queue_index);

private:
    std::uint32_t m_current_queue{ 0 };
    std::vector<DeletionQueue> m_queues;
};

}// namespace th
