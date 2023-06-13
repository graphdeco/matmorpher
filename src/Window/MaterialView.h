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

    SPtr<Program> editor_;

    Plane plane_ = Plane(128);

    int currentShown_ = 0;

    SPtr<Pencil> pencil_;
    float mouseRelX_, mouseRelY_;
    bool mousePressed_ = false;

    Morpher& morpher_;

protected:
    void onMouseButton(int button, int action, int mods) override;
    void onMousePosition(double xpos, double ypos) override;
    void onScroll(double xoffset, double yoffset) override;

public:
    MaterialView(Window* window, float x, float y, float w, float h, Morpher& morpher)
    : View(window, x, y, w, h), morpher_(morpher) {}

    void init() override;
    void draw();
    void setTextureShown(int what);
    void reloadShaders();
    SPtr<Pencil> pencil() const { return pencil_; }
};