# Copyright (c) 2017 - 2019 -- Élie Michel <elie.michel@exppad.com>
# Reproduce the original folder layout in IDE
function(group_source_by_folder)
    foreach(file ${ARGV}) 
        # Get the directory of the source file
        get_filename_component(parent_dir "${file}" DIRECTORY)

        # Remove common directory prefix to make the group
        string(REPLACE "${CMAKE_CURRENT_SOURCE_DIR}" "" group "${parent_dir}")

        # Make sure we are using windows slashes
        string(REPLACE "/" "\\" group "${group}")

        # Group into "Source Files" and "Header Files"
        if ("${file}" MATCHES ".*\\.cpp")
           set(group "Source Files\\${group}")
        elseif("${file}" MATCHES ".*\\.h")
           set(group "Header Files\\${group}")
        endif()

        source_group("${group}" FILES "${file}")
    endforeach()
endfunction()


find_package(Eigen3 CONFIG REQUIRED)
find_package(glfw3 CONFIG REQUIRED)

set(LIBS
	
	ann
	glad
	glm
	stb_image
	smooth_contours
	mikktspace
	
	Eigen3::Eigen
)

set(SRCS

	main.cpp

	imgui/imconfig.h
	imgui/imgui_demo.cpp
	imgui/imgui_draw.cpp
	imgui/imgui_impl_glfw.cpp
	imgui/imgui_impl_glfw.h
	imgui/imgui_impl_opengl3_loader.h
	imgui/imgui_impl_opengl3.cpp
	imgui/imgui_impl_opengl3.h
	imgui/imgui_internal.h
	imgui/imgui_tables.cpp
	imgui/imgui_widgets.cpp
	imgui/imgui.cpp
	imgui/imgui.h
	imgui/imstb_rectpack.h
	imgui/imstb_textedit.h
	imgui/imstb_truetype.h

	Rendering/Debug.cpp
	Rendering/Camera.cpp
	Rendering/Program.cpp
	Rendering/Mesh.cpp
	Rendering/Texture.cpp
	Rendering/Material.cpp
	Rendering/FBO.cpp

	Window/Window.cpp
	Window/MainWindow.cpp
	Window/View.cpp
	Window/RenderView.cpp
	Window/EditorView.cpp

	Utils/Color.cpp
	Utils/Morpher.cpp
	Utils/Gaussianize.cpp
	Utils/Pencil.cpp
	Utils/ComputeShader.cpp
	Utils/HeightFactor.cpp
	Utils/NormalDetails.cpp
	Utils/Viewport.cpp
	
	Maths/Utils.cpp
	Maths/CDF.cpp
	Maths/Remap.cpp
)
add_executable (MatMorpher "${SRCS}")

# For IDE projects
group_source_by_folder(${SRCS})

# Add include directories to a target in IDE
target_include_directories(MatMorpher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_include_directories(MatMorpher PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../libs/CLI11")

# Specify libraries to use when linking a given target and/or its dependents
target_link_libraries(MatMorpher LINK_PRIVATE "${LIBS}" "${CMAKE_DL_LIBS}" glfw)

# select working dir for the msvc debugger
set_target_properties(MatMorpher PROPERTIES
	VS_DEBUGGER_WORKING_DIRECTORY  "${CMAKE_CURRENT_LIST_DIR}/../bin"
)

# target_compile_options(MatMorpher PRIVATE /W4 /WX)

# select output dir for the exe
set_target_properties(MatMorpher PROPERTIES
	RUNTIME_OUTPUT_DIRECTORY_DEBUG          "${CMAKE_CURRENT_LIST_DIR}/../bin"
	RUNTIME_OUTPUT_DIRECTORY_RELEASE        "${CMAKE_CURRENT_LIST_DIR}/../bin"
	RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_CURRENT_LIST_DIR}/../bin"
	RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL     "${CMAKE_CURRENT_LIST_DIR}/../bin"
)

# set_target_properties(MatMorpher PROPERTIES DEBUG_POSTFIX "-debug")
# set_target_properties(MatMorpher PROPERTIES RELEASE_POSTFIX "-release")
