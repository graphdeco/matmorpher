find_package(glfw3 CONFIG REQUIRED)

add_library(imgui
    imgui_demo.cpp
    imgui_draw.cpp
    imgui_impl_glfw.cpp
    imgui_impl_opengl3.cpp
    imgui_tables.cpp
    imgui_widgets.cpp
    imgui_stdlib.cpp
    imgui.cpp
)

target_link_libraries(imgui LINK_PRIVATE glfw)