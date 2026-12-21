#include "InputFrame.h"

#include "Keyboard/Keyboard.h"

std::string toLower(const char* p_input) {
	std::string string(p_input);
	std::transform(string.begin(), string.end(), string.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }); //Ty google
	return string;
}

void Borongui::InputFrame::update() {
	Boron::Keys key = Keyboard::getLastPressedKeyOnce();
	bool lowerCase = !Keyboard::isHeld(Boron::Keys::LeftShift);

	if (key != Boron::Keys::None) {
		if (key == Boron::Keys::LeftShift) {
			return;
		}

		if (key == Boron::Keys::Backspace) {
			std::string text = getText().getText();
			if (!text.empty()) {
				text.pop_back();
			}

			getText().setText(text);

			return;
		}

		if (lowerCase) {
			getText().setText(getText().getText() + toLower(Keyboard::KeyToString(key)));
		}
		else {
			getText().setText(getText().getText() + Keyboard::KeyToString(key));
		}
	}
}
