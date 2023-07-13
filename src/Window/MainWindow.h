#pragma once

#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Window/Window.h"
#include "Window/RenderView.h"
#include "Window/EditorView.h"
#include "Rendering/Camera.h"
#include "Utils/Morpher.h"
#include <map>
#include <optional>
#include <functional>
#include <vector>

class MainWindow : public WindowWithGUI {
private:
    Morpher& morpher_;
    
    RenderView renderView_;
    EditorView editorView_;
    double mouseX_, mouseY_;

    struct Toggle {
        unsigned int key;
        bool toggled;
        std::optional<std::function<void(bool)>> onChange;

        void toggle() {
            toggled = !toggled;
            callback();
        }

        void callback(){
            if(onChange.has_value())
                onChange.value()(toggled);
        }
    };
    std::map<std::string, Toggle> toggles_;

    std::vector<float> interpValues_;

    enum ScreenshotMode { full = 0, render = 1, texture = 2 };
    int screenshotMode_ = full;

    bool toggled(const std::string& name){
        return toggles_[name].toggled;
    }

    void updateInterpolationValue(unsigned int i);

protected:
    void gui() override;
    void draw() override;

public:
    MainWindow(GLFWwindow* handle, Morpher& morpher);

    void onKey(unsigned int codepoint) override;
    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

    void init() override;
};