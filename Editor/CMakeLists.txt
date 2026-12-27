add_executable(BoronEditor
    main.cpp
    BoronEngine.rc
    Gui/MakeGui.cpp
    Gui/Style.h
    Gui/Style.cpp
    Camera/CameraControl.cpp
    Gui/Image2d.h
    Gui/Image2d.cpp
    Camera/ControllerControls.h
    Camera/ControllerControls.cpp
    EditorEngine.h
    EditorEngine.cpp
)

target_include_directories(BoronEditor PRIVATE Editor Editor/Camera)
target_link_libraries(BoronEditor PRIVATE BoronCore)
target_compile_definitions(BoronEditor PRIVATE BGE_EDITOR)

if(MSVC)
    target_compile_options(BoronEditor PRIVATE /W4)
    set(CMAKE_VS_NO_COMPILE_BATCHING ON)
else()
    target_compile_options(BoronEditor PRIVATE -Wall -Wextra)
endif()

if(WIN32)
    target_link_options(BoronEditor PRIVATE "/SUBSYSTEM:CONSOLE")

    add_custom_command(TARGET BoronEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:BoronEditor>
            $<TARGET_FILE_DIR:BoronEditor>
        COMMAND_EXPAND_LISTS
    )

    if(BORON_USE_DISCORD AND DISCORD_SDK_FOUND)
        add_custom_command(TARGET BoronEditor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${DISCORD_SHARED_LIB}"
                $<TARGET_FILE_DIR:BoronEditor>
        )
    endif()
endif()

# Shaders
set(SHADER_FILES VertexShader.hlsl PixelShader.hlsl PixelShaderTexture.hlsl)
set(SHADER_TYPES vs_5_0 ps_5_0 ps_5_0)

foreach(shader_file IN LISTS SHADER_FILES)
    set(source_file "${CMAKE_SOURCE_DIR}/Core/Shaders/${shader_file}")
    add_custom_command(TARGET BoronEditor POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${source_file}"
            $<TARGET_FILE_DIR:BoronEditor>
        COMMENT "Copying ${shader_file}"
    )
endforeach()

if(WIN32)
    foreach(shader_file shader_type IN ZIP_LISTS SHADER_FILES SHADER_TYPES)
        get_filename_component(shader_name ${shader_file} NAME_WE)
        set(input_file "${CMAKE_SOURCE_DIR}/Core/Shaders/${shader_file}")
        set(output_file "${CMAKE_CURRENT_BINARY_DIR}/${shader_name}.cso")

        add_custom_command(
            OUTPUT "${output_file}"
            COMMAND fxc.exe /T ${shader_type} /E main /Fo "${output_file}" "${input_file}"
            DEPENDS "${input_file}"
            COMMENT "Compiling ${shader_file} -> ${shader_name}.cso"
        )
        list(APPEND GENERATED_SHADERS "${output_file}")

        add_custom_command(TARGET BoronEditor POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${output_file}"
                $<TARGET_FILE_DIR:BoronEditor>
            COMMENT "Copying ${shader_name}.cso"
        )
    endforeach()

    if(GENERATED_SHADERS)
        add_custom_target(CompileShaders DEPENDS ${GENERATED_SHADERS})
        add_dependencies(BoronEditor CompileShaders)
    endif()
endif()
