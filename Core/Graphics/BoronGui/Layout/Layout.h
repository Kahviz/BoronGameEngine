#pragma once

#include "HorizontalLayout.h"
#include "VerticalLayout.h"

namespace Borongui {
class Layout {
public:
	void setOwner(Borongui::Widget& p_owner);
	void add(Borongui::Widget& p_widget);

	void setPadding(const float& p_padding);
	void setPaddingY(const float& p_paddingY);
	void setPaddingX(const float& p_paddingX);

	[[nodiscard]] const float& getPaddingY() const;
	[[nodiscard]] const float& getPaddingX() const;
	[[nodiscard]] const float& getSpacingY() const;
	[[nodiscard]] const float& getSpacingX() const;

	void setSpacing(const float& p_spacing);
	void setSpacingY(const float& p_spacingY);
	void setSpacingX(const float& p_spacingX);

	void update();
private:
	Borongui::VerticalLayout m_verticalLayout{};
	Borongui::HorizontalLayout m_horizontalLayout{};
};
}