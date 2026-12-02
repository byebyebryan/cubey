set(explosion_shader_depends
    ${CUBEY_PYRO_3D_SHADER_DEPENDS}
    "${CMAKE_CURRENT_SOURCE_DIR}/../sim/common/shaders/fluid_ray_box.glsl"
    "${CMAKE_SOURCE_DIR}/shaders/cubey/atmosphere.glsl"
    "${CMAKE_SOURCE_DIR}/shaders/cubey/color_space.glsl"
    "${CMAKE_SOURCE_DIR}/shaders/cubey/environment_lighting.glsl"
    ${CUBEY_PYRO_3D_TERRAIN_SHADER_DEPENDS}
)

cubey_add_app_target(
    cubey_project_explosion_3d
    OUTPUT_NAME explosion_3d
    SHADER_DEFINE CUBEY_PYRO_3D_SHADER_DIR
    WINDOWED_SMOKE_TEST explosion_3d_reaches_glfw
    WINDOWED_SMOKE_PATTERN "explosion_3d: .*rendering 3D explosion project"
    SOURCES
        ${CUBEY_PYRO_3D_SOURCES}
        main.cpp
    SHADERS
        ${CUBEY_PYRO_3D_SHADERS}
    SHADER_INCLUDE_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/../sim/common/shaders"
        "${CMAKE_SOURCE_DIR}/shaders"
    SHADER_DEPENDS ${explosion_shader_depends}
)

# Keep fixed-width shader arithmetic on the shipping Fire and Explosion paths.
# Compile the same sources with the physical-domain and optical study controls.
set(domain_study_shaders ${CUBEY_PYRO_3D_SHADERS})
list(FILTER domain_study_shaders INCLUDE REGEX "pyro_3d_(advect|combust|divergence|pressure|projection|raymarch|shadow)")
add_custom_target(cubey_project_explosion_3d_domain)
cubey_add_glsl_shaders(cubey_project_explosion_3d_domain
    OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders/domain"
    DEFINES PYRO_DOMAIN_STUDY=1
    SOURCES ${domain_study_shaders}
    INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/../sim/common/shaders"
    DEPENDS ${explosion_shader_depends}
)
add_dependencies(cubey_project_explosion_3d cubey_project_explosion_3d_domain)

if (BUILD_TESTING)
    set(CUBEY_EXPLOSION_3D_HEADLESS_SMOKE_OUTPUT
        "${CMAKE_CURRENT_BINARY_DIR}/explosion-3d-headless-smoke.png"
    )
    cubey_add_png_smoke_test(
        explosion_3d_headless_writes_png
        cubey_project_explosion_3d
        "${CUBEY_EXPLOSION_3D_HEADLESS_SMOKE_OUTPUT}"
        --frames 4
        --grid-width 32
        --grid-height 32
        --grid-depth 32
    )
    if (CUBEY_HAS_LIBAV)
        set(CUBEY_EXPLOSION_3D_HEADLESS_VIDEO_SMOKE_OUTPUT
            "${CMAKE_CURRENT_BINARY_DIR}/explosion-3d-headless-smoke.mp4"
        )
        cubey_add_video_smoke_test(
            explosion_3d_headless_writes_video
            cubey_project_explosion_3d
            "${CUBEY_EXPLOSION_3D_HEADLESS_VIDEO_SMOKE_OUTPUT}"
            --grid-width 24
            --grid-height 24
            --grid-depth 24
        )
    endif()
endif()
