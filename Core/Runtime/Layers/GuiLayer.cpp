#include "GuiLayer.h"

#include <imgui_impl_glfw.h>

#include "BoronPlatform.h"

#ifdef BGE_WIN
#include "Dx11Renderer.h"
#endif
#ifdef BGE_VULKAN
#include <imgui_impl_vulkan.h>
#include "VulkanRender.h"
#endif

#include "BGE_ASSERTS.h"
#include "BoronGui.h"

void BoronCore::GuiLayer::onAttach() {
    std::filesystem::path fontPath = fonts / "RobotoFont.ttf";

    if (!m_guiInited) {
        std::cout << "ImGui version: " << IMGUI_VERSION << std::endl;
        IMGUI_CHECKVERSION();

        ImGuiContext* context = ImGui::CreateContext();

        ImGui::SetCurrentContext(context);

        ImGui::StyleColorsDark();

        if (!ImGui_ImplGlfw_InitForOther(m_window->getWindow(), true)) {
            CreateError("Failed to initialize ImGui GLFW backend");
        }

    #ifdef BGE_WIN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
            Dx11Renderer* dx11 = dynamic_cast<Dx11Renderer*>(m_window->getGraphics().get());

            ID3D11Device* device = dx11->getDevice();
            ID3D11DeviceContext* contextDX11 = dx11->getContext();

            if (!ImGui_ImplDX11_Init(device, contextDX11)) {
                CreateError("Failed to initialize ImGui DX11 backend");
            }
            else {
                m_guiInited = true;
            }
        }
    #endif

    #ifdef BGE_VULKAN
        if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
            VulkanRender* vulkan = dynamic_cast<VulkanRender*>(m_window->getGraphics().get());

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

            m_guiInited = true;

            m_window->getGraphics()->InitViewport();
        }
    #endif

        ImGuiIO& io = ImGui::GetIO();
        ImFont* font = io.Fonts->AddFontFromFileTTF(fontPath.string().c_str(), 16.0f);

        if (font == nullptr) {
            CreateError("Could not load font, using default font");
            io.Fonts->AddFontDefault();
        }

        CreateSuccess("ImGui initialized successfully!");

        m_window->SetWindowIcon(m_window->getWindow());

        ImGuiIO& IO = ImGui::GetIO();
        IO.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
        IO.ConfigFlags |= ImGuiConfigFlags_DpiEnableScaleFonts;
    }
}

void BoronCore::GuiLayer::onDetach() {
#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        ImGui_ImplDX11_Shutdown();
    }
#endif

    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void BoronCore::GuiLayer::begin() {
#ifdef BGE_WIN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
        ImGui_ImplDX11_NewFrame();
    }
#endif
#ifdef BGE_VULKAN
    if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
        ImGui_ImplVulkan_NewFrame();
    }
#endif

    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void BoronCore::GuiLayer::end() {

}

void BoronCore::GuiLayer::onGuiRender() {

}

void BoronCore::GuiLayer::setWindow(Window& p_window) {
    m_window = &p_window;
}


const Window& BoronCore::GuiLayer::getWindow() const {
    return *m_window;
}

Window* BoronCore::GuiLayer::getWindow() {
    return m_window;
}
