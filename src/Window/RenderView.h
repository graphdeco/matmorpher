#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Rendering/Camera.h"
#include "Utils/Morpher.h"

class RenderView : public View {
private:
    Plane mesh_ = Plane(512);

    Camera camera_;
    bool mousePressed_ = false;

    bool showWireframe_ = false;

    Morpher& morpher_;

    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    RenderView(Window* window, float x, float y, float w, float h, Morpher& morpher)
    : View(window, x, y, w, h), morpher_(morpher) {}

    void init() override;
    void draw(SPtr<Texture> mixmap);
    void showWireframe(bool show);
};