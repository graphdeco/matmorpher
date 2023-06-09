#pragma once

#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Window/Window.h"
#include "Window/RenderView.h"
#include "Window/MaterialView.h"
#include "Rendering/Camera.h"
#include "Utils/Morpher.h"
#include <map>
#include <optional>
#include <functional>

class MainWindow : public WindowWithGUI {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

    SPtr<Morpher> morpher_;
    float interpolation_;
    
    RenderView renderView_;
    MaterialView matView_;
    double mouseX_, mouseY_;

    struct Toggle {
        unsigned int key;
        bool toggled;
        std::optional<std::function<void(bool)>> onChange;

        void toggle() {
            toggled = !toggled;
            if(onChange.has_value())
                onChange.value()(toggled);
        }
    };
    std::map<std::string, Toggle> toggles_;

    bool toggled(const std::string& name){
        return toggles_[name].toggled;
    }

protected:
    void gui() override;
    void draw() override;

public:
    MainWindow(GLFWwindow* handle) : WindowWithGUI(handle) {}

    void onKey(unsigned int codepoint) override;
    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

    void init() override;
};