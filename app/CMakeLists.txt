
add_executable(image_loader 
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    # ImGui Sources
    ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui.cpp
    ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_draw.cpp
    ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_widgets.cpp
    ${PROJECT_SOURCE_DIR}/vendor/imgui/imgui_tables.cpp
    ${PROJECT_SOURCE_DIR}/vendor/imgui/backends/imgui_impl_glfw.cpp
    ${PROJECT_SOURCE_DIR}/vendor/imgui/backends/imgui_impl_opengl3.cpp
    # LodePNG and loadpng Sources directly to executable
    ${PROJECT_SOURCE_DIR}/png_loader/src/lodepng.c
    ${PROJECT_SOURCE_DIR}/png_loader/src/loadpng.c)

target_compile_definitions(image_loader PRIVATE LODEPNG_COMPILE_DISK LODEPNG_COMPILE_ALLOCATORS)

target_include_directories(image_loader PRIVATE
    "${PROJECT_SOURCE_DIR}/vendor/glad/include"
    "${PROJECT_SOURCE_DIR}/vendor/imgui"
    "${PROJECT_SOURCE_DIR}/vendor/imgui/backends"
    "${PROJECT_SOURCE_DIR}/png_loader/include"
)

target_link_libraries(image_loader PRIVATE glfw utility
    )
