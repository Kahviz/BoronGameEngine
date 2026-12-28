#pragma once

#include "BoronGuiSettings.h"
#include "Frame.h"

namespace Borongui {
class CheckBox : public Borongui::Frame {
public:
	CheckBox();

	void check(IRenderer& p_renderer);

	[[nodiscard]] const bool& isChecked() const;
private:
	bool m_check = false;
};
}