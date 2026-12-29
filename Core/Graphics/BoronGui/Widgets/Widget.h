#pragma once

#include <filesystem>
#include <chrono>

#include "BoronMathLibrary.h"
#include "Vertex2d.h"
#include "IRenderer.h"

#include "Texture.h"

#include "BoronTypes.h"

namespace fs = std::filesystem;

namespace Borongui {
class Widget {
public:
    Widget();
    virtual ~Widget() = default;
    virtual void updateSettings() = 0;

    const bool& isClicked() const;
    void setClicked(const bool& p_clicked);
    const bool& isHovered() const;
    void setHovered(const bool& p_hovered);

    void lockInitialization(const bool& p_value);
    void setZIndex(const int& p_value);
    void loadTexture(const fs::path& p_path, IRenderer& p_renderer, const bool& p_lock = true);
    //Hides it permanently
    void destroyTexture();
    void setSize(const BML::Vec2& p_size, const bool& p_force = false);
    void setPosition(const BML::Vec2& p_position, const bool& p_force = false);
    void setPositionPersentage(const float& p_persentageX, const float& p_persentageY, const bool& p_force = false);
    void addPosition(const BML::Vec2& p_position, const bool& p_force = false);
    void addPositionY(const float& p_y, const bool& p_force = false);
    void addPositionX(const float& p_x, const bool& p_force = false);
    bool setLocalPosition(const BML::Vec2& p_position, const bool& p_force = false);
    bool setLocalPositionX(const float& p_x, const bool& p_force = false);
    bool setLocalPositionY(const float& p_y, const bool& p_force = false);

    bool setColor(const BML::Vec4& p_color, const bool& p_force = false);
    bool setClickColor(const BML::Vec4& p_color);
    bool setHoverColor(const BML::Vec4& p_color);

    const BML::Vec2& getPosition() const;
    const BML::Vec2& getSize() const;
    const BML::Vec4& getColor() const;
    const BML::Vec4& getClickColor() const;
    const BML::Vec4& getHoverColor() const;

    const float getRounding() const;
    void setRounding(const float& p_rounding);

    const int& getZIndex();

    //vertices
    std::vector<Vertex2d>& getVertices();

    const std::vector<Vertex2d>& getConstVertices() const;
    void setVertices(const std::vector<Vertex2d>& p_vertices);

    //indices
    const std::vector<uint32_t>& getIndices() const;

    void setIndices(const std::vector<uint32_t>& p_indices);

    //children
    std::vector<Borongui::Widget*>& getChildren();
    const std::vector<Borongui::Widget*>& getConstChildren() const;

    //enabled visible
    void setEnabled(const bool& p_enabled);
    const bool& isEnabled() const;
    void setVisible(const bool& p_enabled);
    const bool& isVisible() const;

    //bring to front
    void bringFront();
    const bool& getBringToFront() const;

    void setParent(Borongui::Widget* p_parent, const bool& p_force);
    Borongui::Widget* getParent() const;

    const bool& canDrag() const;
    void setCanDrag(const bool& p_canDrag, const bool& p_force = false);

    void setDragging(const bool& p_isDragging);

    const bool& isDragging() const;

    const int& getPreviousZIndex() const;
    void setPreviousZIndex(const bool& p_previousZIndex);

    const uint32_t& getTextureID() const;

    const bool& wasClicked() const;
    void setClickEvent(bool p_clickEvent);

    const std::chrono::steady_clock::time_point& getLastClickTime() const;
    void setLastClickTime(std::chrono::steady_clock::time_point p_lastClockTime);
    const bool& isFocused() const;
    void setFocused(const bool& p_focused);

    const bool& canBeFocused() const;
    void setCanBeFocused(const bool& p_canBeFocused);

    Texture& getTexture();
    const Texture& getTexture() const;

    void setClickInterval(const BU16& p_interval);
    const BU16& getClickInterval() const;
private:
    bool m_clickEvent = false;
    std::chrono::steady_clock::time_point m_lastClickTime{};

    Borongui::Widget* m_parent = nullptr;

    float m_rounding = 10.0f;
    bool m_initLocked = false;
    bool m_canDrag = false;

    BML::Vec2 m_size = { 100,100 };
    BML::Vec2 m_position = { 0,0 };

    bool m_hovered = false;
    bool m_clicked = false;
    bool m_dragging = false;

    bool m_bringToFront = false;

    bool m_visible = true;
    bool m_enabled = true;
    bool m_focused = false;
    bool m_canBeFocused = true;

    bool m_textureLoaded = false;

    int m_zIndex = 0;
    int m_previousZIndex = 0;

    static int s_currentzIndex;

    uint32_t m_textureID = 0;

    BML::Vec4 m_color = { 0,0,0,1 };
    BML::Vec4 m_hoverColor = { 255,0,0,1 };
    BML::Vec4 m_clickColor = { 0,255,0,1 };

    std::vector<Widget*> m_children{};

    std::vector<Vertex2d> m_vertices = {
        Vertex2d({ -0.5f, -0.5f },GPUVector2{ 0, 0 }),
        Vertex2d({ 0.5f, -0.5f },GPUVector2{ 1, 0 }),
        Vertex2d({ 0.5f,  0.5f },GPUVector2{ 1,1 }),
        Vertex2d({ -0.5f,  0.5f },GPUVector2{ 0,1 })
    };

    std::vector<uint32_t> m_indices = {
        0, 1, 2,
        2, 3, 0
    };

    Texture m_texture{};

    BU16 m_clickInterval = 50;
};
}