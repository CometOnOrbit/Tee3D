cmake_minimum_required(VERSION 3.20)
project(tee3d LANGUAGES CXX)

include(CTest)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_definitions(UNICODE _UNICODE)
if(MSVC)
    add_compile_options(/W4 /permissive- /EHsc /utf-8 /MP)
endif()

add_library(tee_simulation STATIC
    src/Camera.cpp
    src/Hook.cpp
    src/Impacts.cpp
    src/TargetPhysics.cpp
    src/Movement.cpp
    src/Motion.cpp
    src/Simulation.cpp
    src/SimulationCombat.cpp
)
target_include_directories(tee_simulation PUBLIC src)
if(BUILD_TESTING)
    add_executable(tee3d_tests tests/SimulationTests.cpp)
    target_link_libraries(tee3d_tests PRIVATE tee_simulation)
    add_test(NAME simulation COMMAND tee3d_tests)
    add_executable(impact_tests tests/ImpactTests.cpp)
    target_link_libraries(impact_tests PRIVATE tee_simulation)
    add_test(NAME impacts COMMAND impact_tests)
    add_executable(motion_tests tests/MotionTests.cpp)
    target_link_libraries(motion_tests PRIVATE tee_simulation)
    add_test(NAME motion COMMAND motion_tests)
endif()

add_library(tee_renderer STATIC
    src/Renderer.cpp
    src/Geometry.cpp
    src/HookGeometry.cpp
    src/Images.cpp
    src/Overlay.cpp
    src/assets/AssetPack.cpp
)
target_link_libraries(tee_renderer PUBLIC d3d11 dxgi d3dcompiler windowscodecs ole32 gdi32 user32)
add_library(tee_audio STATIC src/Audio.cpp)
target_include_directories(tee_audio PUBLIC src)
target_link_libraries(tee_audio PUBLIC xaudio2 ole32)
if(BUILD_TESTING)
    add_executable(pause_tests tests/PauseTests.cpp src/Pause.cpp src/Input.cpp src/Game.cpp)
    target_link_libraries(pause_tests PRIVATE tee_simulation tee_renderer tee_audio)
    add_test(NAME pause COMMAND pause_tests)
    add_executable(audio_tests tests/AudioTests.cpp)
    target_link_libraries(audio_tests PRIVATE tee_audio tee_simulation)
    add_test(NAME audio COMMAND audio_tests "${CMAKE_CURRENT_SOURCE_DIR}/resources/audio" 100)
endif()

add_executable(tee3d WIN32
    src/main.cpp
    src/Game.cpp
    src/Pause.cpp
    src/Scene.cpp
    src/TeeRenderer.cpp
    src/Props.cpp
    src/Mallet.cpp
    src/Effects.cpp
    src/Blast.cpp
    src/Beam.cpp
    src/HookRenderer.cpp
    src/Preview.cpp
    src/Showcase.cpp
    src/HUD.cpp
    src/Input.cpp
)
target_link_libraries(tee3d PRIVATE tee_simulation tee_renderer tee_audio shell32)

add_custom_command(TARGET tee3d POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/resources"
        "$<TARGET_FILE_DIR:tee3d>/resources"
    COMMENT "Copying texture and sound banks beside tee3d.exe"
    VERBATIM
)
