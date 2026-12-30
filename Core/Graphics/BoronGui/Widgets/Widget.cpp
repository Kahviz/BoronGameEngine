#include "Widget.h"

#include "GuiTexture/GuiTextureManager.h"
#include "BoronPlatform.h"
#include "GraphicsAPI.h"
#include "BoronGui.h"

int Borongui::Widget::s_currentzIndex = 0;

Borongui::Widget::Widget() {
	s_currentzIndex++;
	m_zIndex = s_currentzIndex;
}

const bool& Borongui::Widget::isClicked() const {
	return m_clicked;
}

void Borongui::Widget::setClicked(const bool& p_clicked) {
	m_clicked = p_clicked;
}

const bool& Borongui::Widget::isHovered() const {
    return m_hovered;
}

void Borongui::Widget::setHovered(const bool& p_hovered) {
	m_hovered = p_hovered;
}

const std::vector<uint32_t>& Borongui::Widget::getIndices() const {
	return m_indices;
}

std::vector<Vertex2d>& Borongui::Widget::getVertices() {
	return m_vertices;
}

const std::vector<Vertex2d>& Borongui::Widget::getConstVertices() const {
	return m_vertices;
}

void Borongui::Widget::setIndices(const std::vector<uint32_t>& p_indices) {
	m_indices = p_indices;
}

void Borongui::Widget::setVertices(const std::vector<Vertex2d>& p_vertices) {
	m_vertices = p_vertices;
}

void Borongui::Widget::lockInitialization(const bool& p_value) {
	m_initLocked = p_value;
}

void Borongui::Widget::setZIndex(const int& p_value) {
	m_zIndex = p_value;
}

void Borongui::Widget::loadTexture(const fs::path& p_path, IRenderer& p_renderer, const bool& p_lock) {
	if (p_lock && m_textureLoaded) {
		return;
	}

	#ifdef BGE_VULKAN
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::Vulkan) {
			m_texture.LoadVK(p_path, p_renderer);
		}
	#endif

	#ifdef BGE_WIN
		if (GraphicsAPI::getGraphicsAPIType() == GraphicsAPIType::DirectX11) {
			m_texture.Load(p_path, p_renderer);
		}
	#endif

	GuiTextureManager::getTextures().push_back(m_texture);

	m_textureID = GuiTextureManager::genNewTextureID();

	m_textureLoaded = true;
}

void Borongui::Widget::destroyTexture() {
	m_texture.setLoaded(false);
	m_textureLoaded = false;
	m_textureID = 0;
}

void Borongui::Widget::setSize(const BML::Vec2& p_size, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_size = p_size;
	}
}

void Borongui::Widget::setPosition(const BML::Vec2& p_position, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_position = p_position;
	}
}

void Borongui::Widget::setPositionPersentage(const float& p_persentageX, const float& p_persentageY, const bool& p_force) {
	if (p_persentageX > 1.0f || p_persentageY > 1.0f) {
		CreateError("p_persentageX or p_persentageY cannot be greater then 1.0f, 1.0f = 100%, 0.5f = 50 etc");
	}

	if (!m_initLocked || p_force) {
		setPosition({ static_cast<float>(screen_width) * p_persentageX, static_cast<float>(screen_height) * p_persentageY });
	}
}

void Borongui::Widget::addPosition(const BML::Vec2& p_position, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_position += p_position;
	}
}

void Borongui::Widget::addPositionY(const float& p_y, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_position.setY(m_position.y() + p_y);
	}
}

void Borongui::Widget::addPositionX(const float& p_x, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_position.setX(m_position.x() + p_x);
	}
}

bool Borongui::Widget::setLocalPosition(const BML::Vec2& p_position, const bool& p_force) {
	if (m_parent == nullptr) {
		return false;
	}

	if (!m_initLocked || p_force) {
		m_position = p_position + m_parent->getPosition();
	}

	return true;
}

bool Borongui::Widget::setLocalPositionX(const float& p_x, const bool& p_force) {
	if (m_parent == nullptr) {
		return false;
	}

	if (!m_initLocked || p_force) {
		m_position.x() = m_parent->getPosition().x() + p_x;
	}

	return true;
}

bool Borongui::Widget::setLocalPositionY(const float& p_y, const bool& p_force) {
	if (m_parent == nullptr) {
		return false;
	}

	if (!m_initLocked || p_force) {
		m_position.y() = m_parent->getPosition().y() + p_y;
	}

	return true;
}

bool Borongui::Widget::setColor(const BML::Vec4& p_color, const bool& p_force) {
	if (!m_initLocked || p_force) {
		m_color = p_color;

		GPUVector4 color(m_color.x(), m_color.y(), m_color.z(), m_color.w());

		for (auto& vertex : m_vertices) {
			vertex.color = color;
		}
	}

	return true;
}

bool Borongui::Widget::setClickColor(const BML::Vec4& p_color) {
	m_clickColor = p_color;

	return true;
}

bool Borongui::Widget::setHoverColor(const BML::Vec4& p_color) {
	m_hoverColor = p_color;

	return true;
}

const BML::Vec2& Borongui::Widget::getPosition() const {
	return m_position;
}

const BML::Vec2& Borongui::Widget::getSize() const {
	return m_size;
}

const BML::Vec4& Borongui::Widget::getColor() const {
	return m_color;
}

const BML::Vec4& Borongui::Widget::getClickColor() const {
	return m_clickColor;
}

const BML::Vec4& Borongui::Widget::getHoverColor() const {
	return m_hoverColor;
}

const float Borongui::Widget::getRounding() const {
	return m_rounding;
}

void Borongui::Widget::setRounding(const float& p_rounding) {
	m_rounding = p_rounding;
}

const int& Borongui::Widget::getZIndex() {
	return m_zIndex;
}

std::vector<Borongui::Widget*>& Borongui::Widget::getChildren() {
	return m_children;
}

const std::vector<Borongui::Widget*>& Borongui::Widget::getConstChildren() const {
	return m_children;
}

void Borongui::Widget::bringFront() {
	m_bringToFront = true;
}

const bool& Borongui::Widget::getBringToFront() const {
	return m_bringToFront;
}

Borongui::Widget* Borongui::Widget::getParent() const {
	return m_parent;
}

const bool& Borongui::Widget::canDrag() const {
	return m_canDrag;
}

void Borongui::Widget::setCanDrag(const bool& p_canDrag, const bool& p_force) {
	if (m_initLocked || p_force) {
		m_canDrag = p_canDrag;
	}
}

void Borongui::Widget::setDragging(const bool& p_isDragging) {
	m_dragging = p_isDragging;
}

const bool& Borongui::Widget::isDragging() const {
	return m_dragging;
}

const int& Borongui::Widget::getPreviousZIndex() const {
	return m_previousZIndex;
}

void Borongui::Widget::setPreviousZIndex(const bool& p_previousZIndex) {
	m_previousZIndex = p_previousZIndex;
}

const uint32_t& Borongui::Widget::getTextureID() const {
	return m_textureID;
}

const bool& Borongui::Widget::wasClicked() const {
	return m_clickEvent;
}

void Borongui::Widget::setClickEvent(bool p_clickEvent) {
	m_clickEvent = p_clickEvent;
}

const std::chrono::steady_clock::time_point& Borongui::Widget::getLastClickTime() const {
	return m_lastClickTime;
}

void Borongui::Widget::setLastClickTime(std::chrono::steady_clock::time_point p_lastClockTime) {
	m_lastClickTime = p_lastClockTime;
}

const bool& Borongui::Widget::isFocused() const {
	return m_focused;
}

void Borongui::Widget::setFocused(const bool& p_focused) {
	m_focused = p_focused;

	if (!m_canBeFocused) {
		m_focused = false;
	}
}

const bool& Borongui::Widget::canBeFocused() const {
	return m_canBeFocused;
}

void Borongui::Widget::setCanBeFocused(const bool& p_canBeFocused) {
	m_canBeFocused = p_canBeFocused;
}

Texture& Borongui::Widget::getTexture() {
	return m_texture;
}

const Texture& Borongui::Widget::getTexture() const {
	return m_texture;
}

void Borongui::Widget::setClickInterval(const BU16& p_interval) {
	m_clickInterval = p_interval;
}

const BU16& Borongui::Widget::getClickInterval() const {
	return m_clickInterval;
}

void Borongui::Widget::setParent(Borongui::Widget* p_parent, const bool& p_force) {
	if (m_parent == p_parent) {
		return;
	}

	if (m_parent) {
		std::erase(m_parent->m_children, this);
	}

	if (!m_initLocked || p_force) {
		p_parent->m_children.push_back(this);
		m_parent = p_parent;
	}
}

void Borongui::Widget::setEnabled(const bool& p_enabled) {
	m_enabled = p_enabled;
}

const bool& Borongui::Widget::isEnabled() const {
	return m_enabled;
}

void Borongui::Widget::setVisible(const bool& p_enabled) {
	m_visible = p_enabled;
}

const bool& Borongui::Widget::isVisible() const {
	return m_visible;
}
