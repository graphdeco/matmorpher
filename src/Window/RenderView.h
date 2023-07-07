#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Rendering/Camera.h"
#include "Utils/Morpher.h"

class RenderView : public View {
private:
    PatchedPlane planeMesh_ = PatchedPlane(32);
    PatchedSphere sphereMesh_ = PatchedSphere(64, 64, 1.f);
    
    enum RenderMesh;
    RenderMesh renderedMesh_;

    Camera camera_;
    bool mousePressed_ = false;
    int mouseButton_ = -1;

    bool showWireframe_ = false;

    Morpher& morpher_;

    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    enum RenderMesh { plane = 0, sphere = 1 };

    RenderView(Window* window, float x, float y, float w, float h, Morpher& morpher);

    void draw(SPtr<Texture> mixmap);
    void showWireframe(bool show);
    Camera& camera() { return camera_; }
    void setRenderedMesh(RenderMesh mesh);
};