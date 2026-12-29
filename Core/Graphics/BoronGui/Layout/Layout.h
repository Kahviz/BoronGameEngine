#pragma once

#include "HorizontalLayout.h"
#include "VerticalLayout.h"

namespace Borongui {
class Layout {
public:
	void setOwner(Borongui::Widget& p_owner);
	void add(Borongui::Widget& p_widget);
	void setPadding(const float& p_padding);
	void setSpacing(const float& p_spacing);
	void update();
private:
	Borongui::VerticalLayout m_verticalLayout{};
	Borongui::HorizontalLayout m_horizontalLayout{};
};
}