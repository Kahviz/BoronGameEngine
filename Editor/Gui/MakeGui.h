#pragma once

#include "GLOBALS.h"

#include <vector>
#include <functional>
#include <filesystem>
#include <memory>

#include "DX11.h"
#include "GLFW/glfw3.h"
#include "Window/Window.h"
#include "Style.h"
#include "IRenderer.h"
#include "Image2d.h"
#include "ECS.h"

#include "Font/Font.h"

class EditorEngine;

namespace fs = std::filesystem;

class MakeGui
{
public:
    MakeGui();

    void MakeStyle();
    void MakeIMGui(ECS& ecs, Window& wnd, bool Selec, EditorEngine* engine, EntityECS world, IRenderer* renderer);
    void MakeIMViewPort(Window& wnd);
    void CreateErrorPopUp(IRenderer* renderer, Image2d& image2d, const std::string& errormsg, const float duration);
    bool MakeDashBoard(IRenderer* renderer);
    void RenderPopUps(float deltatime);
private:
    struct Image {
        Image2d image2d;
        float duration;
        std::string reason;
    };

    std::vector<Image> images;
    Style style;

    fs::path m_fontPath = fonts / "RobotoFont.ttf";

    Borongui::Font m_robotoFont;
};
