#pragma once

#include <string>

#include "TextFrame.h"
#include "Timer/Timer.h"

namespace Borongui {
class InputFrame : public Borongui::TextFrame {
public:
	void update();
	void setLabel(const std::string& p_label);
	const std::string& getLabel() const;
	std::string getInput() const;
	void setIntOnly(bool p_value = true);
	[[nodiscard]] bool isIntOnly() const;
	void setNumberOnly(bool p_value = true);
	[[nodiscard]] bool isNumberOnly() const;
private:
	std::string m_label{};
	BoronCore::Timer m_timer{std::chrono::milliseconds{100}};
	bool m_intOnly = false;
	bool m_numberOnly = false;
};
}