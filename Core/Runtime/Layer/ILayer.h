#pragma once

namespace BoronCore {
struct IEvent;
class ILayer {
public:
    virtual ~ILayer() = default;

    virtual void begin() {}
    virtual void end() {}

    virtual void onAttach() {}
    virtual void onDetach() {}

    virtual void onUpdate(const float& p_deltatime) {}
    virtual void onRender() {}
    virtual void onGuiRender() {}

    virtual void onEvent(BoronCore::IEvent& p_event) {}

    void setEnabled(const bool& p_enabled);
    bool isEnabled() const;
protected:
    bool m_enabled = true;
};
}