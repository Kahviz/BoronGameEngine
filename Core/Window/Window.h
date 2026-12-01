#pragma once

#include <GLFW/glfw3.h>
#include <memory>
#include <string>
#include "Logger/Logger.h"
#include "BoronMathLibrary.h"

class Graphics;

class Window
{
public:
    Window(const int& p_height, const int& p_width, const std::string& p_name);
    void SetWindowIcon(GLFWwindow* window);
    ~Window();
    const BML::Vector2& getSize() const noexcept;
    GLFWwindow* getWindow() const noexcept;
    Graphics& getGraphics();
private:
    bool m_inited = false;
    GLFWwindow* m_window{};
    std::unique_ptr<Graphics> m_graphics{};
};
