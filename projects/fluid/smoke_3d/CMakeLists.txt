set(sim "${CMAKE_CURRENT_SOURCE_DIR}/../sim")
cubey_add_app_target(
    cubey_project_smoke_3d
    OUTPUT_NAME smoke_3d
    SHADER_DEFINE CUBEY_GAS_SHADER_DIR
    WINDOWED_SMOKE_TEST smoke_3d_reaches_glfw
    WINDOWED_SMOKE_PATTERN "smoke_3d: .*rendering gas simulation"
    SOURCES main.cpp ../sim/smoke_3d/smoke_3d.cpp
    SHADERS
        ../sim/gas/gas.vert
        ../sim/smoke_3d/shaders/smoke_3d.frag
        ../sim/smoke_3d/shaders/predict.comp
        ../sim/smoke_3d/shaders/correct.comp
        ../sim/smoke_3d/shaders/curl.comp
        ../sim/smoke_3d/shaders/feeds.comp
        ../sim/smoke_3d/shaders/divergence.comp
        ../sim/smoke_3d/shaders/pressure.comp
        ../sim/smoke_3d/shaders/project.comp
        ../sim/smoke_3d/shaders/light.comp
    SHADER_INCLUDE_DIRS "${sim}/gas" "${sim}/smoke_3d/shaders"
    SHADER_DEPENDS "${sim}/gas/gas.glsl" "${sim}/smoke_3d/shaders/volume.glsl"
)
target_link_libraries(cubey_project_smoke_3d PRIVATE cubey_project_gas)
target_include_directories(cubey_project_smoke_3d PRIVATE "${sim}/smoke_3d")
if (BUILD_TESTING)
    cubey_add_windowed_sync_test(smoke_3d_windowed_sync cubey_project_smoke_3d)
    cubey_add_png_smoke_test(smoke_3d_headless_writes_png cubey_project_smoke_3d
        "${CMAKE_CURRENT_BINARY_DIR}/smoke_3d.png" --frames 24 --grid-width 144)
    if (CUBEY_HAS_LIBAV)
        cubey_add_video_smoke_test(smoke_3d_headless_writes_video cubey_project_smoke_3d
            "${CMAKE_CURRENT_BINARY_DIR}/smoke_3d.mp4" --grid-width 144)
    endif()
endif()
