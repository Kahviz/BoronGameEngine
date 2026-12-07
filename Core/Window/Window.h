#pragma once

#include <memory>
#include <string>

#include <GLFW/glfw3.h>

#include "Logger/Logger.h"
#include "BoronMathLibrary.h"

class IRenderer;
class Graphics;

class Window
{
public:
    Window(const int& p_width, const int& p_height, const std::string& p_name);
    ~Window();

    void SetWindowIcon(GLFWwindow* window);
    const BML::Vector2& getSize() const noexcept;
    GLFWwindow* getWindow() const noexcept;
    std::unique_ptr<IRenderer>& getGraphics();
private:
    bool m_inited = false;
    GLFWwindow* m_window{};

    std::unique_ptr<IRenderer> m_renderer{};
};
