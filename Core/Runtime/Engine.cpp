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

#if VULKAN == 1
    #include "backends/BoronGui_implVulkan.h"
#endif

#include "GraphicsBackends.h"
#include "Components.h"
#include "Texture.h"

#include "Multiplatform/BoronPlatform.h"

Engine::Engine()
    : window(1280, 800, "BoronEngine v. " + std::format("{:.2f}", BGE_VERSION)) //2 decimals
{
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

        #if DIRECTX11 == 1
            ID3D11Device* device = window.getGraphics()->getDevice();
            ID3D11DeviceContext* contextDX11 = window.getGraphics()->getContext();
        #endif

        if (!ImGui_ImplGlfw_InitForOther(glfwWindow, true)) {
            CreateError("Failed to initialize ImGui GLFW backend");
        }

        #if DIRECTX11 == 1 
            if (!ImGui_ImplDX11_Init(device, contextDX11)) {
                CreateError("Failed to initialize ImGui DX11 backend");
            }
            else {
                ImGuiInited = true;
            }
        #endif
#if VULKAN == 1
        VkRenderPass renderPass = window.getGraphics()->getRenderPass();
        if (renderPass == VK_NULL_HANDLE) {
            CreateError("Render pass is nullptr!");
        }

        ImGui_ImplVulkan_InitInfo init_info{};

        init_info.ApiVersion = VK_API_VERSION_1_2;
        init_info.Instance = window.getGraphics()->getInstance();
        init_info.PhysicalDevice = window.getGraphics()->getPhysicalDevice();
        init_info.Device = window.getGraphics()->getDevice();
        init_info.QueueFamily = window.getGraphics()->getGraphicsFamilyIndex();
        init_info.Queue = window.getGraphics()->getGraphicsQueue();
        init_info.DescriptorPool = window.getGraphics()->getImGuiPool();
        init_info.MinImageCount = 2;
        init_info.ImageCount = static_cast<uint32_t>(window.getGraphics()->getSwapChainImageViews().size());
        init_info.PipelineCache = VK_NULL_HANDLE;

        init_info.PipelineInfoMain.RenderPass = renderPass;
        init_info.PipelineInfoMain.Subpass = 0;

        init_info.PipelineInfoForViewports = init_info.PipelineInfoMain;
        init_info.UseDynamicRendering = false;
        init_info.Allocator = nullptr;
        init_info.CheckVkResultFn = [](VkResult err) {
            BGE_ASSERT_VKRESULT(err, "");
        };

        if (!ImGui_ImplVulkan_Init(&init_info)) {
            CreateError("Failed to initialize ImGui Vulkan backend");
        }

        ImGuiInited = true;

        #if INEDITOR == 1
            window.getGraphics()->InitViewport();
        #endif
#endif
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
    
    if (ImGuiInited) {
        #if DIRECTX11 == 1
            ImGui_ImplDX11_Shutdown();
        #endif //Vulkan Does it in CleanUp

        #if VULKAN == 1 //TODO: Make it texture->Cleanup its destructor
            m_ecs.Each<TextureComponent>(
                [&](EntityECS entity, TextureComponent& textureComponent) {
                    if (textureComponent.texture->IsLoaded()) {
                        textureComponent.texture->Cleanup(window.getGraphics()->getDevice());
                    }
                }
            );

            window.getGraphics()->CleanUp();
        #endif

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

    #if VULKAN == 1
        boronGuiNeeds.commandPool = window.getGraphics()->getCommandPool();
        boronGuiNeeds.graphicsQueue = window.getGraphics()->getGraphicsQueue();
        boronGuiNeeds.physicalDevice = window.getGraphics()->getPhysicalDevice();
        boronGuiNeeds.swapchainExtent = window.getGraphics()->getSwapchainExtent();
        boronGuiNeeds.device = window.getGraphics()->getDevice();
        boronGuiNeeds.renderPass = window.getGraphics()->getRenderPass();
    #endif

    #if DIRECTX11 == 1
        boronGuiNeeds.device = window.getGraphics()->getDevice();
        boronGuiNeeds.deviceContext = window.getGraphics()->getContext();
        boronGuiNeeds.swapChain = window.getGraphics()->getSwapchain();
    #endif

    BoronGui::InitBoronGui(boronGuiNeeds);

    fs::path fontPath = fonts / "RobotoFont.ttf";

    m_boronRobotoFont.Load(fontPath.string());

    while (!glfwWindowShouldClose(glfwWND)) {
        glfwPollEvents();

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

#if VULKAN == 1
    MeshStruct meshStruct{};

    meshStruct = {
        window.getGraphics()->getDevice(),
        window.getGraphics()->getPhysicalDevice(),
        window.getGraphics()->getCommandPool(),
        window.getGraphics()->getGraphicsQueue()
    };

    if (!LiteralPath) {
        objectComp.OBJmesh = Mesh::Load(
            assets / Path,
            meshStruct
        );
    }
    else {
        objectComp.OBJmesh = Mesh::Load(
            Path,
            meshStruct
        );
    }
#endif
#if DIRECTX11 == 1
    auto* device = window.getGraphics()->getDevice();

    MeshStruct meshStruct(device);

    if (!LiteralPath) {
        objectComp.OBJmesh = Mesh::Load(
            assets / Path,
            meshStruct
        );
    }
    else {
        objectComp.OBJmesh = Mesh::Load(
            Path,
            meshStruct
        );
    }
#endif
    fs::path fullPath = textures / "TestTexture.png";

    if (UsesTexture) {
        textureComp.texture = new Texture();

        #if VULKAN == 1
            textureComp.texture->LoadVK(fullPath, *window.getGraphics().get());
        #endif
        #if DIRECTX11 == 1
            textureComp.texture->Load(fullPath, *window.getGraphics());
        #endif

        #if VULKAN == 1
            window.getGraphics()->UpdateDescriptorSets(ecs);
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

    io.DisplayFramebufferScale = ImVec2(window_width > 0 ? (float)screen_width / (float)window_width : 1.0f,
        window_height > 0 ? (float)screen_height / (float)window_height : 1.0f
    );
}

static float GetRandomFloat(float min, float max) { //Mathlib
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_real_distribution<float> dist(min, max);
    return dist(gen);
}

static void ImGui_Impl_NewFrame() {
    #if DIRECTX11 == 1
        ImGui_ImplDX11_NewFrame();
    #endif

    #if VULKAN == 1
        ImGui_ImplVulkan_NewFrame();
    #endif

    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Engine::EngineDoFrame(Window* wnd, float deltatime) {
    dcPresence.Update();

    Keyboard::Init(wnd->getWindow());
    Mouse::updateMouse(wnd);

    #if INEDITOR == 1
        if (ImGuiInited) {
            ImGui_Impl_NewFrame();
        }
    #endif

    bool ctrlPressed = Keyboard::isHeld(window.getWindow(), Boron::Keys::LeftCtrl);
    bool RctrlPressed = Keyboard::isHeld(window.getWindow(), Boron::Keys::RightCtrl);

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
                window.getGraphics()->UpdateDescriptorSets(m_ecs);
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
                AddAMesh(m_ecs, "Cube.obj", "Cube", { 0,-2,0 }, { 10,1,10 }, false, false,false);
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

        static Borongui::Frame frame{};

        frame.setPosition({ 100,100 });
        frame.setSize({ 100,100 });
        frame.setColor({ 0,255,0, 1.0f });
        frame.lockInitialization(true);
        frame.setZIndex(3);

        BoronGui::SubmitWidget(frame);

        static Borongui::Frame frame2{};

        frame2.setPosition({ 100,100 });
        frame2.setSize({ 200,200 });
        frame2.setColor({ 255,0,0, 1.0f });
        frame2.lockInitialization(true);
        frame2.setZIndex(2);

        BoronGui::SubmitWidget(frame2);
        
        static Borongui::Text text{};

        text.setPosition({ 100,100 });
        text.setFont(m_boronRobotoFont);
        text.setTextColor({ 255.0f,255.0f,255.0f, 1.0f});
        text.setText("Hello I think this is usable now");
        text.setZIndex(10);
        text.setFontSize(20);

        BoronGui::SubmitWidget(text);

        static Borongui::VerticalLayout vertLayout{};

        vertLayout.setOwner(frame2);
        vertLayout.add(frame);
        vertLayout.add(text);
        vertLayout.setPadding(frame.getSize().y() / 2);
        vertLayout.update();

        static Borongui::HorizontalLayout horzLayout{};

        horzLayout.setOwner(frame2);
        horzLayout.add(frame);
        horzLayout.add(text);
        horzLayout.setPadding(frame.getSize().x() / 2);
        horzLayout.update();

        makeGui.RenderPopUps(deltatime);
    #endif

    //Physics
    std::thread physicsThread([&]() {
        m_ecs.Each<PhysicsComponent>(
            [&](EntityECS entity, PhysicsComponent& physicsComp)
            {
                if (physicsComp.anchored) {
                    return;
                }

                physics.ApplyPhysics(m_ecs,entity,deltatime);
            }
        );
    });

    physicsThread.join();
    
    #if DIRECTX11 == 1
        renderer.DrawFrame(deltatime,m_ecs);
    #endif

    if (!ctrlPressed && !g_Typing) {
        camC.MakeCameraControls(*wnd, deltatime);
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

    #if VULKAN == 1
        wnd->getGraphics()->DrawFrame(deltatime, m_ecs);
    #endif

    static int updateCounter = 0;
    if (++updateCounter % 2 == 0) {
        m_console.Update();
    }

    renderer.EndFrame();

    BoronGui::EndFrame();
}