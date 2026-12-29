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

void Borongui::Layout::setSpacing(const float& p_spacing) {
	m_verticalLayout.setSpacing(p_spacing);
	m_horizontalLayout.setSpacing(p_spacing);
}

void Borongui::Layout::update() {
	m_verticalLayout.update();
	m_horizontalLayout.update();
}