#pragma once

#include "Window/Window.hpp"
#include "Morphing/Morpher.hpp"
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
    Toggle(bool default_state, OptFn callback_fn);
    Toggle(bool default_state);
    void operator()();
    bool toggled() const { return toggled_; }
    void callback();

private:
    bool toggled_;
    OptFn on_change_;
};

class MainWindow : public Window {
public:
    MainWindow(
        GLFWwindow* handle,
        GLsizei morpher_width,
        GLsizei morpher_height,
        const std::vector<std::string>& materials
    );

    void on_key(unsigned int codepoint) override;

protected:
    void gui() override;
    void draw() override;

private:
    Morpher morpher_;

    std::map<std::string, Toggle> toggles_;
    std::vector<float> interp_values_;

    enum Screenshot { full, render, texture };
    Screenshot screenshot_mode_;

    bool toggled(const std::string& name);

    RenderView& render_view() const;
    EditorView& editor_view() const;
};