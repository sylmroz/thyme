export module th.platform.imgui_context;

import imgui;

export namespace th {

class ImGuiContext {

public:
    explicit ImGuiContext() {
        init();
    }

    ImGuiContext(const ImGuiContext& ) = delete;
    ImGuiContext(ImGuiContext&& ) = delete;
    auto operator=(const ImGuiContext& ) -> ImGuiContext& = delete;
    auto operator=(ImGuiContext&& other) -> ImGuiContext& = delete;


    ~ImGuiContext() noexcept {
        ImGui::DestroyContext();
    }

private:
    static void init() noexcept {
        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
        //io.ConfigDockingAlwaysTabBar = true;

        ImGui::StyleColorsDark();

        auto& style = ImGui::GetStyle();
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable) {
            style.WindowRounding = 0.0f;
            style.Colors[ImGuiCol_WindowBg].w = 1.0f;
        }
    }
};

}// namespace th
