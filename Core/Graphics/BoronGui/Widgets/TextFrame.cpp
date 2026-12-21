#include "TextFrame.h"

void Borongui::TextFrame::updatePosition() {
	const BML::Vec2 frameCenter = getPosition() + getSize() * 0.5f;
	BML::Vec2 center = m_text.getTextLayout().getBoundsCenter();
	center.setY(center.y() * 0.9f);

	m_text.setPosition(frameCenter - center, true);
}

Borongui::Text& Borongui::TextFrame::getText() {
	return m_text;
}

const Borongui::Text& Borongui::TextFrame::getText() const {
	return m_text;
}
