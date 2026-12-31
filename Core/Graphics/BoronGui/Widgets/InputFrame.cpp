#include "InputFrame.h"

#include "Keyboard/Keyboard.h"

#include <algorithm>
#include <unordered_set>

static std::unordered_set<std::string> ints = { "0", "1", "2", "3", "4", "5", "6", "7", "8", "9" };

std::string toLower(const char* p_input) {
	std::string string(p_input);
	std::transform(string.begin(), string.end(), string.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); }); //Ty google
	return string;
}

void Borongui::InputFrame::update() {
	m_timer.update();

	static bool s_backSpaceHeld = false;
	
	BoronCore::Enums::Keys key = Keyboard::getLastPressedKeyOnce();

	if (!isFocused()) {
		s_backSpaceHeld = false;
		return;
	}

	const bool lowerCase = !Keyboard::isHeld(BoronCore::Enums::Keys::LeftShift);
	const bool backSpace = Keyboard::isHeld(BoronCore::Enums::Keys::Backspace);

	if (backSpace) {
		bool shouldDelete = false;

		if (!s_backSpaceHeld) {
			s_backSpaceHeld = true;
			m_timer.reset();
			shouldDelete = true;
		} else if (m_timer.useFired()) {
			shouldDelete = true;
		}

		if (shouldDelete) {
			std::string text = getText().getText();

			if (text.size() > m_label.size()) {
				text.pop_back();
				getText().setText(text);
			}
		}

		return;
	}

	s_backSpaceHeld = false;

	if (key != BoronCore::Enums::Keys::None) {
		if (key == BoronCore::Enums::Keys::LeftShift) {
			return;
		}

		std::string character = Keyboard::KeyToString(key);

		if (m_intOnly && ints.find(character) == ints.end()) {
			return;
		}

		if (m_numberOnly && ints.find(character) == ints.end() && character != "." && character != ",") {
			return;
		}

		if (lowerCase) {
			getText().setText(getText().getText() + toLower(Keyboard::KeyToString(key)));
		} else {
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

std::string Borongui::InputFrame::getInput() const {
	const std::string& text = getText().getText();

	if (text.compare(0, m_label.size(), m_label) == 0) {
		return text.substr(m_label.size());
	}

	return text;
}

void Borongui::InputFrame::setIntOnly(bool p_value) {
	m_intOnly = p_value;
}

bool Borongui::InputFrame::isIntOnly() const {
	return m_intOnly;
}

void Borongui::InputFrame::setNumberOnly(bool p_value) {
	m_numberOnly = p_value;
}

bool Borongui::InputFrame::isNumberOnly() const {
	return m_numberOnly;
}
