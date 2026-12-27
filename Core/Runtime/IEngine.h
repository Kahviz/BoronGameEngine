#pragma once

#include "ECS.h"
#include "Window/Window.h"
#include "Font.h"

class IEngine {
public:
    IEngine(int width, int height, const std::string& title) : m_window(width, height, title) {};

    virtual int EngineRun() = 0;
    virtual void EngineDoFrame(const float& p_deltatime) = 0;
protected:
    Borongui::Font m_boronRobotoFont{};

    ComponentManager m_componentManager{};

    Window m_window;

    ECS m_ecs{};
    
    EntityECS world = m_ecs.createEntity();

    bool m_imGuiInited = false;
    bool m_inProject = false;
};