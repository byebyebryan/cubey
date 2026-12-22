add_library(cubey_project_fluid_common INTERFACE)
target_include_directories(
    cubey_project_fluid_common
    INTERFACE
        "${CMAKE_CURRENT_SOURCE_DIR}/sim/common"
)
target_link_libraries(
    cubey_project_fluid_common
    INTERFACE
        cubey::core
)

if (BUILD_TESTING)
    add_executable(cubey_project_fluid_common_tests
        sim/common/water_common_tests.cpp
    )
    target_link_libraries(
        cubey_project_fluid_common_tests
        PRIVATE
            cubey_project_fluid_common
            cubey_project_options
            cubey_project_warnings
    )
    add_test(NAME fluid_common_tests COMMAND cubey_project_fluid_common_tests)
endif()

add_library(cubey_project_gas STATIC
    sim/gas/gas_app.cpp
    sim/gas/gas_scene.cpp
)
target_include_directories(cubey_project_gas PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/sim/gas")
target_link_libraries(cubey_project_gas
    PUBLIC cubey::cubey cubey::host
    PRIVATE cubey_project_warnings
)

add_library(cubey_project_gas_2d STATIC sim/gas_2d/gas_2d.cpp)
target_link_libraries(cubey_project_gas_2d PUBLIC cubey_project_gas PRIVATE cubey_project_warnings)
target_include_directories(cubey_project_gas_2d PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/sim/gas_2d")

function(cubey_add_gas_2d name)
    set(sim "${CMAKE_CURRENT_SOURCE_DIR}/../sim")
    cubey_add_app_target(
        cubey_project_${name}
        OUTPUT_NAME ${name}
        SHADER_DEFINE CUBEY_GAS_SHADER_DIR
        WINDOWED_SMOKE_TEST ${name}_reaches_glfw
        WINDOWED_SMOKE_PATTERN "${name}: .*rendering gas simulation"
        SOURCES main.cpp
        SHADERS
            ../sim/gas/gas.vert
            ../sim/gas_2d/shaders/gas_2d.frag
            ../sim/gas_2d/shaders/gas_2d_predict.comp
            ../sim/gas_2d/shaders/gas_2d_react.comp
            ../sim/gas_2d/shaders/gas_2d_force.comp
            ../sim/gas_2d/shaders/gas_2d_dst.comp
            ../sim/gas_2d/shaders/gas_2d_project.comp
            ../sim/gas_2d/shaders/gas_2d_glow.comp
        SHADER_INCLUDE_DIRS "${sim}/gas" "${sim}/gas_2d/shaders"
        SHADER_DEPENDS "${sim}/gas/gas.glsl" "${sim}/gas_2d/shaders/gas_2d.glsl"
    )
    target_link_libraries(cubey_project_${name} PRIVATE cubey_project_gas_2d)
    if (BUILD_TESTING)
        cubey_add_windowed_sync_test(${name}_windowed_sync cubey_project_${name})
        cubey_add_png_smoke_test(${name}_headless_writes_png cubey_project_${name}
            "${CMAKE_CURRENT_BINARY_DIR}/${name}.png" --frames 12)
        if (CUBEY_HAS_LIBAV)
            cubey_add_video_smoke_test(${name}_headless_writes_video cubey_project_${name}
                "${CMAKE_CURRENT_BINARY_DIR}/${name}.mp4")
        endif()
    endif()
endfunction()

add_subdirectory(fire_2d)
add_subdirectory(explosion_2d)
add_subdirectory(smoke_3d)
if (BUILD_TESTING)
    add_test(NAME gas_2d_fields COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/gas_2d.py"
        "$<TARGET_FILE:cubey_project_fire_2d>" "$<TARGET_FILE:cubey_project_explosion_2d>")
    add_test(NAME smoke_3d_fields COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke_3d.py" "$<TARGET_FILE:cubey_project_smoke_3d>")
    set_tests_properties(gas_2d_fields smoke_3d_fields PROPERTIES TIMEOUT 240 SKIP_RETURN_CODE 77 LABELS "headless;gpu")
endif()

add_subdirectory(fluid_25d)
add_subdirectory(smoke_2d)
add_subdirectory(water_2d)
add_subdirectory(water_3d)

set(CUBEY_PYRO_3D_SOURCES
    ../sim/pyro_3d/pyro_3d_app.cpp
    ../sim/pyro_3d/pyro_3d_commands.cpp
    ../sim/pyro_3d/pyro_3d_gpu_resources.cpp
    ../sim/pyro_3d/pyro_3d_sources.cpp
)

cubey_terrain_backdrop_shader_sources(CUBEY_PYRO_3D_TERRAIN_SHADERS)
cubey_terrain_backdrop_shader_depends(CUBEY_PYRO_3D_TERRAIN_SHADER_DEPENDS)

set(CUBEY_PYRO_3D_SHADER_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_brick_traversal.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_domain.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_flow_stencil.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_simulation.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_studio.glsl"
    "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d/shaders/pyro_3d_transport.glsl"
)

set(CUBEY_PYRO_3D_SHADERS
    ../sim/pyro_3d/shaders/pyro_3d.vert
    ../sim/pyro_3d/shaders/pyro_3d_raymarch.frag
    ../../../shaders/cubey/atmosphere/atmosphere.vert
    ../../../shaders/cubey/atmosphere/atmosphere.frag
    ../../../shaders/cubey/sky/celestial_body.vert
    ../../../shaders/cubey/sky/celestial_body.frag
    ${CUBEY_PYRO_3D_TERRAIN_SHADERS}
    ../sim/pyro_3d/shaders/pyro_3d_occupancy.comp
    ../sim/pyro_3d/shaders/pyro_3d_advect_coarse.comp
    ../sim/pyro_3d/shaders/pyro_3d_advect_correct_coarse.comp
    ../sim/pyro_3d/shaders/pyro_3d_reset.comp
    ../sim/pyro_3d/shaders/pyro_3d_advect.comp
    ../sim/pyro_3d/shaders/pyro_3d_advect_correct.comp
    ../sim/pyro_3d/shaders/pyro_3d_combust.comp
    ../sim/pyro_3d/shaders/pyro_3d_divergence.comp
    ../sim/pyro_3d/shaders/pyro_3d_pressure.comp
    ../sim/pyro_3d/shaders/pyro_3d_projection.comp
    ../sim/pyro_3d/shaders/pyro_3d_shadow.comp
)

add_subdirectory(fire_3d)
add_subdirectory(explosion_3d)

if (BUILD_TESTING)
    add_executable(cubey_project_pyro_3d_tests
        sim/pyro_3d/pyro_3d_sources.cpp
        sim/pyro_3d/pyro_3d_config_tests.cpp
    )
    target_include_directories(
        cubey_project_pyro_3d_tests
        PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d"
    )
    target_compile_definitions(cubey_project_pyro_3d_tests
        PRIVATE
            CUBEY_PYRO_3D_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/sim/pyro_3d"
    )
    target_link_libraries(
        cubey_project_pyro_3d_tests
        PRIVATE
            cubey::cubey
            cubey::host
            cubey_project_options
            cubey_project_warnings
    )
    add_test(NAME pyro_3d_config_tests COMMAND cubey_project_pyro_3d_tests)
    add_test(NAME pyro_3d_backdrops COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/pyro_3d_backdrops.py"
        "$<TARGET_FILE:cubey_project_fire_3d>" "$<TARGET_FILE:cubey_project_explosion_3d>")
    set_tests_properties(pyro_3d_backdrops PROPERTIES TIMEOUT 240 SKIP_RETURN_CODE 77 LABELS "headless;gpu")
endif()

if (BUILD_TESTING)
    add_subdirectory(tests)
endif()
