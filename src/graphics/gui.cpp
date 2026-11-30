#include <graphics/gui.hpp>

#include <imgui_impl_opengl3.h>
#include <imgui_impl_glfw.h>
#include <imgui_internal.h>

#include <core/window.hpp>
#include <core/logger.hpp>

namespace vision::graphics {
	static constexpr auto DEFAULT_CONFIG_FLAGS = ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
	static constexpr auto DOCKSPACE_WINDOW_FLAGS = ImGuiWindowFlags_NoBringToFrontOnFocus |
			ImGuiWindowFlags_NoNavFocus |
			ImGuiWindowFlags_NoDocking |
			ImGuiWindowFlags_NoTitleBar |
			ImGuiWindowFlags_NoResize |
			ImGuiWindowFlags_NoMove |
			ImGuiWindowFlags_NoCollapse |
			ImGuiWindowFlags_MenuBar |
			ImGuiWindowFlags_NoBackground |
			ImGuiWindowFlags_NoScrollbar;
	
	static constexpr auto DEFAULT_FONT_SIZE = 22.0f;

    void gui::init() {
		VISION_DEBUG("initialize Imgui...");

		auto& window = vision::core::window::instance();
		IMGUI_CHECKVERSION();
		ImGui::CreateContext();

		auto& io = ImGui::GetIO();
		io.ConfigFlags = DEFAULT_CONFIG_FLAGS;    
		
		VISION_ASSERT(ImGui_ImplGlfw_InitForOpenGL(&window.handle(), true), "ImGui GLFW impl failed!");
		VISION_ASSERT(ImGui_ImplOpenGL3_Init(), "ImGui OpenGL3 init failed!");

		io.Fonts->AddFontFromFileTTF("fonts/Roboto-Regular.ttf", DEFAULT_FONT_SIZE);
    }

	void gui::begin_dockspace_window() {
		const auto viewport = ImGui::GetMainViewport();
		
		ImGui::SetNextWindowPos(viewport->Pos);
		ImGui::SetNextWindowSize(viewport->Size);
		ImGui::SetNextWindowViewport(viewport->ID);
		
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);			
		ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);	
		ImGui::Begin("##dockspace_wnd", nullptr, DOCKSPACE_WINDOW_FLAGS);
	}
	
	void gui::dockspace() {
		const auto dockId = ImGui::GetID("dockspace");
		ImGui::DockSpace(dockId, ImVec2(0.0f, 0.0f), ImGuiDockNodeFlags_PassthruCentralNode);
		ImGui::PopStyleVar(3);
	}

	void gui::end_dockspace_window() {
		ImGui::End();
	}

    void gui::begin() {
        ImGui_ImplOpenGL3_NewFrame();
		ImGui_ImplGlfw_NewFrame();
		ImGui::NewFrame();
    }
	
    void gui::end() {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    void gui::destroy() {
        ImGui_ImplOpenGL3_Shutdown();
		ImGui_ImplGlfw_Shutdown();
		ImGui::DestroyContext();
    }
}