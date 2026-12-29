#include "Layout.h"

void Borongui::Layout::setOwner(Borongui::Widget& p_owner) {
	m_verticalLayout.setOwner(p_owner);
	m_horizontalLayout.setOwner(p_owner);
}

void Borongui::Layout::add(Borongui::Widget& p_widget) {
	m_verticalLayout.add(p_widget);
	m_horizontalLayout.add(p_widget);
}

void Borongui::Layout::setPadding(const float& p_padding) {
	m_verticalLayout.setPadding(p_padding);
	m_horizontalLayout.setPadding(p_padding);
}

void Borongui::Layout::setPaddingY(const float& p_paddingY) {
	m_horizontalLayout.setPadding(p_paddingY);
}

void Borongui::Layout::setPaddingX(const float& p_paddingX) {
	m_horizontalLayout.setPadding(p_paddingX);
}

const float& Borongui::Layout::getPaddingY() const {
	return m_verticalLayout.getPadding();
}

const float& Borongui::Layout::getPaddingX() const {
	return m_horizontalLayout.getPadding();
}

const float& Borongui::Layout::getSpacingY() const {
	return m_verticalLayout.getSpacing();
}

const float& Borongui::Layout::getSpacingX() const {
	return m_horizontalLayout.getSpacing();
}

void Borongui::Layout::setSpacing(const float& p_spacing) {
	m_verticalLayout.setSpacing(p_spacing);
	m_horizontalLayout.setSpacing(p_spacing);
}

void Borongui::Layout::setSpacingY(const float& p_spacingY) {
	m_verticalLayout.setSpacing(p_spacingY);
}

void Borongui::Layout::setSpacingX(const float& p_spacingX) {
	m_horizontalLayout.setSpacing(p_spacingX);
}

void Borongui::Layout::update() {
	m_verticalLayout.update();
	m_horizontalLayout.update();
}