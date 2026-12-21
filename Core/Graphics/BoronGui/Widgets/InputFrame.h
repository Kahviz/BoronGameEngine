#pragma once

#include <string>

#include "TextFrame.h"

namespace Borongui {
class InputFrame : public Borongui::TextFrame {
public:
	void update();
	void setLabel(const std::string& p_label);
	const std::string& getLabel() const;
private:
	std::string m_label{};
};
}