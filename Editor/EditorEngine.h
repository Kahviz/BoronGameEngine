#pragma once

#include <GLFW/glfw3.h>

#include "Gui/MakeGui.h"
#include "Console/Console.h"
#include "Runtime/IEngine.h"
#include "Runtime/Layer/ILayer.h"
#include "Runtime/Layer/Layers.h"
#include "Runtime/Layers/GuiLayer.h"

class EditorEngine : public IEngine {
public:
    EditorEngine();
    EntityECS AddAMesh(ECS& ecs, const fs::path& Path, const std::string& Name, BML::Vector3 pos, BML::Vector3 Size, bool Selec, bool LiteralPath, bool UsesTexture);
    void ScreenResizerDetector(Window* wnd);
    ~EditorEngine();

    int EngineRun() override;
    void EngineDoFrame(const float& p_deltatime) override;
    Console& getConsole();
private:
    BoronCore::Layers m_layerStack{};
    MakeGui m_makeGui{};
    Console m_console{};
    BML::Vec3 m_defaultColor = { 0.0f, 0.0f, 1.0f };

    BoronCore::GuiLayer* m_guiLayer = nullptr;

    GLFWcursor* m_horizontalResizeCursor = nullptr;
};