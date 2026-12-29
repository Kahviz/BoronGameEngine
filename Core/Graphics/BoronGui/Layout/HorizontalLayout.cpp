#include "HorizontalLayout.h"

#include "BGE_ASSERTS.h"

void Borongui::HorizontalLayout::setOwner(Borongui::Widget& p_owner) {
	BGE_ASSERT(&p_owner != nullptr, "p_owner cannot be nullptr!");

	m_owner = &p_owner;

	m_inited = true;
}

void Borongui::HorizontalLayout::update() {
	float currentX = m_padding;

	for (std::vector<Borongui::Widget*>::iterator::value_type& child : m_childs) {
		child->setCanDrag(false, true);

		child->setLocalPositionX(currentX, true);

		currentX += child->getSize().x() + m_spacing;
	}

	m_childs.clear();
}

const float& Borongui::HorizontalLayout::getPadding() const {
	return m_padding;
}

const float& Borongui::HorizontalLayout::getSpacing() const {
	return m_spacing;
}

void Borongui::HorizontalLayout::add(Borongui::Widget& p_widget) {
	BGE_ASSERT(m_inited, "You should setOwner(), before calling add()");
	BGE_ASSERT(&p_widget != nullptr, "p_widget cannot be nullptr!");

	p_widget.setPosition({ 0,0 }, true);

	m_childs.push_back(&p_widget);
	p_widget.setParent(m_owner, true);
}

void Borongui::HorizontalLayout::setPadding(const float& p_padding) {
	m_padding = p_padding;
}

void Borongui::HorizontalLayout::setSpacing(const float& p_spacing) {
	m_spacing = p_spacing;
}