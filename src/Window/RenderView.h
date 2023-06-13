#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Rendering/Camera.h"
#include "Utils/Morpher.h"

class RenderView : public View {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

    Plane mesh_ = Plane(512);

    Camera camera_;
    bool mousePressed_ = false;

    bool showWireframe_ = false;

    SPtr<Program> program_;

    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    RenderView() = default;
    RenderView(Window* window, float x, float y, float w, float h)
    : View(window, x, y, w, h) {}

    void init() override;
    void draw(SPtr<Morpher> Morpher, SPtr<Texture> mixmap);
    void showWireframe(bool show);
    void reloadShaders();
};