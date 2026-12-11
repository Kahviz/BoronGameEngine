#pragma once

#include <vector>
#include <memory>
#include <functional>

#include "imgui.h"
#include "Window/Window.h"
#include "GLOBALS.h"
#include "Misc/Saving/SaveProject.h"
#include "Misc/DiscordPresence/DiscordPresence.h"
#include "Console/Console.h"
#include "Keyboard/Keyboard.h"
#include "Mouse/Mouse.h"

#if INEDITOR == 1
    #include "Gui/MakeGui.h"
#endif

#include "Debugging/Profiler/Profiler.h"
#include "BoronPhysics/Physics.h"
#include "CameraControl.h"

#include "ECS.h"

#include "Font/Font.h"

#include "IRenderer.h"

#include "BoronGui.h"
#include "IFontRenderer.h"

class Engine {
public:
    Engine();
    ~Engine();

    int EngineRun();
    EntityECS AddAMesh(ECS& ecs, const fs::path& Path, const std::string& Name, BML::Vector3 pos, BML::Vector3 Size, bool Selec, bool LiteralPath, bool UsesTexture);
    void EngineDoFrame(Window* wnd, float deltatime);
    bool ImGuiInited = false;

    Physics physics;
    Profiler profiler;
#if INEDITOR == 1
    MakeGui makeGui;
#endif
    Console m_console{};
    DiscordPresence dcPresence{};
    Window window;

    bool InProject = false;
    CameraControl camC{};

    BML::Vec3 Color3 = { 0.0f, 0.0f, 1.0f };

    //BoronGui
    Borongui::Font m_boronRobotoFont{};
    std::unique_ptr<Borongui::IFontLoader> m_fontLoader = Borongui::Creators::CreateFontLoader();
    std::unique_ptr<Borongui::IFontRenderer> m_fontRenderer = Borongui::Creators::CreateFontRenderer();

    //ECS
    ECS m_ecs{};
    ComponentManager m_componentManager{};

    EntityECS world = m_ecs.createEntity();
};