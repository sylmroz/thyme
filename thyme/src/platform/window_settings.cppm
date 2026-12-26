export module th.platform.window_settings;

import std;
import glm;

import th.platform.window;
import th.core.events;

namespace th {

export class WindowSettings {
public:
    explicit WindowSettings(WindowConfig default_config) : m_config{ std::move(default_config) } {
        load();
    }

    [[nodiscard]] auto getConfig() const -> WindowConfig {
        return m_config;
    }

    void updateSettings(const std::function<void(WindowConfig& updated_settings)>& on_mutate_setting);

    void setResolution(const glm::uvec2 resolution) {
        updateSettings([resolution](WindowConfig& config) {
            config.width = resolution.x;
            config.height = resolution.y;
        });
    }

    void setMaximized(const bool maximized) {
        updateSettings([maximized](WindowConfig& config) {
            config.maximized = maximized;
        });
    }

private:
    void load();
    void save() const;

    static auto getPathToFile() -> std::filesystem::path;

private:
    WindowConfig m_config;
    std::mutex m_mutex;
};

}// namespace th
