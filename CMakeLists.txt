cmake_minimum_required(VERSION 3.31)
cmake_policy(SET CMP0175 NEW)
project(BoronEngine)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<CONFIG:Debug,RelWithDebInfo>,ProgramDatabase,Embedded>")

    add_compile_options($<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:/Zi>)
    add_compile_options($<$<CONFIG:Debug>:/Od>)
    add_compile_options($<$<CONFIG:Debug>:/RTC1>)

    add_link_options($<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:/DEBUG:FULL>)
endif()

find_package(Vulkan REQUIRED)

if(NOT Vulkan_FOUND)
    message(FATAL_ERROR "Vulkan SDK not found.\nInstall it from https://vulkan.lunarg.com/")
endif()

message(STATUS "Using Vulkan SDK at: ${Vulkan_INCLUDE_DIRS}")

#Fetch
include(FetchContent)

#GLFW
FetchContent_Declare(
    glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG 3.4
)

#BoronMathLibrary
FetchContent_Declare(
    BoronMathLibrary
    GIT_REPOSITORY https://github.com/Kahviz/BoronMathLibrary
    GIT_TAG 0.07
)

#Assimp
FetchContent_Declare(
    assimp
    GIT_REPOSITORY https://github.com/assimp/assimp.git
    GIT_TAG v5.4.3
)

#SDL3
FetchContent_Declare(
    SDL3
    GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
    GIT_TAG release-3.2.16
)

#ImGui
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG docking
)

FetchContent_Declare(
    enet
    GIT_REPOSITORY https://github.com/lsalzman/enet.git
    GIT_TAG v1.3.18
)

#GLFW
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)

# ASSIMP
set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
set(ASSIMP_NO_EXPORT ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)

#SDL3
set(SDL_SHARED ON CACHE BOOL "" FORCE)
set(SDL_STATIC OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)
FetchContent_MakeAvailable(BoronMathLibrary)
FetchContent_MakeAvailable(enet)

#cmake --build out/build/clang --config Debug --parallel
if(TARGET assimp AND CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    target_compile_options(assimp PRIVATE
        -Wno-error=padded
        -Wno-error=switch-default
        -Wno-error=unsafe-buffer-usage
    )
endif()

FetchContent_MakeAvailable(assimp)
FetchContent_MakeAvailable(SDL3)
FetchContent_MakeAvailable(imgui)

option(BORON_USE_DISCORD "Enable Discord integration" ON)

if(BORON_USE_DISCORD)
    add_compile_definitions(BORON_USE_DISCORD=1)
else()
    add_compile_definitions(BORON_USE_DISCORD=0)
endif()

if(WIN32 AND BORON_USE_DISCORD)
    set(DISCORD_SDK_ROOT "${CMAKE_SOURCE_DIR}/lib/discord_social_sdk")
    set(DISCORD_SDK_INCLUDE_DIR "${DISCORD_SDK_ROOT}/include")
    set(DISCORD_SDK_LIB_DIR "${DISCORD_SDK_ROOT}/lib/release")
    set(DISCORD_SDK_BIN_DIR "${DISCORD_SDK_ROOT}/bin/release")
    set(DISCORD_LIB_PATH "${DISCORD_SDK_LIB_DIR}/discord_partner_sdk.lib")
    set(DISCORD_SHARED_LIB "${DISCORD_SDK_BIN_DIR}/discord_partner_sdk.dll")

    if(EXISTS "${DISCORD_SDK_INCLUDE_DIR}/discordpp.h" AND 
       EXISTS "${DISCORD_LIB_PATH}" AND 
       EXISTS "${DISCORD_SHARED_LIB}")
        set(DISCORD_SDK_FOUND TRUE)
        message(STATUS "Discord SDK found")
    else()
        set(DISCORD_SDK_FOUND FALSE)
        message(WARNING "Discord SDK not foundm, building without Discord support")
    endif()
else()
    set(DISCORD_SDK_FOUND FALSE)
endif()

add_definitions(
    -DPROJECT_DIR="${CMAKE_SOURCE_DIR}/"
)

add_executable(BoronEngine
    main.cpp
    BoronGameEngine.h

    Core/SetupPaths/MakeFiles.cpp

    Core/Variables/GLOBALS.cpp

    Core/Runtime/Engine.cpp

    Core/Window/Window.cpp

    Core/Debugging/Profiler/Profiler.cpp
    Core/Debugging/Functions/BGE_ASSERTS.h
    Core/Multiplatform/BoronPlatform.h

    Core/BoronPhysics/Physics.h
    Core/BoronPhysics/Physics.cpp

    Editor/Gui/MakeGui.cpp
    Editor/Gui/Style.h
    Editor/Gui/Style.cpp

    Core/Camera/Camera.cpp
    Editor/Camera/CameraControl.cpp

    "Core/Graphics/GraphicsAPI.h"

    Core/Graphics/Texture/Texture.h
    Core/Graphics/Texture/Texture.cpp

    Core/Graphics/Vulkan/VulkanRender.cpp

    Core/Misc/Saving/SaveProject.h
    Core/Misc/Saving/SaveProject.cpp

    Core/Misc/DiscordPresence/DiscordPresence.h
    Core/Misc/DiscordPresence/DiscordPresence.cpp

    Core/Misc/Controller/Controller.cpp
    

    Core/Variables/Enums.h

    Editor/Gui/Image2d.h
    Editor/Gui/Image2d.cpp

    Core/Graphics/GraphicsSettings.h

    Core/Input/Keyboard/Keyboard.h
    Core/Input/Keyboard/Keyboard.cpp

    Core/Input/Mouse/Mouse.h
    Core/Input/Mouse/Mouse.cpp

    Core/Debugging/Console/Console.h
    Core/Debugging/Console/Console.cpp

    #ECS
    Core/Instances/ECS/Components.h
    Core/Instances/ECS/ECS.h
    Core/Instances/ECS/ECS.cpp
    Core/Instances/ECS/Entity.h

    #BoronGui
    Core/Graphics/BoronGui/BoronGui.cpp
    Core/Graphics/BoronGui/Widgets/Frame.cpp

    Core/Graphics/BoronGui/Backends/IBackend.h

    Core/Graphics/BoronGui/Widgets/Widget.cpp

    Core/Graphics/BoronGui/Widgets/Button.cpp
    Core/Graphics/BoronGui/Widgets/Button.h

    Core/Graphics/BoronGui/BoronGuiSettings.h 

    Core/Graphics/BoronGui/Layout/VerticalLayout.h
    Core/Graphics/BoronGui/Layout/VerticalLayout.cpp

    Core/Graphics/BoronGui/Layout/HorizontalLayout.h
    Core/Graphics/BoronGui/Layout/HorizontalLayout.cpp 

    Core/Graphics/BoronGui/GuiTexture/GuiTextureManager.h
    Core/Graphics/BoronGui/GuiTexture/GuiTextureManager.cpp

    Core/Graphics/BoronGui/Font/Font.h 
    Core/Graphics/BoronGui/Font/Font.cpp

    Core/Graphics/BoronGui/Font/TextLayout/TextLayout.h 
    Core/Graphics/BoronGui/Font/TextLayout/TextLayout.cpp

    Core/Graphics/BoronGui/Widgets/Text.h
    Core/Graphics/BoronGui/Widgets/Text.cpp

    Core/Graphics/BoronGui/Font/IFontLoader.h
    Core/Graphics/BoronGui/Font/IFontLoader.cpp

    Core/Graphics/BoronGui/Font/FontVertex.h

    Core/Graphics/BoronGui/Font/IFontRenderer.h
    Core/Graphics/BoronGui/Font/IFontRenderer.cpp

    #Structs
    Core/Graphics/BoronGui/Structs/FontLoadingStruct.h
    Core/Graphics/BoronGui/Structs/FontDrawingStruct.h
    Core/Graphics/BoronGui/Structs/PerFrameStruct.h
    Core/Graphics/BoronGui/Structs/BoronGuiNeedsStruct.h

    #Backends
    Core/Graphics/BoronGui/Backends/BoronGui_implVulkan.h
    Core/Graphics/BoronGui/Backends/BoronGui_implVulkan.cpp
    Core/Graphics/BoronGui/Backends/FontRendererVulkan.h
    Core/Graphics/BoronGui/Backends/FontRendererVulkan.cpp
    Core/Graphics/BoronGui/Backends/FontLoaderVulkan.h
    Core/Graphics/BoronGui/Backends/FontLoaderVulkan.cpp

    #Backend includers
     
    Core/Graphics/Dx11/DX11.h

    #Vulkan
    Core/Vulkan/VulkanBuffer/VulkanBuffer.h
    Core/Vulkan/VulkanBuffer/VulkanBuffer.cpp
    Core/Instances/Instances/Mesh/Vulkan/MeshVulkan.cpp

    Core/Graphics/Vulkan/VulkanDevice/VulkanDevice.h
    Core/Graphics/Vulkan/VulkanDevice/VulkanDevice.cpp

    Core/Graphics/Vulkan/VulkanInstance/VulkanInstance.h
    Core/Graphics/Vulkan/VulkanInstance/VulkanInstance.cpp

    Core/Graphics/Vulkan/VulkanSwapchain/VulkanSwapchain.h
    Core/Graphics/Vulkan/VulkanSwapchain/VulkanSwapchain.cpp

    Core/Graphics/Vulkan/VulkanCommandBuffer/VulkanCommandBuffer.h
    Core/Graphics/Vulkan/VulkanCommandBuffer/VulkanCommandBuffer.cpp

    Core/Graphics/Vulkan/VulkanPipeline/VulkanPipeline.h
    Core/Graphics/Vulkan/VulkanPipeline/VulkanPipeline.cpp

    Core/Graphics/Vulkan/ScoreCounter.h
    Core/Graphics/Vulkan/ScoreCounter.cpp    
    
    #Helpers
    Core/Vulkan/VulkanHelpers.h
    Core/Vulkan/Helpers/Multisampling.h

    #Graphics
    Core/Graphics/RenderFactory.h
    Core/Graphics/RenderFactory.cpp

    Core/Frustrum/Frustrum.h
    Core/Frustrum/Frustrum.cpp

    #Icon
    BoronEngine.rc

    #Unsorted
    Core/Instances/Instances/Mesh/Mesh.cpp

    Core/BoronPhysics/Volume/Volume.h

    Core/BoronPhysics/Volume/SphereVolume.h
    Core/BoronPhysics/Volume/SphereVolume.cpp

    Core/BoronPhysics/Volume/CubeVolume.h
    Core/BoronPhysics/Volume/CubeVolume.cpp

    Core/Formats/UTF-8.h

    "Core/Multiplatform/FolderSelect.h" 
    "Core/Graphics/BoronGui/Widgets/TextFrame.h" 
    "Core/Graphics/BoronGui/Widgets/TextFrame.cpp" 
    "Core/Misc/Controller/ControllerControls.h"
    "Core/Misc/Controller/ControllerControls.cpp"
    "Core/Graphics/BoronGui/Widgets/InputFrame.h"
    "Core/Graphics/BoronGui/Widgets/InputFrame.cpp"
    "Core/Misc/Timer/Timer.h" 
    "Core/Misc/Timer/Timer.cpp"
      "Core/Graphics/GraphicsTypes.h" "Core/Graphics/BoronGui/BoronGuiTypes.h" "Core/Types/BoronTypes.h")

if(WIN32)
    target_sources(BoronEngine PRIVATE        
        Core/Graphics/Dx11/Dx11Renderer.h
        Core/Graphics/Dx11/Dx11Renderer.cpp

        Core/Instances/Instances/Mesh/DX11/MeshDX11.h
        Core/Instances/Instances/Mesh/DX11/MeshDX11.cpp

        Core/Graphics/BoronGui/Backends/BoronGui_implDX11.h
        Core/Graphics/BoronGui/Backends/BoronGui_implDX11.cpp

        Core/Graphics/BoronGui/Backends/FontLoaderDX11.h
        Core/Graphics/BoronGui/Backends/FontLoaderDX11.cpp 

        Core/Graphics/BoronGui/Backends/FontRendererDX11.h
        Core/Graphics/BoronGui/Backends/FontRendererDX11.cpp

        Core/Graphics/Dx11/TextureDX11.h
        Core/Graphics/Dx11/TextureDX11.cpp

    )
endif()

if(MSVC)
    target_compile_options(BoronEngine PRIVATE /W4)
else()
    target_compile_options(BoronEngine PRIVATE -Wall -Wextra)
endif()

#Include Directories
target_include_directories(BoronEngine PRIVATE
    include
    Core
    Editor/
    ../Editor/
    Core/Debugging/
    Core/Misc/
    Core/Multiplatform/
    Core/Types/
    #Assimp
    ${assimp_SOURCE_DIR}/include
    ${assimp_BINARY_DIR}/include

    #Discord
    ${DISCORD_SDK_INCLUDE_DIR}

    #Enet
    "${enet_SOURCE_DIR}/include"

    #Engine
    Core/Instances/Instances/
    Core/Instances/ECS/
    Core/Instances/
    Core/Variables/
    Core/Debugging/Functions/

    Core/Graphics
    Core/Graphics/Texture/
    Core/Graphics/Dx11/
    Core/Graphics/Vulkan/

    Editor/Camera/
    Core/Services/

    Core/Input/

    #Vulkan
    ${Vulkan_INCLUDE_DIRS}

    #BoronMathLibrary
    ${boronmathlibrary_SOURCE_DIR}

    #Vulkan
    Core/Vulkan/VulkanBuffer/
    Core/Vulkan/Helpers/

    #Borongui
    Core/Graphics/BoronGui/
    Core/Graphics/BoronGui/Font/
    Core/Graphics/BoronGui/Structs/
)

set(IMGUI_SOURCES
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_vulkan.cpp
)

if (WIN32)
    list(APPEND IMGUI_SOURCES
        ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
        ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
    )
endif()
add_library(imgui STATIC
    ${IMGUI_SOURCES}
)

target_include_directories(imgui PUBLIC
    ${enet_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    lib/stb_truetype
)
target_link_libraries(imgui PUBLIC
    enet
    glfw
    Vulkan::Vulkan
)

#Link
if(WIN32)
    target_link_libraries(BoronEngine PRIVATE
        assimp
        Vulkan::Vulkan
        glfw
        SDL3::SDL3
        imgui
        ws2_32
        winmm
    )
    
    if(BORON_USE_DISCORD)
        target_link_libraries(BoronEngine PRIVATE
            "${DISCORD_LIB_PATH}"
        )
    endif()
else()
    target_link_libraries(BoronEngine PRIVATE
        assimp
        Vulkan::Vulkan
        glfw
        SDL3::SDL3
        imgui
    )
endif()

if(WIN32)
    add_custom_command(
        TARGET BoronEngine
        POST_BUILD

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_RUNTIME_DLLS:BoronEngine>
            $<TARGET_FILE_DIR:BoronEngine>

        COMMAND_EXPAND_LISTS
    )

    if(BORON_USE_DISCORD)
        add_custom_command(
            TARGET BoronEngine
            POST_BUILD

            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${DISCORD_SHARED_LIB}"
                $<TARGET_FILE_DIR:BoronEngine>
        )
    endif()
endif()

if(WIN32)
    target_link_options(BoronEngine PRIVATE "/SUBSYSTEM:CONSOLE")
endif()

#Shaders
set(SHADER_FILES
    VertexShader.hlsl
    PixelShader.hlsl
    PixelShaderTexture.hlsl
)

set(SHADER_TYPES
    vs_5_0
    ps_5_0
    ps_5_0
)

#Copy HLSL files only if they exist
if(SHADER_FILES)
    foreach(shader_file ${SHADER_FILES})

        set(source_file "${CMAKE_SOURCE_DIR}/Core/Shaders/${shader_file}")

        add_custom_command(TARGET BoronEngine POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy
            ${source_file}
            $<TARGET_FILE_DIR:BoronEngine>
            COMMENT "Copying ${shader_file}"
        )

    endforeach()

    #Compile shaders
    if(WIN32)
        list(LENGTH SHADER_FILES SHADER_COUNT)

        foreach(index RANGE ${SHADER_COUNT})

            math(EXPR current_index "${index} - 1")

            if(current_index GREATER -1 AND current_index LESS ${SHADER_COUNT})

                list(GET SHADER_FILES ${current_index} shader_file)
                list(GET SHADER_TYPES ${current_index} shader_type)

                string(REPLACE ".hlsl" "" shader_name ${shader_file})

                set(output_file "${CMAKE_CURRENT_BINARY_DIR}/${shader_name}.cso")
                set(input_file "${CMAKE_SOURCE_DIR}/Core/Shaders/${shader_file}")

                add_custom_command(
                    OUTPUT ${output_file}

                    COMMAND ${CMAKE_COMMAND} -E remove -f ${output_file}

                    COMMAND fxc.exe
                        /T ${shader_type}
                        /E main
                        /Fo "${output_file}"
                        "${input_file}"

                    DEPENDS ${input_file}

                    COMMENT "Compiling ${shader_file} -> ${shader_name}.cso"
                )

                list(APPEND GENERATED_SHADERS ${output_file})

                add_custom_command(TARGET BoronEngine POST_BUILD
                    COMMAND ${CMAKE_COMMAND} -E copy
                    ${output_file}
                    $<TARGET_FILE_DIR:BoronEngine>
                    COMMENT "Copying ${shader_name}.cso"
                )

            endif()

        endforeach()

        if(GENERATED_SHADERS)
            add_custom_target(CompileShaders DEPENDS ${GENERATED_SHADERS})
            add_dependencies(BoronEngine CompileShaders)
        endif()

    endif()
endif()

if(MSVC)
    set(CMAKE_VS_NO_COMPILE_BATCHING ON)
endif()

target_compile_definitions(BoronEngine PRIVATE
    BORONGUI_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Core/Graphics/BoronGui/Shaders"
)