#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Utils/Morpher.h"
#include "Utils/Pencil.h"
#include "Rendering/FBO.h"

class EditorView : public View {
private:
    Plane plane_ = Plane(128);
    PatchedPlane patchedPlane_ = PatchedPlane(32);
    Program editor_;

    int currentShown_ = 0;

    Pencil pencil_;
    float mouseRelX_, mouseRelY_;
    bool mousePressed_ = false;

    Morpher& morpher_;

protected:
    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    EditorView(Window* window, float x, float y, float w, float h, Morpher& morpher);

    void draw();
    void setTextureShown(int what);
    void showPencilRadius(bool show);
    void reloadShaders();
    Pencil& pencil() { return pencil_; }
};