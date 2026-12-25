module;

module th.render_system.deletion_scheduler;

th::DeletionScheduler::DeletionScheduler(const std::uint32_t queues) : m_queues(queues) {}

void th::DeletionScheduler::setCurrentDeletionQueue(const std::uint32_t current_queue) {
    m_current_queue = current_queue;
}

void th::DeletionScheduler::putImage(ImageMemoryImageView2 image_view) {
    m_queues[m_current_queue].image_memory_image_views.push_back(std::move(image_view));
}

void th::DeletionScheduler::scheduleDeletion(std::function<void()> on_delete) {
    m_queues[m_current_queue].on_post_delete_actions.push_back(std::move(on_delete));
}

void th::DeletionScheduler::purgeQueue(const std::uint32_t queue_index) {
    auto& [on_post_delete_actions, image_memory_image_views] = m_queues[queue_index];
    image_memory_image_views.clear();
    for (const auto& on_post_delete_action : on_post_delete_actions) {
        on_post_delete_action();
    }
    on_post_delete_actions.clear();
}