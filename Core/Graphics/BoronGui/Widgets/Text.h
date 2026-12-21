#pragma once

#include <memory>

#include "Widget.h"

#include "TextLayout/TextLayout.h"

namespace Borongui {
	class Text : public Widget {
	public:
		Text() {
		}

		void updateSettings() override;

		void setText(const std::string& p_text);
		void setFont(const Borongui::Font p_font);
		void setFontSize(const int& p_fontSize);
		void setTextColor(const GPUVector4& p_color);
		void setLineHeight(const int& p_lineHeight);

		const std::string& getText() const;
		const Borongui::Font& getFont() const;
		const Borongui::TextLayout& getTextLayout() const;
		Borongui::TextLayout& getTextLayout();
	private:
		GPUVector4 m_color{};

		std::string m_text{};

		Borongui::TextLayout m_textLayout{};
		Borongui::Font m_font{};

		int m_lineHeight = 20;
	};
}