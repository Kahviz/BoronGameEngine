#pragma once

#include "BoronGuiSettings.h"
#include "TextFrame.h"

namespace Borongui {
class CheckBox : public Borongui::TextFrame {
public:
	CheckBox();

	void check(IRenderer& p_renderer);

	[[nodiscard]] const bool& isChecked() const;
private:
	bool m_check = false;
};
}