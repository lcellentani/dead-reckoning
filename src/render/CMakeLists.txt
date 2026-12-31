target_sources(dr_render PRIVATE cell_view.cpp hud_painter.cpp renderer.cpp ship_mesh.cpp surface_mesh.cpp velocity_marker.cpp)
target_link_libraries(dr_render PRIVATE SDL3::SDL3 imgui)
dr_module_tests(render tests/cell_view_test.cpp tests/ship_mesh_test.cpp tests/velocity_marker_test.cpp)

# dxc turns HLSL into DXIL, the bytecode Direct3D 12 takes. It comes with the Windows SDK. See decision 12.
file(GLOB sdk_tools "$ENV{ProgramFiles\(x86\)}/Windows Kits/10/bin/10.*/x64")
list(SORT sdk_tools COMPARE NATURAL ORDER DESCENDING)
find_program(DR_DXC dxc HINTS ${sdk_tools} REQUIRED NO_DEFAULT_PATH)

# Each shader becomes a C array in a generated header, so the .exe needs no shader files next to it.
function(dr_compile_shader source entry profile name)
    set(output ${CMAKE_CURRENT_BINARY_DIR}/shaders/${name}.h)
    add_custom_command(
        OUTPUT ${output}
        COMMAND ${DR_DXC} -nologo -WX -T ${profile} -E ${entry} -Vn ${name} -Fh ${output}
                ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${source}
        DEPENDS shaders/${source}
        COMMENT "Compiling shader ${source}, ${entry}"
        VERBATIM)
    set_property(GLOBAL APPEND PROPERTY dr_shader_headers ${output})
endfunction()

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/shaders)
target_include_directories(dr_render SYSTEM PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
dr_compile_shader(surface.hlsl vertex_main vs_6_0 surface_vertex_shader)
dr_compile_shader(surface.hlsl pixel_main ps_6_0 surface_pixel_shader)

get_property(shader_headers GLOBAL PROPERTY dr_shader_headers)
add_custom_target(dr_shaders DEPENDS ${shader_headers})
add_dependencies(dr_render dr_shaders)
