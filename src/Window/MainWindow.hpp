#pragma once

#include "Window/Window.hpp"
#include "Utils/Morpher.hpp"
#include "RenderView.hpp"
#include "EditorView.hpp"

#include <map>
#include <optional>
#include <functional>
#include <vector>


class Toggle
{
using OptFn = std::optional<std::function<void(bool)>>;

public:
    Toggle(unsigned int key, bool default_state, OptFn callback_fn);
    Toggle(unsigned int key, bool default_state);
    void operator()();
    bool toggled() const { return toggled_; }
    unsigned int key() const { return key_; }
    void callback();

private:
    unsigned int key_;
    bool toggled_;
    OptFn on_change_;
};

class MainWindow : public Window {
public:
    MainWindow(GLFWwindow* handle, Morpher& morpher);

    void on_key(unsigned int codepoint) override;

    static const float gui_init_width;
    static const float view_width;

protected:
    void gui() override;

private:
    Morpher& morpher_;
    std::map<std::string, Toggle> toggles_;
    std::vector<float> interp_values_;

    enum Screenshot { full, render, texture };
    Screenshot screenshot_mode_;

    bool toggled(const std::string& name);

    RenderView& render_view() const;
    EditorView& editor_view() const;
};