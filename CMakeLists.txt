cmake_minimum_required(VERSION 3.20)
project(tee3d LANGUAGES CXX)

add_executable(tee3d WIN32
    src/main.cpp
    src/Game.cpp
    src/Scene.cpp
    src/TeeRenderer.cpp
    src/HUD.cpp
    src/Input.cpp
    src/assets/AssetPack.cpp
)

target_compile_features(tee3d PRIVATE cxx_std_20)
target_compile_definitions(tee3d PRIVATE UNICODE _UNICODE)
target_link_libraries(tee3d PRIVATE
    d3d11
    dxgi
    d3dcompiler
    windowscodecs
    ole32
    gdi32
    user32
)

if(MSVC)
    target_compile_options(tee3d PRIVATE /W4 /permissive- /EHsc /utf-8)
endif()

# Keep the checked-in resource layout next to the executable so the demo can
# resolve its atlas textures regardless of the process working directory.
add_custom_command(TARGET tee3d POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:tee3d>/resources"
    COMMENT "Copying Teeworlds resource atlases beside tee3d.exe"
    VERBATIM
)
