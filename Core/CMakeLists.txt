add_library(BoronCore STATIC
    ../BoronGameEngine.h

    SetupPaths/MakeFiles.cpp
    Variables/GLOBALS.cpp
    
    Window/Window.cpp

    Debugging/Profiler/Profiler.cpp
    Debugging/Functions/BGE_ASSERTS.h
    Multiplatform/BoronPlatform.h

    BoronPhysics/Physics.h
    BoronPhysics/Physics.cpp

    Camera/Camera.cpp
    Graphics/GraphicsAPI.h
    Graphics/Texture/Texture.h
    Graphics/Texture/Texture.cpp

    Misc/Saving/SaveProject.h
    Misc/Saving/SaveProject.cpp
    Misc/DiscordPresence/DiscordPresence.h
    Misc/DiscordPresence/DiscordPresence.cpp
    Misc/Controller/Controller.cpp

    Variables/Enums.h
    Graphics/GraphicsSettings.h

    Input/Keyboard/Keyboard.h
    Input/Keyboard/Keyboard.cpp
    Input/Mouse/Mouse.h
    Input/Mouse/Mouse.cpp

    Debugging/Console/Console.h
    Debugging/Console/Console.cpp

    # ECS
    Instances/ECS/Components.h
    Instances/ECS/ECS.h
    Instances/ECS/ECS.cpp
    Instances/ECS/Entity.h

    # BoronGui
    Graphics/BoronGui/BoronGui.cpp
    Graphics/BoronGui/Widgets/Frame.cpp
    Graphics/BoronGui/Backends/IBackend.h
    Graphics/BoronGui/Widgets/Widget.cpp
    Graphics/BoronGui/Widgets/Button.cpp
    Graphics/BoronGui/Widgets/Button.h
    Graphics/BoronGui/BoronGuiSettings.h 
    Graphics/BoronGui/Layout/VerticalLayout.h
    Graphics/BoronGui/Layout/VerticalLayout.cpp
    Graphics/BoronGui/Layout/HorizontalLayout.h
    Graphics/BoronGui/Layout/HorizontalLayout.cpp 
    Graphics/BoronGui/GuiTexture/GuiTextureManager.h
    Graphics/BoronGui/GuiTexture/GuiTextureManager.cpp
    Graphics/BoronGui/Font/Font.h 
    Graphics/BoronGui/Font/Font.cpp
    Graphics/BoronGui/Font/TextLayout/TextLayout.h 
    Graphics/BoronGui/Font/TextLayout/TextLayout.cpp
    Graphics/BoronGui/Widgets/Text.h
    Graphics/BoronGui/Widgets/Text.cpp
    Graphics/BoronGui/Font/IFontLoader.h
    Graphics/BoronGui/Font/IFontLoader.cpp
    Graphics/BoronGui/Font/FontVertex.h
    Graphics/BoronGui/Font/IFontRenderer.h
    Graphics/BoronGui/Font/IFontRenderer.cpp

    # Structs
    Graphics/BoronGui/Structs/FontLoadingStruct.h
    Graphics/BoronGui/Structs/FontDrawingStruct.h
    Graphics/BoronGui/Structs/PerFrameStruct.h
    Graphics/BoronGui/Structs/BoronGuiNeedsStruct.h

    # Helpers & Graphics
    Graphics/RenderFactory.h
    Graphics/RenderFactory.cpp
    Frustrum/Frustrum.h
    Frustrum/Frustrum.cpp

    # Unsorted
    Instances/Instances/Mesh/Mesh.cpp
    BoronPhysics/Volume/Volume.h
    BoronPhysics/Volume/SphereVolume.h
    BoronPhysics/Volume/SphereVolume.cpp
    BoronPhysics/Volume/CubeVolume.h
    BoronPhysics/Volume/CubeVolume.cpp
    Formats/UTF-8.h
    Multiplatform/FolderSelect.h
    Graphics/BoronGui/Widgets/TextFrame.h
    Graphics/BoronGui/Widgets/TextFrame.cpp
    Graphics/BoronGui/Widgets/InputFrame.h
    Graphics/BoronGui/Widgets/InputFrame.cpp
    Misc/Timer/Timer.h
    Misc/Timer/Timer.cpp
    Graphics/GraphicsTypes.h
    Graphics/BoronGui/BoronGuiTypes.h
    Types/BoronTypes.h
    Runtime/IEngine.h
    Runtime/Layer/ILayer.h
    Runtime/Layer/ILayer.cpp
    Runtime/Layer/Layers.h
    Runtime/Layer/Layers.cpp
    Runtime/Event/IEvent.h
    Runtime/Event/IEvent.cpp
    Runtime/Layers/GuiLayer.h
    Runtime/Layers/GuiLayer.cpp
    Graphics/BoronGui/Widgets/CheckBox.h
    Graphics/BoronGui/Widgets/CheckBox.cpp
    Graphics/BoronGui/Demo/BoronGui_demo.h
    Graphics/BoronGui/Demo/BoronGui_demo.cpp
    Graphics/BoronGui/Layout/Layout.h
    Graphics/BoronGui/Layout/Layout.cpp
    Types/BStr8.h
    Types/BStr8.cpp
)

if(Vulkan_FOUND)
    target_sources(BoronCore PRIVATE
        Graphics/Vulkan/VulkanRender.cpp
        Graphics/BoronGui/Backends/BoronGui_implVulkan.h
        Graphics/BoronGui/Backends/BoronGui_implVulkan.cpp
        Graphics/BoronGui/Backends/FontRendererVulkan.h
        Graphics/BoronGui/Backends/FontRendererVulkan.cpp
        Graphics/BoronGui/Backends/FontLoaderVulkan.h
        Graphics/BoronGui/Backends/FontLoaderVulkan.cpp
        Vulkan/VulkanBuffer/VulkanBuffer.h
        Vulkan/VulkanBuffer/VulkanBuffer.cpp
        Instances/Instances/Mesh/Vulkan/MeshVulkan.cpp
        Graphics/Vulkan/VulkanDevice/VulkanDevice.h
        Graphics/Vulkan/VulkanDevice/VulkanDevice.cpp
        Graphics/Vulkan/VulkanInstance/VulkanInstance.h
        Graphics/Vulkan/VulkanInstance/VulkanInstance.cpp
        Graphics/Vulkan/VulkanSwapchain/VulkanSwapchain.h
        Graphics/Vulkan/VulkanSwapchain/VulkanSwapchain.cpp
        Graphics/Vulkan/VulkanCommandBuffer/VulkanCommandBuffer.h
        Graphics/Vulkan/VulkanCommandBuffer/VulkanCommandBuffer.cpp
        Graphics/Vulkan/VulkanPipeline/VulkanPipeline.h
        Graphics/Vulkan/VulkanPipeline/VulkanPipeline.cpp
        Graphics/Vulkan/ScoreCounter.h
        Graphics/Vulkan/ScoreCounter.cpp
        Vulkan/VulkanHelpers.h
        Vulkan/Helpers/Multisampling.h
    )
endif()

if(WIN32)
    target_sources(BoronCore PRIVATE        
        Graphics/Dx11/DX11.h
        Graphics/Dx11/Dx11Renderer.h
        Graphics/Dx11/Dx11Renderer.cpp
        Instances/Instances/Mesh/DX11/MeshDX11.h
        Instances/Instances/Mesh/DX11/MeshDX11.cpp
        Graphics/BoronGui/Backends/BoronGui_implDX11.h
        Graphics/BoronGui/Backends/BoronGui_implDX11.cpp
        Graphics/BoronGui/Backends/FontLoaderDX11.h
        Graphics/BoronGui/Backends/FontLoaderDX11.cpp 
        Graphics/BoronGui/Backends/FontRendererDX11.h
        Graphics/BoronGui/Backends/FontRendererDX11.cpp
        Graphics/Dx11/TextureDX11.h
        Graphics/Dx11/TextureDX11.cpp
    )
endif()

target_include_directories(BoronCore PUBLIC
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}
    Debugging
    Misc
    Multiplatform
    Types
    Instances/Instances
    Instances/ECS
    Instances
    Variables
    Debugging/Functions
    Graphics
    Graphics/Texture
    Graphics/Dx11
    Graphics/Vulkan
    Services
    Input
    Vulkan/VulkanBuffer
    Vulkan/Helpers
    Graphics/BoronGui
    Graphics/BoronGui/Font
    Graphics/BoronGui/Structs
    ${assimp_SOURCE_DIR}/include
    ${assimp_BINARY_DIR}/include
    ${DISCORD_SDK_INCLUDE_DIR}
    ${enet_SOURCE_DIR}/include
    ${boronmathlibrary_SOURCE_DIR}
)

if(Vulkan_FOUND)
    target_include_directories(BoronCore PUBLIC ${Vulkan_INCLUDE_DIRS})
endif()

target_compile_definitions(BoronCore PUBLIC
    PROJECT_DIR="${CMAKE_SOURCE_DIR}/"
    BORONGUI_SHADER_DIR="${CMAKE_CURRENT_SOURCE_DIR}/Graphics/BoronGui/Shaders"
)

target_link_libraries(BoronCore PUBLIC
    assimp
    glfw
    SDL3::SDL3
    imgui
)

if(Vulkan_FOUND)
    target_link_libraries(BoronCore PUBLIC Vulkan::Vulkan)
endif()

if(WIN32)
    target_link_libraries(BoronCore PUBLIC ws2_32 winmm)
    if(BORON_USE_DISCORD)
        target_link_libraries(BoronCore PUBLIC "${DISCORD_LIB_PATH}")
    endif()
endif()

if(MSVC)
    target_compile_options(BoronCore PRIVATE /W4)
else()
    target_compile_options(BoronCore PRIVATE -Wall -Wextra)
endif()
