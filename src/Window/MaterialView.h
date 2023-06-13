#include "View.h"
#include "Rendering/Mesh.h"
#include "Rendering/Program.h"
#include "Utils/Morpher.h"
#include "Utils/Pencil.h"
#include "Rendering/FBO.h"

class MaterialView : public View {
private:
    template<typename T>
    using SPtr = std::shared_ptr<T>;

    SPtr<Program> program_;

    Plane plane_ = Plane(128);

    int currentShown_ = 0;

    SPtr<Pencil> pencil_;
    float mouseRelX_, mouseRelY_;
    bool mousePressed_ = false;

    SPtr<FBOProgram> renderer_;

protected:
    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    MaterialView() = default;
    MaterialView(Window* window, float x, float y, float w, float h)
    : View(window, x, y, w, h) {}

    void init() override;
    void draw(SPtr<Morpher> morpher);
    void setTextureShown(int what);
    void reloadShaders();
    SPtr<Pencil> pencil() const { return pencil_; }
};