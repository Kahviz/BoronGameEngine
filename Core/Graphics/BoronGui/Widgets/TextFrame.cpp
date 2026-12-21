#include "TextFrame.h"

void Borongui::TextFrame::updatePositions() {
	m_text.setPosition(getPosition(), true);
}

Borongui::Text& Borongui::TextFrame::getText() {
	return m_text;
}

const Borongui::Text& Borongui::TextFrame::getText() const {
	return m_text;
}
