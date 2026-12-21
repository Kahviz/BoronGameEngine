#include "Text.h"

#include "TextLayout/TextLayout.h"

#include "BoronGui.h"

void Borongui::Text::updateSettings() {
	
}

void Borongui::Text::setText(const std::string& p_text) {
	m_text = p_text;

	if (m_font.isLoaded()) {
		m_textLayout.Build({ getPosition().x(),getPosition().y() }, m_color, p_text, m_font, m_lineHeight);
	}
}

void Borongui::Text::setFont(const Borongui::Font p_font) {
	m_font = p_font;
}

void Borongui::Text::setFontSize(const int& p_fontSize) {
	if (m_font.getFontSize() != p_fontSize) {
		m_font.setFontSize(p_fontSize);

		m_font.Load(m_font.getPath());
		m_textLayout.Build({ getPosition().x(),getPosition().y() }, m_color, m_text, m_font, m_lineHeight);
	}
}

void Borongui::Text::setTextColor(const GPUVector4& p_color) {
	m_color.x = p_color.x / 255.0f;
	m_color.y = p_color.y / 255.0f;
	m_color.z = p_color.z / 255.0f;
	m_color.w = p_color.w;
}

void Borongui::Text::setLineHeight(const int& p_lineHeight) {
	if (p_lineHeight <= 0) {
		CreateError("Lineheight cannot be 0 or less then 0");
	}

	m_lineHeight = p_lineHeight;
}

const Borongui::TextLayout& Borongui::Text::getTextLayout() const {
	return m_textLayout;
}

Borongui::TextLayout& Borongui::Text::getTextLayout() {
	return m_textLayout;
}

const std::string& Borongui::Text::getText() const {
	return m_text;
}

const Borongui::Font& Borongui::Text::getFont() const {
	return m_font;
}