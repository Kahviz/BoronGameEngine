#include "Window.h"
#include "memory.h"

#include "GLFW/glfw3native.h"

#include "imgui.h"
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_dx11.h>

#include "GLOBALS.h"
#include "Graphics/Graphics.h"

#define STB_IMAGE_IMPLEMENTATION
#include <Libs/STBIcons/stb_image.h>

Window::Window(const int& p_height, const int& p_width, const std::string& p_name) {
    if (!m_inited) [[unlikely]] {
        if (!glfwInit()) [[unlikely]] {
            CreateError("Failed to initialize GLFW");
        }

        m_inited = true;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    m_window = glfwCreateWindow(p_width, p_height, p_name.c_str(), nullptr, nullptr);

    if (!m_window) [[unlikely]] {
        glfwTerminate();
        CreateError("Failed to create GLFW window");
    }

    m_graphics = std::make_unique<Graphics>();

    if (!m_graphics.get()->InitGraphics(m_window)) [[unlikely]] {
        CreateError("Graphics Initing Error!");
    }
}


void Window::SetWindowIcon(GLFWwindow* window) {
    GLFWimage images[1]{};
    int width, height, channels;

    fs::path fullPath = appData / "BoronEngine" / "Icons" / "BoronEngineIcon.png";

    unsigned char* pixels = stbi_load(fullPath.string().c_str(), &width, &height, &channels, 4);

    if (pixels) [[likely]] {
        GLFWimage images[1];
        images[0].width = width;
        images[0].height = height;
        images[0].pixels = pixels;

        glfwSetWindowIcon(window, 1, images);
        stbi_image_free(pixels);
    }
    else {
        CreateError("Failed to load: " / fullPath);
    }
}

Window::~Window() {
    if (m_window) [[likely]] {
        glfwDestroyWindow(m_window);
    }

    if (m_inited) [[likely]] {
        glfwTerminate();
        m_inited = false;
    }
}

[[nodiscard]] const BML::Vector2& Window::getSize() const noexcept {
    int width{};
    int height{};
    glfwGetWindowSize(m_window, &width, &height);

    return BML::Vector2(static_cast<float>(width), static_cast<float>(height));
}

[[nodiscard]] GLFWwindow* Window::getWindow() const noexcept {
    return m_window;
}

[[nodiscard]] Graphics& Window::getGraphics() {
    return *m_graphics;
}