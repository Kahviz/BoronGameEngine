#include "CheckBox.h"

#include "GLOBALS.h"

Borongui::CheckBox::CheckBox() {
	setRounding(Borongui::checkboxRounding);
	setColor(Borongui::checkboxColor);
	setClickColor(Borongui::checkboxClickColor);
	setHoverColor(Borongui::checkboxHoverColor);
	setClickInterval(500);
}

void Borongui::CheckBox::check(IRenderer& p_renderer) {
	m_check = !m_check;

	if (m_check) {
		loadTexture(textures / "Checkmark.png", p_renderer, true);
	} else {
		destroyTexture();
	}
}

const bool& Borongui::CheckBox::isChecked() const {
	return m_check;
}
