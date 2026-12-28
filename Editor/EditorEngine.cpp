#include "EditorEngine.h"

#include <imgui_impl_vulkan.h>
#include <imgui_impl_glfw.h>
#include <imgui.h>

#include "BoronGuiNeedsStruct.h"
#include "VulkanRender.h"
#include "BoronPlatform.h"

#ifdef BGE_WIN 
#include "Dx11Renderer.h"
#endif

#include "BoronGui.h"
#include "Controller/Controller.h"
#include "DiscordPresence/DiscordPresence.h"
#include "Saving/SaveProject.h"
#include "Components.h"
#include "thread"
#include "Keyboard/Keyboard.h"
#include "Mouse/Mouse.h"
#include "Camera/ControllerControls.h"
#include "Camera/CameraControl.h"

EditorEngine::EditorEngine() : IEngine(1280, 800, "BoronEngine v. " + std::format("{:.2f}", BGE_VERSION) + " - Editor") {
    ControllerEffects::Init();
    Keyboard::Init(m_window.getWindow());
    ControllerEffects::RumbleEffect(5, 1);

    m_layerStack.pushLayer(std::move(m_guiLayer));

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

    DiscordPresence::Init();
    m_ecs.Init(&m_componentManager);

    fs::path fontPath = fonts / "RobotoFont.ttf";

    if (!m_imGuiInited) {
        std::cout << "ImGui version: " << IMGUI_VERSION << std::endl;
        IMGUI_CHECKVERSION();

        ImGuiContext* context = ImGui::CreateContext();

        ImGui::SetCurrentContext(context);

        ImGui::StyleColorsDark();

        GLFWwindow* glfwWindow = m_window.getWindow();

        if (!ImGui_ImplGlfw_InitForOther(glfwWindow, true)) {
            CreateError("Failed to initialize ImGui GLFW backend");
        }

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(m_window.getGraphics().get());

            ID3D11Device* device = dx11->getDevice();
            ID3D11DeviceContext* contextDX11 = dx11->getContext();

            if (!ImGui_ImplDX11_Init(device, contextDX11)) {
                CreateError("Failed to initialize ImGui DX11 backend");
            }
            else {
                m_imGuiInited = true;
            }
        }
    #endif

        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

            VkRenderPass renderPass = vulkan->getRenderPass();

            if (vulkan) {
                VkRenderPass renderPass = vulkan->getRenderPass();
            }

            if (renderPass == VK_NULL_HANDLE) {
                CreateError("Render pass is nullptr!");
            }

            ImGui_ImplVulkan_InitInfo init_info{};

            init_info.ApiVersion = VK_API_VERSION_1_2;
            init_info.Instance = vulkan->getInstance();
            init_info.PhysicalDevice = vulkan->getPhysicalDevice();
            init_info.Device = vulkan->getDevice();
            init_info.QueueFamily = vulkan->getGraphicsFamilyIndex();
            init_info.Queue = vulkan->getGraphicsQueue();
            init_info.DescriptorPool = vulkan->getImGuiPool();
            init_info.MinImageCount = 2;
            init_info.ImageCount = static_cast<uint32_t>(vulkan->getSwapChainImageViews().size());
            init_info.PipelineCache = VK_NULL_HANDLE;

            init_info.PipelineInfoMain.RenderPass = renderPass;
            init_info.PipelineInfoMain.Subpass = 0;

            init_info.PipelineInfoForViewports = init_info.PipelineInfoMain;
            init_info.UseDynamicRendering = false;
            init_info.Allocator = nullptr;
            init_info.CheckVkResultFn = [](VkResult err) {
                BGE_ASSERT_VKRESULT(err, "Init info error");
                };

            if (!ImGui_ImplVulkan_Init(&init_info)) {
                CreateError("Failed to initialize ImGui Vulkan backend");
            }

            m_imGuiInited = true;

            m_window.getGraphics()->InitViewport();
        }

        ImGuiIO& io = ImGui::GetIO();
        ImFont* font = io.Fonts->AddFontFromFileTTF(fontPath.string().c_str(), 16.0f);

        if (font == nullptr) {
            CreateError("Could not load font, using default font");
            io.Fonts->AddFontDefault();
        }

        CreateSuccess("ImGui initialized successfully!");

        m_window.SetWindowIcon(m_window.getWindow());
        ImGuiIO& IO = ImGui::GetIO();
        IO.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        IO.ConfigFlags |= ImGuiConfigFlags_DpiEnableScaleFonts;
    }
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

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

        meshStruct.device.vkDevice = vulkan->getDevice();
        meshStruct.physicalDevice = vulkan->getPhysicalDevice();
        meshStruct.commandPool = vulkan->getCommandPool();
        meshStruct.graphicsQueue = vulkan->getGraphicsQueue();
    }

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

        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            textureComp.texture->LoadVK(fullPath, *m_window.getGraphics().get());
        }
#ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            textureComp.texture->Load(fullPath, *m_window.getGraphics().get());
        }
#endif

        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            m_window.getGraphics()->UpdateDescriptorSets(ecs);
        }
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
    BoronGui::Destroy();
    ControllerEffects::Shutdown();

    if (m_imGuiInited) {
    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            ImGui_ImplDX11_Shutdown();
        }
    #endif

        m_ecs.Each<TextureComponent>(
            [&](EntityECS entity, TextureComponent& textureComponent) {
                if (textureComponent.texture == nullptr) {
                    return;
                }

            #if VULKAN == 1
                VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

                if (textureComponent.texture->IsLoaded()) {
                    textureComponent.texture->Cleanup(vulkan->getDevice());
                }
            #endif

                delete textureComponent.texture;
                textureComponent.texture = nullptr;
            }
        );

        m_window.getGraphics()->CleanUp();

        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        m_imGuiInited = false;
    }
}

int EditorEngine::EngineRun() {
    GLFWwindow* glfwWND = m_window.getWindow();

    using clock = std::chrono::high_resolution_clock;
    ImGuiIO& IO = ImGui::GetIO();
    
    auto lastFrameTime = clock::now();

    Borongui::BoronGuiNeedsStruct boronGuiNeeds{};

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

        boronGuiNeeds.vulkan.commandPool = vulkan->getCommandPool();
        boronGuiNeeds.vulkan.graphicsQueue = vulkan->getGraphicsQueue();
        boronGuiNeeds.vulkan.physicalDevice = vulkan->getPhysicalDevice();
        boronGuiNeeds.vulkan.swapchainExtent = vulkan->getSwapchainExtent();
        boronGuiNeeds.device.vkDevice = vulkan->getDevice();
        boronGuiNeeds.vulkan.renderPass = vulkan->getRenderPass();
    }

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

static void ImGui_Impl_NewFrame() {
#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        ImGui_ImplDX11_NewFrame();
    }
#endif
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        ImGui_ImplVulkan_NewFrame();
    }


    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}


void EditorEngine::EngineDoFrame(const float& p_deltatime) {
    DiscordPresence::Update();
    ControllerEffects::Update();
    CameraControl::MakeCameraControls(m_window, p_deltatime);
    Mouse::updateMouse(&m_window);

    ControllerControls::update(m_window.getGraphics()->getCamera(), p_deltatime);

    for (BoronCore::ILayer& layer : m_layerStack) {
        layer.onUpdate(p_deltatime);
    }

    if (m_imGuiInited) {
        ImGui_Impl_NewFrame();
    }

    bool ctrlPressed = Keyboard::isHeld(BoronCore::Enums::Keys::LeftCtrl);
    bool RctrlPressed = Keyboard::isHeld(BoronCore::Enums::Keys::RightCtrl);

    static int cubes = 0;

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

        #if VULKAN == 1
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window.getGraphics().get());

            vulkan->UpdateDescriptorSets(m_ecs);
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

    if (m_inProject && m_imGuiInited) {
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

    if (m_imGuiInited) {
        renderer.setRenderTargetToBackBuffer();

        ImGui::Render();

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        }
    #endif
    }

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        m_window.getGraphics()->DrawFrame(p_deltatime, m_ecs);
    }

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
