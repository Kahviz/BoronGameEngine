#include "InputFrame.h"

#include "Keyboard/Keyboard.h"

#include <algorithm>
#include <chrono>

std::string toLower(const char* p_input) {
	std::string string(p_input);
	std::transform(string.begin(), string.end(), string.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }); //Ty google
	return string;
}

void Borongui::InputFrame::update() {
	using clock = std::chrono::steady_clock;

	constexpr std::chrono::milliseconds repeatDelay(400); 
	constexpr std::chrono::milliseconds repeatInterval(40);

	static bool s_backSpaceHeld = false;
	static clock::time_point s_nextBackSpace{};
	
	if (!isFocused()) {
		s_backSpaceHeld = false;
		return;
	}

	const bool lowerCase = !Keyboard::isHeld(Boron::Keys::LeftShift);
	const bool backSpace = Keyboard::isHeld(Boron::Keys::Backspace);
	const auto now = clock::now();

	if (backSpace) {
		bool shouldDelete = false;

		if (!s_backSpaceHeld) {
			s_backSpaceHeld = true;
			s_nextBackSpace = now + repeatDelay;
			shouldDelete = true;
		}
		else if (now >= s_nextBackSpace) {
			s_nextBackSpace = now + repeatInterval;
			shouldDelete = true;
		}

		if (shouldDelete) {
			std::string text = getText().getText();
			if (text.size() <= m_label.size()) {
				return;
			}

			text.pop_back();
			getText().setText(text);
		}

		return;
	}

	s_backSpaceHeld = false;

	Boron::Keys key = Keyboard::getLastPressedKeyOnce();

	if (key != Boron::Keys::None) {
		if (key == Boron::Keys::LeftShift) {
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

void Borongui::InputFrame::setLabel(const std::string& p_label) {
	static bool used = false;

	if (!used) {
		used = true;
		getText().setText(p_label + getText().getText());
		m_label = p_label;
	}
}

const std::string& Borongui::InputFrame::getLabel() const {
	return m_label;
}
