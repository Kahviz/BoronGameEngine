#include "EditorEngine.h"

#include <thread>

#include <imgui_impl_glfw.h>
#include <imgui.h>

#include "BoronGuiNeedsStruct.h"
#include "BoronPlatform.h"

#ifdef BGE_VULKAN
#include <imgui_impl_vulkan.h>
#include "VulkanRender.h"
#endif

#ifdef BGE_WIN 
#include "Dx11Renderer.h"
#endif

#include "BoronGui.h"
#include "Controller/Controller.h"
#include "DiscordPresence/DiscordPresence.h"
#include "Saving/SaveProject.h"
#include "Components.h"
#include "Keyboard/Keyboard.h"
#include "Mouse/Mouse.h"
#include "Camera/ControllerControls.h"
#include "Camera/CameraControl.h"
#include "Demo/BoronGui_demo.h"

EditorEngine::EditorEngine() : IEngine(1280, 800, "BoronEngine v. " + std::format("{:.2f}", BGE_VERSION) + " - Editor") {
    ControllerEffects::Init();
    Keyboard::Init(m_window.getWindow());
    ControllerEffects::RumbleEffect(5, 1);
    DiscordPresence::Init();

    std::unique_ptr<BoronCore::GuiLayer> guiLayer = std::make_unique<BoronCore::GuiLayer>();

    m_guiLayer = guiLayer.get();
    m_guiLayer->setWindow(m_window);

    m_layerStack.pushLayer(std::move(guiLayer));

    //glwf cursors
    m_horizontalResizeCursor = glfwCreateStandardCursor(GLFW_RESIZE_EW_CURSOR);

#ifdef BGE_WIN
    CreateInfo("Win11 detected!");
#endif

#ifdef BGE_MACOS
    CreateInfo("MacOS detected!");
#endif

#ifdef BGE_LINUX
    CreateInfo("Linux detected!");
#endif

    CreateWarning("========================");
    CreateWarning("BoronEngine Version: " + std::to_string(BGE_VERSION));
    CreateWarning("BoronMathLibrary Version: " + std::to_string(BORONMATHversion));
    CreateWarning("========================");

    m_ecs.Init(&m_componentManager);
}


EntityECS EditorEngine::AddAMesh(ECS& ecs, const fs::path& Path, const std::string& Name,
    BML::Vector3 pos, BML::Vector3 Size, bool Selec, bool LiteralPath, bool UsesTexture
) {
    EntityECS entity = ecs.createEntity();

    BasicInfoComponent basicComp{};
    ColorComponent colorComp{};
    TransformComponent transformComp{};
    PhysicsComponent physicsComp{};
    ObjectComponent objectComp{};
    EditorSettingsComponent editorComp{};
    HierarchyComponent hierarcyComp{};
    TextureComponent textureComp{};
    InstanceTypeComponent instTypeComp{};

    instTypeComp.InstanceType = BoronCore::Enums::InstanceType::Instance;

    editorComp.isVisibleInExplorer = true;
    editorComp.selected = Selec;
    basicComp.Name = Name;

    colorComp.color = BML::Int3(
        static_cast<int>(m_defaultColor.x() * 255.0f),
        static_cast<int>(m_defaultColor.y() * 255.0f),
        static_cast<int>(m_defaultColor.z() * 255.0f)
    );
    Transform transform;
    transform.Size = Size;
    transform.Position = pos;

    transformComp.transform = transform;
    physicsComp.anchored = true;

    MeshStruct meshStruct{};

#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

        meshStruct.device.vkDevice = vulkan->getDevice();
        meshStruct.physicalDevice = vulkan->getPhysicalDevice();
        meshStruct.commandPool = vulkan->getCommandPool();
        meshStruct.graphicsQueue = vulkan->getGraphicsQueue();
    }
#endif
    
#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(m_window.getGraphics().get());

        ID3D11Device* device = dx11->getDevice();

        meshStruct.device.dx11Device = device;
    }
#endif

    if (!LiteralPath) {
        objectComp.OBJmesh = Mesh::Load(assets / Path, meshStruct);
    }
    else {
        objectComp.OBJmesh = Mesh::Load(Path, meshStruct);
    }

    fs::path fullPath = textures / "TestTexture.png";

    if (UsesTexture) {
        textureComp.texture = new Texture();

    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            textureComp.texture->LoadVK(fullPath, *m_window.getGraphics().get());
            m_window.getGraphics()->UpdateDescriptorSets(ecs);
        }
    #endif

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            textureComp.texture->Load(fullPath, *m_window.getGraphics().get());
        }
    #endif
    }

    hierarcyComp.parent = world;

    ecs.AddComponent(entity, basicComp);
    ecs.AddComponent(entity, colorComp);
    ecs.AddComponent(entity, transformComp);
    ecs.AddComponent(entity, physicsComp);
    ecs.AddComponent(entity, objectComp);
    ecs.AddComponent(entity, hierarcyComp);
    ecs.AddComponent(entity, editorComp);
    ecs.AddComponent(entity, instTypeComp);
    ecs.AddComponent(entity, textureComp);

    return entity;
}

void EditorEngine::ScreenResizerDetector(Window* wnd) {
    static int lastWidth = 0, lastHeight = 0;
    glfwGetFramebufferSize(wnd->getWindow(), &screen_width, &screen_height);

    if (screen_width != lastWidth || screen_height != lastHeight) {
        wnd->getGraphics()->ReSizeWindow(screen_width, screen_height, wnd);
        BoronGui::ReSizeViewport({ static_cast<float>(screen_width), static_cast<float>(screen_height) });

        lastWidth = screen_width;
        lastHeight = screen_height;
    }

    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)screen_width, (float)screen_height);

    int window_width, window_height;
    glfwGetWindowSize(wnd->getWindow(), &window_width, &window_height);

    io.DisplayFramebufferScale = ImVec2(window_width > 0 ? (float)screen_width / (float)window_width : 1.0f, window_height > 0 ? (float)screen_height / (float)window_height : 1.0f);
}

EditorEngine::~EditorEngine() {
    SaveProject::Save(m_ecs);

    DiscordPresence::Destroy();
    ControllerEffects::Shutdown();

    m_ecs.Each<TextureComponent>(
        [&](EntityECS entity, TextureComponent& textureComponent) {
            if (textureComponent.texture == nullptr) {
                return;
            }

        #ifdef BGE_VULKAN
            if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
                VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

                if (textureComponent.texture->IsLoaded()) {
                    textureComponent.texture->Cleanup(vulkan->getDevice());
                }
            }
        #endif

            delete textureComponent.texture;
            textureComponent.texture = nullptr;
        }
    );

    BoronGui::Destroy();

    m_window.getGraphics()->CleanUp();

    m_layerStack.popLayer(m_guiLayer);
}

int EditorEngine::EngineRun() {
    GLFWwindow* glfwWND = m_window.getWindow();

    using clock = std::chrono::high_resolution_clock;
    ImGuiIO& IO = ImGui::GetIO();
    
    std::chrono::steady_clock::time_point lastFrameTime = clock::now();

    Borongui::BoronGuiNeedsStruct boronGuiNeeds{};

#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

        boronGuiNeeds.vulkan.commandPool = vulkan->getCommandPool();
        boronGuiNeeds.vulkan.graphicsQueue = vulkan->getGraphicsQueue();
        boronGuiNeeds.vulkan.physicalDevice = vulkan->getPhysicalDevice();
        boronGuiNeeds.vulkan.swapchainExtent = vulkan->getSwapchainExtent();
        boronGuiNeeds.device.vkDevice = vulkan->getDevice();
        boronGuiNeeds.vulkan.renderPass = vulkan->getRenderPass();
    }
#endif

#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(m_window.getGraphics().get());

        boronGuiNeeds.device.dx11Device = dx11->getDevice();
        boronGuiNeeds.dx11.deviceContext = dx11->getContext();
        boronGuiNeeds.dx11.swapChain = dx11->getSwapchain();
    }
#endif

    BoronGui::InitBoronGui(boronGuiNeeds);

    fs::path fontPath = fonts / "RobotoFont.ttf";

    m_boronRobotoFont.Load(fontPath.string());

    while (!glfwWindowShouldClose(glfwWND)) {
        glfwPollEvents();

        std::chrono::steady_clock::time_point now = clock::now();

        const float& deltaTime = std::chrono::duration<float>(now - lastFrameTime).count();

        lastFrameTime = now;

        EngineDoFrame(deltaTime);
    }

    return 1;
}

void EditorEngine::EngineDoFrame(const float& p_deltatime) {
    DiscordPresence::Update();
    ControllerEffects::Update();
    CameraControl::MakeCameraControls(m_window, p_deltatime);
    Mouse::updateMouse(&m_window);

    ControllerControls::update(m_window.getGraphics()->getCamera(), p_deltatime);

    for (const std::unique_ptr<BoronCore::ILayer>& layer : m_layerStack.getLayers()) {
        layer->onRender();
    }

    m_guiLayer->begin();

    bool ctrlPressed = Keyboard::isHeld(BoronCore::Enums::Keys::LeftCtrl);
    bool RctrlPressed = Keyboard::isHeld(BoronCore::Enums::Keys::RightCtrl);

    static int cubes = 0;

    if (ImGui::GetCurrentContext() == nullptr) {
        CreateError("No ImGui context set!");
        return;
    }

    static bool Init = false;

    IRenderer& renderer = *m_window.getGraphics().get();

    ScreenResizerDetector(&m_window);

    m_window.getGraphics()->setRenderTargetToScene();
    renderer.ClearBuffer(0.0f, 0.0f, 1.0f);

    if (m_inProject) {
        if (!Init) {
            CreateSuccess("Initing World");

            BasicInfoComponent basicInfoComp{};

            basicInfoComp.Name = "World";

            InstanceTypeComponent instTypeComp{};

            instTypeComp.InstanceType = BoronCore::Enums::InstanceType::World;

            EditorSettingsComponent editorComp{};

            editorComp.isVisibleInExplorer = true;
            editorComp.selected = false;

            m_ecs.AddComponent(world, basicInfoComp);
            m_ecs.AddComponent(world, instTypeComp);
            m_ecs.AddComponent(world, editorComp);
            CreateSuccess("Starting loading the project!");

            SaveProject::Load(m_ecs, m_window, world);

            CreateSuccess("Ended loading the project!");

        #ifdef BGE_VULKAN
            if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
                VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

                vulkan->UpdateDescriptorSets(m_ecs);
            }
        #endif

            m_ecs.Each<HierarchyComponent>(
                [&](EntityECS entity, HierarchyComponent& hierarchy) {
                    if (hierarchy.parent == 0) {
                        hierarchy.parent = world;
                    }
                }
            );

            if (m_ecs.getNumberOfEntities() <= 2) {
                AddAMesh(m_ecs, "Cube.obj", "Cube", { 0,-2,0 }, { 10,1,10 }, false, false, false);
                AddAMesh(m_ecs, "Cube.obj", "Cube2", { 0,2,0 }, { 1,1,1 }, false, false, true);
            }

            m_window.getGraphics()->getCamera().SetPosition(5, 5, 5);
            m_window.getGraphics()->getCamera().SetRotation(-0.615f, -2.356f, 0.0f);
            Init = true;
        }
    }

    m_window.getGraphics()->setRenderTargetToBackBuffer();
    m_window.getGraphics()->ClearSceneBuffer(0.1f, 0.1f, 0.1f);

    if (ctrlPressed && RctrlPressed) {
        static float lowest = FLOAT_HUGE;
        static float highest = 0.0f;

        static double fpsSum = 0.0;
        static long long timesFPScalculated = 0;

        if (p_deltatime > 0.0f) {
            fpsSum += 1.0 / p_deltatime;
            timesFPScalculated++;
        }

        float averageFPS = (timesFPScalculated > 0) ? static_cast<float>(fpsSum / timesFPScalculated) : 0.0f;

        if (p_deltatime < lowest) {
            lowest = p_deltatime;
        }

        if (p_deltatime > highest) {
            highest = p_deltatime;
        }

        ImGui::Text("Current deltaTime: %f", p_deltatime);
        ImGui::Text("Current FPS: %.1f", 1.0f / p_deltatime);

        ImGui::Text("Lowest deltaTime: %f", lowest);
        ImGui::Text("Highest deltaTime: %f", highest);

        ImGui::Text("Lowest FPS: %.1f", 1.0f / highest);
        ImGui::Text("Highest FPS: %.1f", 1.0f / lowest);

        ImGui::Text("Average FPS: %.1f", averageFPS);
    }

    BoronGui_demo::makeDemo(*m_window.getGraphics());

    if (BoronGui::isFiredResizeWidgetEvent()) {
        glfwSetCursor(m_window.getWindow(), m_horizontalResizeCursor);
    } else {
        glfwSetCursor(m_window.getWindow(), nullptr);
    }

    if (m_inProject) {
        m_makeGui.MakeIMGui(
            m_ecs,
            m_window,
            false,
            this,
            world,
            &renderer
        );

        m_makeGui.MakeIMViewPort(m_window);
    }
    else {
        if (m_makeGui.MakeDashBoard(&renderer)) {
            CreateInfo("Opened a project!");
            m_inProject = true;
        }
    }

    m_makeGui.RenderPopUps(p_deltatime);

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        m_window.getGraphics()->DrawFrame(p_deltatime, m_ecs);
    }

    renderer.setRenderTargetToBackBuffer();

    ImGui::Render();

#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    }
#endif

#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        m_window.getGraphics()->DrawFrame(p_deltatime, m_ecs);
    }
#endif

    static int updateCounter = 0;
    if (++updateCounter % 2 == 0) {
        m_console.update();
    }

    renderer.EndFrame();
    BoronGui::EndFrame();
}

Console& EditorEngine::getConsole() {
    return m_console;
}
