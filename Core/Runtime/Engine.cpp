#include "Engine.h"

//Borongui
#include "BoronGui.h"
#include "Widgets/Text.h"

#include <stdexcept>
#include <chrono>
#include <iostream>
#include <thread>
#include <random>

#include <GLFW/glfw3native.h>
#include <backends/imgui_impl_glfw.h>

#include "GLOBALS.h"
#include "Camera/CameraControl.h"
#include "BGE_ASSERTS.h"

#ifdef BGE_WIN
    #define GLFW_EXPOSE_NATIVE_WIN32
#endif

#include "backends/BoronGui_implVulkan.h"

#include "Components.h"
#include "Texture.h"

#include "BoronPlatform.h"

#include "Misc/Controller/ControllerControls.h"
#include "Controller.h"

#ifdef BGE_WIN
#include <imgui_impl_dx11.h>
#include "Dx11Renderer.h"
#endif

#include <imgui_impl_vulkan.h>
#include "VulkanRender.h"

Engine::Engine()
    : window(1280, 800, "BoronEngine v. " + std::format("{:.2f}", BGE_VERSION)) //2 decimals
{
    ControllerEffects::Init();
    ControllerEffects::RumbleEffect(5, 1);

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

    dcPresence.Init();
    m_ecs.Init(&m_componentManager);

    fs::path fontPath = fonts / "RobotoFont.ttf";

    if (!ImGuiInited) {
        std::cout << "ImGui version: " << IMGUI_VERSION << std::endl;
        IMGUI_CHECKVERSION();

        ImGuiContext* context = ImGui::CreateContext();

        ImGui::SetCurrentContext(context);

        ImGui::StyleColorsDark();

        GLFWwindow* glfwWindow = window.getWindow();

        if (!ImGui_ImplGlfw_InitForOther(glfwWindow, true)) {
            CreateError("Failed to initialize ImGui GLFW backend");
        }

        #ifdef BGE_WIN
            if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
                Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(window.getGraphics().get());

                ID3D11Device* device = dx11->getDevice();
                ID3D11DeviceContext* contextDX11 = dx11->getContext();

                if (!ImGui_ImplDX11_Init(device, contextDX11)) {
                    CreateError("Failed to initialize ImGui DX11 backend");
                }
                else {
                    ImGuiInited = true;
                }
            }
        #endif
        
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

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

            ImGuiInited = true;

            #if INEDITOR == 1
                window.getGraphics()->InitViewport();
            #endif
        }

        ImGuiIO& io = ImGui::GetIO();
        ImFont* font = io.Fonts->AddFontFromFileTTF(fontPath.string().c_str(), 16.0f);

        if (font == nullptr) {
            CreateError("Could not load font, using default font");
            io.Fonts->AddFontDefault();
        }

        CreateSuccess("ImGui initialized successfully!");

        window.SetWindowIcon(window.getWindow());
        ImGuiIO& IO = ImGui::GetIO();
        IO.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        IO.ConfigFlags |= ImGuiConfigFlags_DpiEnableScaleFonts;
    }
}

Engine::~Engine() {
    SaveProject::Save(m_ecs);

    profiler.PrintInformation();

    dcPresence.Destroy();
    BoronGui::Destroy();
    ControllerEffects::Shutdown();

    if (ImGuiInited) {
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
                    VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

                    if (textureComponent.texture->IsLoaded()) {
                        textureComponent.texture->Cleanup(vulkan->getDevice());
                    }
                #endif

                delete textureComponent.texture;
                textureComponent.texture = nullptr;
            }
        );

        window.getGraphics()->CleanUp();

        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        ImGuiInited = false;
    }
}

int Engine::EngineRun() {
    GLFWwindow* glfwWND = window.getWindow();

    using clock = std::chrono::high_resolution_clock;
    ImGuiIO& IO = ImGui::GetIO();

    #if INEDITOR == 0
        InProject = true;
    #endif
    
    auto lastFrameTime = clock::now();

    Borongui::BoronGuiNeedsStruct boronGuiNeeds{};

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

        boronGuiNeeds.vulkan.commandPool = vulkan->getCommandPool();
        boronGuiNeeds.vulkan.graphicsQueue = vulkan->getGraphicsQueue();
        boronGuiNeeds.vulkan.physicalDevice = vulkan->getPhysicalDevice();
        boronGuiNeeds.vulkan.swapchainExtent = vulkan->getSwapchainExtent();
        boronGuiNeeds.device.vkDevice = vulkan->getDevice();
        boronGuiNeeds.vulkan.renderPass = vulkan->getRenderPass();
        std::cout << vulkan->getDevice() << std::endl;
    }

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(window.getGraphics().get());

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
        ControllerEffects::Update();

        auto now = clock::now();

        float deltaTime = std::chrono::duration<float>(now - lastFrameTime).count();

        lastFrameTime = now;

        EngineDoFrame(&window, deltaTime);
    }

    return 0;
}

EntityECS Engine::AddAMesh(ECS& ecs, const fs::path& Path, const std::string& Name,
    BML::Vector3 pos, BML::Vector3 Size, bool Selec, bool LiteralPath, bool UsesTexture
){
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

    instTypeComp.InstanceType = Boron::Enums::InstanceType::Instance;

    editorComp.isVisibleInExplorer = true;
    editorComp.selected = Selec;
    basicComp.Name = Name;

    colorComp.color = BML::Int3(
        static_cast<int>(Color3.x() * 255.0f),
        static_cast<int>(Color3.y() * 255.0f),
        static_cast<int>(Color3.z() * 255.0f)
    );
    Transform transform;
    transform.Size = Size;
    transform.Position = pos;

    transformComp.transform = transform;
    physicsComp.anchored = true;

    MeshStruct meshStruct{};

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

        meshStruct.device.vkDevice = vulkan->getDevice();
        meshStruct.physicalDevice = vulkan->getPhysicalDevice();
        meshStruct.commandPool = vulkan->getCommandPool();
        meshStruct.graphicsQueue = vulkan->getGraphicsQueue();
    }

#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(window.getGraphics().get());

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
            textureComp.texture->LoadVK(fullPath, *window.getGraphics().get());
        }
    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            textureComp.texture->Load(fullPath, *window.getGraphics().get());
        }
    #endif

        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            window.getGraphics()->UpdateDescriptorSets(ecs);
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

void Engine::ScreenResizerDetector(Window* wnd) {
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

static float GetRandomFloat(float min, float max) { //Mathlib
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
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

void Engine::EngineDoFrame(Window* wnd, float deltatime) {
    dcPresence.Update();

    Keyboard::Init(wnd->getWindow());
    Mouse::updateMouse(wnd);

    ControllerControls::update(wnd->getGraphics()->getCamera(), deltatime);

    #if INEDITOR == 1
        if (ImGuiInited) {
            ImGui_Impl_NewFrame();
        }
    #endif

    bool ctrlPressed = Keyboard::isHeld(Boron::Keys::LeftCtrl);
    bool RctrlPressed = Keyboard::isHeld(Boron::Keys::RightCtrl);

    static int cubes = 0;

    if (ctrlPressed && RctrlPressed) {
        static float lowest = FLOAT_HUGE;
        static float highest = 0.0f;

        static double fpsSum = 0.0;
        static long long timesFPScalculated = 0;

        if (deltatime > 0.0f) {
            fpsSum += 1.0 / deltatime;
            timesFPScalculated++;
        }

        float averageFPS = (timesFPScalculated > 0) ? static_cast<float>(fpsSum / timesFPScalculated) : 0.0f;

        if (deltatime < lowest) {
            lowest = deltatime;
        }

        if (deltatime > highest) {
            highest = deltatime;
        }

        ImGui::Text("Current deltaTime: %f", deltatime);
        ImGui::Text("Current FPS: %.1f", 1.0f / deltatime);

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

    IRenderer& renderer = *window.getGraphics().get();

    ScreenResizerDetector(wnd);

    wnd->getGraphics()->setRenderTargetToBackBuffer();
    renderer.ClearBuffer(0.0f, 0.0f, 1.0f);

    if (InProject) {
        if (!Init) {
            CreateSuccess("Initing World");

            BasicInfoComponent basicInfoComp{};

            basicInfoComp.Name = "World";

            InstanceTypeComponent instTypeComp{};

            instTypeComp.InstanceType = Boron::Enums::InstanceType::World;

            EditorSettingsComponent editorComp{};

            editorComp.isVisibleInExplorer = true;
            editorComp.selected = false;

            m_ecs.AddComponent(world, basicInfoComp);
            m_ecs.AddComponent(world, instTypeComp);
            m_ecs.AddComponent(world, editorComp);
            CreateSuccess("Starting loading the project!");

            SaveProject::Load(m_ecs, window, world);

            CreateSuccess("Ended loading the project!");

            #if VULKAN == 1
                VulkanRender* vulkan = dynamic_cast<VulkanRender*>(window.getGraphics().get());

                vulkan->UpdateDescriptorSets(m_ecs);
            #endif

            m_ecs.Each<HierarchyComponent>(
                [&](EntityECS entity, HierarchyComponent& hierarchy)
                {
                    if (hierarchy.parent == 0) {
                        hierarchy.parent = world;
                    }
                }
            );

            if (m_ecs.getNumberOfEntities() <= 2) {
                AddAMesh(m_ecs, "Cube.obj", "Cube", { 0,-2,0 }, { 10,1,10 }, false, false, false);
                AddAMesh(m_ecs, "Cube.obj", "Cube2", { 0,2,0 }, { 1,1,1 }, false, false, true);
            }

            wnd->getGraphics()->getCamera().SetPosition(5, 5, 5);
            wnd->getGraphics()->getCamera().SetRotation(-0.615f, -2.356f, 0.0f);
            Init = true;
        }
    }

    #if INEDITOR == 1
        wnd->getGraphics()->setRenderTargetToScene();
        wnd->getGraphics()->ClearSceneBuffer(0.1f, 0.1f, 0.1f);
    #endif

    #if INEDITOR == 1
        if (InProject && ImGuiInited) {
            makeGui.MakeIMGui(
                m_ecs,
                *wnd,
                false,
                this,
                world,
                &renderer
            );

            makeGui.MakeIMViewPort(*wnd);
        }
        else {
            if (makeGui.MakeDashBoard(&renderer)) {
                CreateInfo("Opened a project!");
                InProject = true;
            }
        }

        makeGui.RenderPopUps(deltatime);
    #endif

    //Physics
    std::thread physicsThread([&]() {
        m_ecs.Each<PhysicsComponent>(
            [&](EntityECS entity, PhysicsComponent& physicsComp) {
                if (physicsComp.anchored) {
                    return;
                }

                physics.ApplyPhysics(m_ecs,entity,deltatime);
            }
        );
    });

    physicsThread.join();
    
    if (!ctrlPressed && !g_Typing) {
        camC.MakeCameraControls(*wnd, deltatime);
    }

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        wnd->getGraphics()->DrawFrame(deltatime, m_ecs);
    }

    #if INEDITOR == 1
        if (ImGuiInited) {
            renderer.setRenderTargetToBackBuffer();

            ImGui::Render();

            #if DIRECTX11 == 1
                ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            #endif
        }
    #endif
        
    float fps = 1.0f / deltatime;
    profiler.AddFPS(fps);

    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        wnd->getGraphics()->DrawFrame(deltatime, m_ecs);
    }

    static int updateCounter = 0;
    if (++updateCounter % 2 == 0) {
        m_console.Update();
    }

    renderer.EndFrame();

    BoronGui::EndFrame();
}