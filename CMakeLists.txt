cmake_minimum_required(VERSION 3.25)

project(WindowingEngine
    VERSION 0.0.1
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# export compiler commands for clangd/others..
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(WindowingEngine
    src/main.cpp
    src/first_app.cpp
    src/we_device.cpp
    src/we_pipeline.cpp
    src/we_window.cpp
    src/we_swap_chain.cpp
    src/we_model.cpp
    src/we_game_object.cpp
    src/we_renderer.cpp
    src/we_render_system.cpp
    src/we_camera.cpp
    src/we_buffer.cpp
    src/we_command_buffers.cpp
    src/we_descriptors.cpp
    src/keyboard_movement_controller.cpp
    src/tiny_obj_c.c
    src/tobj_tess.c
)

target_link_libraries(WindowingEngine
    PRIVATE glfw vulkan dl pthread X11 Xxf86vm Xrandr Xi )

target_include_directories(WindowingEngine
    PRIVATE
    ${PROJECT_SOURCE_DIR}/src
)

target_compile_options(WindowingEngine
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

target_compile_definitions(WindowingEngine PRIVATE
    TOBJ_ENABLE_FILE_IO
)

add_custom_command(
  TARGET WindowingEngine POST_BUILD
    COMMAND bash .././compile_shaders.sh
    COMMENT "Build finished | Compiling shaders..."
)
