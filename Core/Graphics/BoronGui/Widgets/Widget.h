#pragma once

#include "BoronMathLibrary.h"
#include "Vertex2d.h"
#include "IRenderer.h"

#include <filesystem>
namespace fs = std::filesystem; //[ADD] add this to its own file

namespace Borongui {
class Widget {
public:
    Widget();
    virtual ~Widget() = default;
    virtual void updateSettings() = 0;

    const bool& isClicked() const;
    const bool& isHovered() const;
    
    void lockInitialization(const bool& p_value);
    void setZIndex(const int& p_value);
    void loadTexture(const fs::path& p_path, IRenderer& p_renderer, const bool& p_lock = true);
    bool setSize(const BML::Vec2& p_size, const bool& p_force = false);
    bool setPosition(const BML::Vec2& p_position, const bool& p_force = false);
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

    int getZIndex();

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
    bool setEnabled(const bool& p_enabled);
    bool setVisible(const bool& p_enabled);

    //bring to front
    void bringFront();

    BML::Vec2 m_size = { 100,100 };
    BML::Vec2 m_position = { 0,0 };

    bool m_isHovered = false;
    bool m_isClicked = false;
    bool m_isDragging = false;

    bool m_bringToFront = false;

    bool m_visible = true;
    bool m_enabled = true;

    bool m_textureLoaded = false;

    int m_zIndex = 0;
    int m_previousZIndex = 0;

    static int currentzIndex;

    uint32_t m_textureID = 0;

    BML::Vec4 m_color = { 0,0,0,1 };
    BML::Vec4 m_hoverColor = { 255,0,0,1 };
    BML::Vec4 m_clickColor = { 0,255,0,1 };
    
    std::vector<Vertex2d> m_vertices = {
        Vertex2d({ -0.5f, -0.5f },GPUVector2{0, 0}),
        Vertex2d({ 0.5f, -0.5f },GPUVector2{1, 0}),
        Vertex2d({ 0.5f,  0.5f },GPUVector2{1,1}),
        Vertex2d({ -0.5f,  0.5f },GPUVector2{0,1})
    };

    std::vector<uint32_t> m_indices = {
        0, 1, 2,
        2, 3, 0
    };

    std::vector<Widget*> m_children{};

    void setParent(Borongui::Widget* p_parent, const bool& p_force);
    Borongui::Widget* getParent() const;

    const bool& canDrag() const;
    void setCanDrag(const bool& p_canDrag, const bool& p_force = false);
private:
    Borongui::Widget* m_parent = nullptr;

    float m_rounding = 10.0f;
    bool m_initLocked = false;
    bool m_canDrag = true;
};
}