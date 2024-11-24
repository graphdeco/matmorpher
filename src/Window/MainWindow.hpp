#pragma once

#include "Window/Window.hpp"
#include "Morphing/Morpher.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"
#include "Utils/Common.hpp"
#include "Utils/Sequencing.hpp"

#include <vector>
#include <memory>


class MainWindow : public Window {
public:
    // Whether or not to use linear interpolation instead of matmorpher
    bool use_linear;
    // Tesselation level used in the morpher's rendering.
    int tess_level;
    // Whether or not to display the graphical interface.
    bool gui_on;
    // Whether or not to show the currently selected texture on the
    // editor side also on the render side.
    bool show_texture_on_render;
    // Scaling and offset for UV texture coordinates
    float uv_scaling;
    float uv_offset[2];

    // Screenshot mode (fullscreen, render side or editor side).
    enum class ScreenshotMode { 
        kFull, kRender, kTexture
    } screenshot_mode;

    // Global interpolation values for the interpolation map, applied
    // only whe changed in the GUI.
    std::vector<float> interps;
    
    MainWindow(GLFWwindow* handle, SPtr<Morpher> morpher, const std::filesystem::path& skyHDRMap);

    void update() override;
    void on_key(unsigned int codepoint) override;
    void on_mouse_button(int button, int action, int mods);
    void on_mouse_position(double xpos, double ypos);
    void on_scroll(double xoffset, double yoffset);
    void on_window_resize(int width, int height);

private:
    SPtr<Morpher> morpher_;
    SPtr<RenderView> render_view_;
    SPtr<EditorView> editor_view_;

    std::string sequence_file_;
    std::vector<SequenceStep> sequence_;
    int current_sequence_step_;

    void gui();
    void save_screenshot(const std::filesystem::path& path, GLenum src_buf);
};